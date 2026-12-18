#include "web.h"
#include "gramps.h"
#include "gmol.h"
#include "mainwindow.h"
#include <QObject>
#include <QDockWidget>
#include <QMenu>
#include <QContextMenuEvent>
#include <QWebEngineSettings>
#include <QWebEngineProfile>
#include <QWebEngineContextMenuRequest>
#include <QRegularExpression>
#include <QStyleFactory>
#include <QTemporaryFile>
#include <QFileInfo>
#include <QFile>
#include <QDir>

extern MainWindow *mainWindow;

// --- CustomWebPage Implementation ---

static bool isSupportedMolFormat(const QString &ext)
{
    // custom files require processing by openbabel
    static const QSet<QString> formats = {
        "pdb", "ent", "cif", "mmcif",           // Crystallography / Macromolecules
        "sdf", "sd", "mol", "mdl",              // MDL / BIOVIA
        "mol2", "sy2",                          // Tripos Sybyl
        "xyz", "smi", "smiles", "can", "inchi", // Coordinates & Line Notations
        "cml", "pdbqt", "pqr", "gro", "g96",    // Computational / MD / Docking
        "alc", "hin", "mop", "g03", "g09", "log"
    };
    return formats.contains(ext);
}

bool CustomWebPage::acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame)
{
    Q_UNUSED(isMainFrame);

    // // 1. Intercept custom gramps:// commands
    // if (url.scheme() == "gramps") {
    //     emit grampsCommand(url.path());
    //     return false;
    // }


    // 2. Intercept local file:// links to .pdb / .sdf / ... (let Chromium display local files as plain text instead of downloading)
    if (url.isLocalFile()) {
        QString localPath = url.toLocalFile();
        QString ext = QFileInfo(localPath).suffix().toLower();
        if (isSupportedMolFormat(ext)) {
            emit localMolClicked(localPath, ext);
            return false;
        }
    }


    // 3. Update status bar on normal link clicks, let WebEngine navigate natively
    if (type == QWebEnginePage::NavigationTypeLinkClicked) {
        emit linkClickedCustom(url);
    }

    return true;
}


QWebEnginePage *CustomWebPage::createWindow(WebWindowType type)
{
    Q_UNUSED(type);
    // Catch target="_blank" / window.open() URLs and route them through acceptNavigationRequest
    QWebEnginePage *tempPage = new QWebEnginePage(profile(), this);
    connect(tempPage, &QWebEnginePage::urlChanged, this, [this, tempPage](const QUrl &url) {
        acceptNavigationRequest(url, QWebEnginePage::NavigationTypeLinkClicked, true);
        tempPage->deleteLater();
    });
    return tempPage;
}

// --- WebWidget Implementation ---

WebWidget::WebWidget(QWidget *parent, bool canDelete, bool allowAccess)
    : QWebEngineView(parent)
{
    gramps = new Gramps();
    gmol = new Gmol();
    this->canDelete = canDelete;
    setStyle(QStyleFactory::create("Fusion"));
    canReload = true;

    CustomWebPage *customPage = new CustomWebPage(this);
    setPage(customPage);

    connect(this, &QWebEngineView::loadFinished, this, &WebWidget::pageLoaded);
    connect(customPage, &QWebEnginePage::linkHovered, this, &WebWidget::showLink);
    connect(customPage, &CustomWebPage::linkClickedCustom, this, &WebWidget::openLink);
    //connect(customPage, &CustomWebPage::grampsCommand, this, &WebWidget::cmdReady, Qt::QueuedConnection);
    connect(customPage, &CustomWebPage::localMolClicked, this, &WebWidget::readMol, Qt::QueuedConnection);

    // Single entry point for all file downloads (.pdb, .sdf, .mol, etc.)
    connect(customPage->profile(), &QWebEngineProfile::downloadRequested, this, &WebWidget::handleDownload);

    if (allowAccess) {
        setupWebChannel();
    }
}

WebWidget::~WebWidget()
{
    delete gramps;
    delete gmol;
}

void WebWidget::setupWebChannel()
{
    channel = new QWebChannel(this);
    channel->registerObject(QStringLiteral("gramps"), gramps);
    channel->registerObject(QStringLiteral("gmol"), gmol);
    page()->setWebChannel(channel);

    if (mainWindow && mainWindow->chemWidget != nullptr) {
        connect(mainWindow->chemWidget, SIGNAL(molAdded(const int)), gmol, SLOT(addMol(const int)));
    }
}

void WebWidget::loadUrl(const QUrl &url)
{
    emit msgReady(url.path());
    load(url); // WebEngine handles both pages and file downloads automatically
}

void WebWidget::showLink(const QString &link)
{
    emit msgReady(link);
}

void WebWidget::openLink(const QUrl &url)
{
    // Just update status message; acceptNavigationRequest returned true so WebEngine handles the rest
    emit msgReady(url.path());
}

void WebWidget::handleDownload(QWebEngineDownloadRequest *download)
{
    if (download->page() != page()) {
        return;
    }

    QString mime = download->mimeType();
    QString fileName = download->downloadFileName();

    // bool isPDB = (mime == "chemical/x-pdb" || fileName.endsWith(".pdb", Qt::CaseInsensitive));
    // bool isSDF = (mime == "chemical/x-mdl-sdfile" || fileName.endsWith(".sdf", Qt::CaseInsensitive) ||
    //               mime == "chemical/x-mdl-molfile" || fileName.endsWith(".mol", Qt::CaseInsensitive));

    QString ext = QFileInfo(download->downloadFileName()).suffix().toLower();
    if (isSupportedMolFormat(ext)) {
        download->setDownloadDirectory(QDir::tempPath());
        download->accept();

        connect(download, &QWebEngineDownloadRequest::isFinishedChanged, this, [this, download, ext]() {
            if (!download->isFinished()) return;

            QString fullPath = QDir(download->downloadDirectory()).filePath(download->downloadFileName());
            emit readMol(fullPath, ext);
            canReload = false;
            if (canDelete) deleteTab();
        });
        return;
    }

    download->accept();
}

bool WebWidget::handlePDB(const QByteArray &data, const QString &path)
{
    QString spdb = QString::fromUtf8(data);
    if (!spdb.isEmpty()) {
        int imol = Db::readPDB(spdb, QFileInfo(path).fileName());
        emit molReady(imol);
        canReload = false;
        if (canDelete) deleteTab();
        return true;
    }
    return false;
}

void WebWidget::deleteTab()
{
    this->deleteLater();
    if (parentWidget()) {
        parentWidget()->deleteLater();
    }
}

void WebWidget::contextMenuEvent(QContextMenuEvent *event)
{
    QWebEngineContextMenuRequest *r = lastContextMenuRequest();
    QMenu menu(this);

    if (r && r->linkUrl().isValid()) {
        QAction *openNewTabAct = menu.addAction(tr("Open in new tab"));
        openNewTabAct->setData(r->linkUrl().toString());
        connect(openNewTabAct, &QAction::triggered, this, &WebWidget::openLinkInNewTab);

        menu.addSeparator();
        menu.addAction(pageAction(QWebEnginePage::DownloadLinkToDisk));
        menu.addSeparator();
        menu.addAction(pageAction(QWebEnginePage::CopyLinkToClipboard));
        menu.exec(mapToGlobal(event->pos()));
        return;
    }

    if (this->canDelete) {
        menu.addAction(pageAction(QWebEnginePage::Back));
        if (canReload) menu.addAction(pageAction(QWebEnginePage::Reload));
        menu.addAction(pageAction(QWebEnginePage::Copy));
        menu.addAction(tr("Delete Tab"), this, &WebWidget::deleteTab);
        menu.addAction(pageAction(QWebEnginePage::InspectElement));
        menu.exec(mapToGlobal(event->pos()));
    } else {
        QWebEngineView::contextMenuEvent(event);
    }
}

void WebWidget::openLinkInNewTab()
{
    QAction *act = qobject_cast<QAction *>(sender());
    if (act) {
        mainWindow->openUrl(act->data().toString(), true);
        triggerPageAction(QWebEnginePage::Stop);
    }
}

void WebWidget::pageLoaded(bool ok)
{
    if (ok) {
        QString title = this->title().split(QRegularExpression("\\s+")).value(0);
        if (title.isEmpty()) {
            QString path = this->url().path();
            title = QFileInfo(path).fileName();
        }
        if (parentWidget()) {
            parentWidget()->setWindowTitle(title);
        }
    }
}

void WebWidget::loadStart()
{
    qDebug() << "load started" << page() << sender();
}
