/*
C *************************************************************
C This file contains source code for the gMol computer program
C  Copyright (C) 1981-2013 by TJ O'Donnell and
C  Copyright (C) 2005-2013 gNova, Inc.
C It is unlawful to modify or remove this copyright notice.
C See the accompanying LICENSE file for further information. 
C *************************************************************
*/
#define GL_SILENCE_DEPRECATION
#include "mainwindow.h"
#include <QtOpenGL>
#include <QStatusBar>
#include "gramps.h"
#include "../gramps/bridge.h"
#include <QDebug>
#include <QStringList>
#include <OpenGL/glu.h>

extern MainWindow * mainWindow; // need to access some widgets from these global extern "C" functions.
static QStringList qbuffer; // filled by qwrite_ (called by gramps to output), cleared and returned by this->cmd

/* this object is exposed to JavaScript for all pages loaded into webView */
Gramps::Gramps(QObject *parent)
    : QObject(parent)
{
}

Gramps::~Gramps()
{
}

QString Gramps::cmd(const QString str) {
   qbuffer.clear();
   /* connected to mainWindow->doCmd, which call do_, which calls qwrite_ (see below)
      which adds gramps command output to qbuffer */
   emit cmdReady(str, true);
   return qbuffer.join("\n");
}

static int chosen_cursor = 0;
static int currx;
static int curry;
static bool savedb = false;

grampsPick Gramps::pickProcess(const QPoint &p, Qt::MouseButton b) {
    grampsPick gp;
    if (b == Qt::LeftButton || b == Qt::RightButton) {
        chosen_cursor = 2;
    }
    if (chosen_cursor) {
        gp = fromPick(p);
        chosen_cursor = 0;
    }
    return gp;

}
grampsPick Gramps::doubleClickProcess(const QPoint &p, Qt::MouseButton b) {
    grampsPick gp;
    if (b != Qt::RightButton) {
        chosen_cursor = 2;
        gp =  fromPick(p);
        chosen_cursor = 0;
    }
    return gp;
}

grampsPick Gramps::fromPick(QPoint p) {
    grampsPick gp;
    gp.objid = 0;
    int height = mainWindow->glWidget->height();
    /* Adjust curry: gl 0,0 is lower left, qt 0,0 is upper left.
   Store current mouse press location in global currx, curry.
   so that call to g0pickprocess and display will know these values
    */
    currx = p.x();
    curry = height - p.y();
    const qreal retinaScale = mainWindow->devicePixelRatio();  // QT5
    mainWindow->glWidget->makeCurrent();
    gp.objid = g0pickprocess(currx*retinaScale, curry*retinaScale, &gp.xyzw);
    if (gp.objid > 0) {
        char name[41];
        int len = getname_(&(gp.objid), name, 40);
        name[len] = '\0';
        gp.name = QString(name);
    } else {
        gp.name = "";
    }
    mainWindow->glWidget->doneCurrent();
    return gp;
}

// grampsPick Gramps::fromPick(QPoint p) {

//     grampsPick gp; // return value

//     GLWidget gl = mainWindow->glWidget;
//     gl.makeCurrent();

//     // 1. Scale logical mouse coordinates to physical Retina pixels
//     const qreal dpr = mainWindow->devicePixelRatioF();
//     //const int glX = qRound(event->position().x() * dpr);
//     const int glX = p.x();
//     // Flip Y: Qt top-left (0,0) -> OpenGL bottom-left (0,0)
//     //const int glY = qRound((height() - event->position().y()) * dpr) - 1;
//     const int glY = p.y() - 1;

//     // 2. Bind QOpenGLWidget's internal FBO (not 0, which grabs the whole QMainWindow)
//     glBindFramebuffer(GL_READ_FRAMEBUFFER, gl.defaultFramebufferObject());

//     float depth = 1.0f;
//     glReadPixels(glX, glY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);

//     gl.doneCurrent();
//
//     // 3. Unproject (glX, glY, depth) to world coordinates
//     GLfloat viewData[16];
//     GLfloat projData[16];

//     glGetFloatv(GL_MODELVIEW_MATRIX, viewData);
//     glGetFloatv(GL_PROJECTION_MATRIX, projData);

//     // QMatrix4x4(const float*) expects row-major data, so transpose OpenGL's column-major output
//     QMatrix4x4 viewMatrix = QMatrix4x4(viewData).transposed();
//     QMatrix4x4 projectionMatrix = QMatrix4x4(projData).transposed();

//     QVector3D winPos(glX, glY, depth);
//     QRect viewport(0, 0, qRound(gl.width() * dpr), qRound(gl.height() * dpr));
//     QVector3D worldPos = winPos.unproject(viewMatrix, projectionMatrix, viewport);

//     gp.xyzw[0] = worldPos.x();
//     gp.xyzw[1] = worldPos.y();
//     gp.xyzw[2] = worldPos.z();
//     gp.xyzw[3] = 1.0f;

//     return gp;
// }

//static
int Gramps::idFromName(const QString name) {
    const char *gname;
    QByteArray b = name.toLocal8Bit();
    gname = b.constData();
    return idname_(gname, name.size());
}

/* interface between fortran gramps functions and variables
   and qtgramps widgets and objects */
void qtGLwindowSize(int *width, int *height) {
    const qreal dpr = mainWindow->glWidget->devicePixelRatio();
    *width  = qRound(mainWindow->glWidget->width() * dpr);
    *height = qRound(mainWindow->glWidget->height() * dpr);
}
void qtReadPixels(int x, int y, int width, int height, GLenum type, GLenum data_type, void* buffer) {
    // return buffer
    // caller has allocated buffer of proper buffer_size = (size_t)width * height * 4;
    mainWindow->glWidget->makeCurrent();
    glBindFramebuffer(GL_READ_FRAMEBUFFER, mainWindow->glWidget->defaultFramebufferObject());
    glReadPixels(x, y, width, height, type, data_type, buffer);
    // if (type == GL_DEPTH_COMPONENT) {
    //     const float* floatBuf = static_cast<const float*>(buffer);
    //     for (int i=0; i<width*height; ++i) {
    //         printf("%f\n", floatBuf[i]);
    //     }
    // }
    mainWindow->glWidget->doneCurrent();
    if (!buffer) return;
}

void setkeys_(int * /*k*/) {
    return;
}

void setpickmatrix_() {
// only if in pick mode (set by pick_ calling setpickcursor_)
  //if (chosen_cursor == PICK_CURSOR) {
  if (chosen_cursor) {
   GLint viewport[4];
   // glGetIntegerv(GL_VIEWPORT,viewport);
   // qt6 puts docked windows into opengl context, so viewport is out
   int width=0, height=0;
   qtGLwindowSize(&width, &height);
   viewport[0] = 0;
   viewport[1] = 0;
   viewport[2] = width;
   viewport[3] = height;
   //fprintf(stderr,"pick matrix %d %d\n", currx, curry);
   const qreal retinaScale = mainWindow->devicePixelRatio();  // QT5
   gluPickMatrix(currx*retinaScale, curry*retinaScale, PICKWIDTH,PICKWIDTH,viewport);
  }
}
void setpickcursor_() {
  chosen_cursor = 1;
  mainWindow->glWidget->setCursor(Qt::PointingHandCursor);
}

void setwinpos_(int *x, int *w, int *y, int *h) {

  if (x||y) {}; // get rid of warnings about unused args
// how to resize only glWidget and have mainWindow adjust?
  QSize delta = QSize(*w, *h) - mainWindow->glWidget->size() + mainWindow->size();
  mainWindow->resize(delta);
}

void qwrite_(char * line, int llen) {
  QString qstr = QString::fromLocal8Bit(line,llen);
  mainWindow->cmdOutput->appendPlainText(qstr);
  if (qstr.startsWith("?")) {
    mainWindow->statusBar()->showMessage(qstr);
  }
  if (qstr.startsWith("!!endsavedb")) savedb = false;
  if (savedb) mainWindow->grampsSave(qstr);
  if (qstr.startsWith("!!startsavedb")) savedb = true;  
  qbuffer += qstr;
}

void updategl_() {
  mainWindow->glWidget->update();
}

/*
void qtext(double x, double y, double z, char *string, int slen) {

 QString astring = QString::fromLocal8Bit(string,slen);
// qDebug() << x << y << z << astring;
 mainWindow->glWidget->renderText(x,y,z,astring);
}
*/

void settimer_(int state) {
  if (state == 0) {
    mainWindow->glWidget->setTimer(false);
  } else {
    mainWindow->glWidget->setTimer(true);
  }
}

int setdevval_(int *dev, float *rval, int *state) {
  //qDebug() << mainWindow;
  if (mainWindow == NULL) return 0;
  if (*state == 0) {
    mainWindow->controlWidget->setValue(*dev, *rval, false);
  } else {
    mainWindow->controlWidget->setValue(*dev, *rval, true);
  }
  return 1;
}

//void snapscreen_(char *filename, int width, int height, const uchar *rgbbuff) {
//  QImage screen = QImage(rgbbuff, width, height, width*3, QImage::Format_RGB888);
//  screen.mirrored().save(filename,0,100);
//}
