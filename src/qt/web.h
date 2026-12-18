/*
C *************************************************************
C This file contains source code for the gMol computer program
C  Copyright (C) 1981-2013 by TJ O'Donnell and
C  Copyright (C) 2005-2013 gNova, Inc.
C It is unlawful to modify or remove this copyright notice.
C See the accompanying LICENSE file for further information. 
C *************************************************************
*/
#ifndef WEB_H
#define WEB_H

#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineDownloadRequest>
#include <QWebChannel>
#include <QMainWindow>
#include "gramps.h"
#include "gmol.h"

class WebWidget;

// Custom QWebEnginePage to replace setLinkDelegationPolicy and acceptNavigationRequest
class CustomWebPage : public QWebEnginePage
{
    Q_OBJECT
public:
    explicit CustomWebPage(QObject *parent = nullptr) : QWebEnginePage(parent) {}

protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override;
    QWebEnginePage *createWindow(WebWindowType type) override;

signals:
    void linkClickedCustom(const QUrl &url);
    //void grampsCommand(const QString &path);
    void localMolClicked(const QString &filePath, const QString &format);
};

class WebWidget : public QWebEngineView
{
    Q_OBJECT

public:
    WebWidget(QWidget *parent = nullptr, bool canDelete = false, bool allowAccess = false);
    ~WebWidget();
    Gramps *gramps;
    Gmol *gmol;
    bool canDelete;
    bool canReload;

public slots:
    void loadUrl(const QUrl &url);
    void setupWebChannel();
    void showLink(const QString &link);
    void handleDownload(QWebEngineDownloadRequest *download);
    //void onChemicalFileDownloaded(QNetworkReply *reply);
    void pageLoaded(bool ok);
    void deleteTab();
    void loadStart();
    void openLinkInNewTab();
    void openLink(const QUrl &url);

signals:
    void cmdReady(const QString);
    void msgReady(const QString);
    void molReady(const int);
    void readMol(const QString, const QString);

protected:
    void contextMenuEvent(QContextMenuEvent *ev) override;

private:
    QUrl urlLoading;
    QWebChannel *channel = nullptr;
    //QNetworkAccessManager *netManager = nullptr;
    //void fetchChemicalFile(const QUrl &url);
    bool handlePDB(const QByteArray &data, const QString &path);
    //bool handleSDF(const QByteArray &data, const QString &path);
};

#endif // WEB_H
