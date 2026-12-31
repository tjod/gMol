#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QLineEdit>
#include <QAction>
#include <QSplitter>
#include <QUrl>
#include <QWebEngineView>
#include <QWebEnginePage>

class MiniBrowser : public QMainWindow {
public:
    explicit MiniBrowser(const QUrl &initialUrl, QWidget *parent = nullptr)
        : QMainWindow(parent) {
        setWindowTitle("MiniBrowser");
        resize(1200, 800);

        // Main web view and splitter (to dock DevTools on the right)
        auto *splitter = new QSplitter(Qt::Horizontal, this);
        m_webView = new QWebEngineView(splitter);
        splitter->addWidget(m_webView);
        setCentralWidget(splitter);

        // Navigation toolbar
        auto *toolbar = addToolBar("Navigation");
        toolbar->setMovable(false);

        toolbar->addAction(m_webView->pageAction(QWebEnginePage::Back));
        toolbar->addAction(m_webView->pageAction(QWebEnginePage::Forward));
        toolbar->addAction(m_webView->pageAction(QWebEnginePage::Reload));

        m_urlBar = new QLineEdit(this);
        m_urlBar->setPlaceholderText("Enter URL...");
        toolbar->addWidget(m_urlBar);

        // Toggleable DevTools button
        auto *devToolsAction = toolbar->addAction("DevTools");
        devToolsAction->setCheckable(true);
        connect(devToolsAction, &QAction::toggled, this, [this, splitter](bool checked) {
            if (checked) {
                if (!m_devToolsView) {
                    m_devToolsView = new QWebEngineView(splitter);
                    m_webView->page()->setDevToolsPage(m_devToolsView->page());
                    splitter->addWidget(m_devToolsView);
                    splitter->setSizes({800, 400});
                }
                m_devToolsView->show();
            } else if (m_devToolsView) {
                m_devToolsView->hide();
            }
        });

        // Sync URL bar with navigation
        connect(m_urlBar, &QLineEdit::returnPressed, this, [this]() {
            m_webView->load(QUrl::fromUserInput(m_urlBar->text()));
        });
        connect(m_webView, &QWebEngineView::urlChanged, this, [this](const QUrl &url) {
            m_urlBar->setText(url.toString());
        });
        connect(m_webView, &QWebEngineView::titleChanged, this, [this](const QString &title) {
            setWindowTitle(title.isEmpty() ? "MiniBrowser" : title + " - MiniBrowser");
        });

        m_webView->load(initialUrl);
    }

private:
    QWebEngineView *m_webView = nullptr;
    QWebEngineView *m_devToolsView = nullptr;
    QLineEdit *m_urlBar = nullptr;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("MiniBrowser");

    // Parse optional URL passed from your main app (defaults to example.com)
    const QStringList args = app.arguments();
    const QUrl startUrl = (args.size() > 1)
        ? QUrl::fromUserInput(args.at(1))
        : QUrl("https://example.com");

    MiniBrowser browser(startUrl);
    browser.show();

    return app.exec();
}
