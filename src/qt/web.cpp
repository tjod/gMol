/*
C *************************************************************
C This file contains source code for the gMol computer program
C  Copyright (C) 1981-2013 by TJ O'Donnell and
C  Copyright (C) 2005-2013 gNova, Inc.
C It is unlawful to modify or remove this copyright notice.
C See the accompanying LICENSE file for further information. 
C *************************************************************
*/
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
#include <QDir>

extern MainWindow *mainWindow; // need to access some widgets

// --- CustomWebPage Implementation ---

bool CustomWebPage::acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame)
{
    Q_UNUSED(isMainFrame);

    // Handle custom gramps:// scheme (replaces interceptLink scheme check)
    if (url.scheme() == "gramps") {
        emit grampsCommand(url.path());
        return false;
    }

    // Intercept link clicks (replaces DelegateAllLinks + linkClicked)
    if (type == QWebEnginePage::NavigationTypeLinkClicked) {
        emit linkClickedCustom(url);
        return false;
    }

    return true;
}

QWebEnginePage *CustomWebPage::createWindow(WebWindowType type)
{
    Q_UNUSED(type);
    // If JS calls window.open() or target="_blank" is clicked, open in a new tab via MainWindow
    // Returning nullptr prevents WebEngine from spawning an unmanaged popup
    return nullptr;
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

    // Set custom page
    CustomWebPage *customPage = new CustomWebPage(this);
    setPage(customPage);

    // Network manager strictly for fetching intercepted .pdb/.sdf/.mol files into memory
    netManager = new QNetworkAccessManager(this);
    connect(netManager, &QNetworkAccessManager::finished, this, &WebWidget::onChemicalFileDownloaded);

    connect(this, &QWebEngineView::loadFinished, this, &WebWidget::pageLoaded);
    connect(customPage, &QWebEnginePage::linkHovered, this, &WebWidget::showLink);
    connect(customPage, &CustomWebPage::linkClickedCustom, this, &WebWidget::openLink);
    connect(customPage, &CustomWebPage::grampsCommand, this, &WebWidget::cmdReady);

    // Handle downloads (replaces unsupportedContent & downloadRequested)
    connect(customPage->profile(), &QWebEngineProfile::downloadRequested, this, &WebWidget::handleDownload);

    // Setup QWebChannel (replaces addToJavaScriptWindowObject)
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

    // If directly loading a chemical file URL, fetch it via QNetworkAccessManager
    QString path = url.path();
    if (path.endsWith(".pdb", Qt::CaseInsensitive) ||
        path.endsWith(".sdf", Qt::CaseInsensitive) ||
        path.endsWith(".mol", Qt::CaseInsensitive)) {
        fetchChemicalFile(url);
        return;
    }

    setHtml("Loading " + url.toString());
    load(url);
}

void WebWidget::showLink(const QString &link)
{
    emit msgReady(link);
}

void WebWidget::handleDownload(QWebEngineDownloadRequest *download)
{
    QUrl url = download->url();
    QString mime = download->mimeType();
    QString fileName = download->downloadFileName();

    qDebug() << "Download requested:" << url << mime << fileName;

    // Intercept chemical files instead of saving to default Downloads folder
    if (mime == "chemical/x-pdb" || fileName.endsWith(".pdb", Qt::CaseInsensitive) ||
        mime == "chemical/x-mdl-sdfile" || fileName.endsWith(".sdf", Qt::CaseInsensitive) ||
        mime == "chemical/x-mdl-molfile" || fileName.endsWith(".mol", Qt::CaseInsensitive)) {
        download->cancel();
        fetchChemicalFile(url);
        return;
    }

    // For normal downloads, accept and save to temp/default location
    download->accept();
}

void WebWidget::fetchChemicalFile(const QUrl &url)
{
    QNetworkRequest request(url);
    netManager->get(request);
}

void WebWidget::onChemicalFileDownloaded(QNetworkReply *reply)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError) {
        emit msgReady(reply->errorString());
        page()->runJavaScript("document.body.innerHTML += '" + reply->errorString().toHtmlEscaped() + "'");
        return;
    }

    QString header = reply->header(QNetworkRequest::ContentTypeHeader).toString();
    QString path = reply->request().url().path();

    if (header == "application/download" && reply->hasRawHeader("Content-Disposition")) {
        QString dispo = reply->rawHeader("Content-Disposition");
        path = dispo.section("filename=", 1, 1).remove('"');
    }

    QByteArray data = reply->readAll();

    if (header == "chemical/x-pdb" || path.endsWith(".pdb", Qt::CaseInsensitive)) {
        handlePDB(data, path);
    } else if (header == "chemical/x-mdl-sdfile" || path.endsWith(".sdf", Qt::CaseInsensitive) ||
               header == "chemical/x-mdl-molfile" || path.endsWith(".mol", Qt::CaseInsensitive)) {
        handleSDF(data, path);
    }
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

bool WebWidget::handleSDF(const QByteArray &data, const QString &path)
{
    QString smol = QString::fromUtf8(data);
    if (!smol.isEmpty()) {
        QString tmplate = QDir::tempPath() + "/" + QFileInfo(path).fileName();
        QTemporaryFile *tmpFile = new QTemporaryFile(tmplate);
        tmpFile->setAutoRemove(false);
        if (tmpFile->open()) {
            QTextStream stream(tmpFile);
            stream << smol;
            tmpFile->close();
            emit readMol(tmpFile->fileName(), "sdf");
            canReload = false;
            if (canDelete) deleteTab();
            return true;
        } else {
            qDebug() << "can't open file" << tmpFile->fileName();
            emit msgReady("can't open file " + tmpFile->fileName());
        }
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

void WebWidget::openLink(const QUrl &url)
{
    emit msgReady(url.path());
    if (url.path().endsWith(".pdb", Qt::CaseInsensitive) ||
        url.path().endsWith(".sdf", Qt::CaseInsensitive) ||
        url.path().endsWith(".mol", Qt::CaseInsensitive)) {
        mainWindow->openUrl(url.toString(), true);
        triggerPageAction(QWebEnginePage::Stop);
    } else {
        load(url);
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
