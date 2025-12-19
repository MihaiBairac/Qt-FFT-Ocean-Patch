/* Author: BAIRAC MIHAI */

#ifndef MAINOPENGLWINDOW_H
#define MAINOPENGLWINDOW_H

#include "config.h"
#include <QWindow>
#include <QTimer>
#include <QTime>
#include <QScopedPointer>
#include <QSharedPointer>
#include <QInputEvent>

class QOpenGLContext;
class QOpenGLFunctions_4_4_Core;
class RenderThread;
class Camera;

class MainOpenGLWindow : public QWindow
{
    Q_OBJECT
public:
    MainOpenGLWindow(QWindow *pParent = nullptr, QSharedPointer<Config> pConfig = nullptr);
    virtual ~MainOpenGLWindow();

    Q_SIGNAL void UpdateWindowTitle(const QString& Title);

protected:
    bool event(QEvent *pEvent) override;
    void resizeEvent(QResizeEvent *pEvent) override;

private:
    void Initialize();
    void Destroy();

    void Present();

    void InitGLContext();
    void StartRenderThread();

    void ListGLContextInfo();
    void CalcFPSAndUpdateTitle();

    virtual void keyReleaseEvent(QKeyEvent *pEvent) override;
    virtual void mouseMoveEvent(QMouseEvent *pEvent) override;

    RenderThread* m_pRenderThread;
    QScopedPointer<QOpenGLContext> m_pGLContext;

    QSize m_ViewSize;
    bool m_IsShuttingDown = false;

    QSharedPointer<Config> m_pConfig;

    bool m_IsDebugWireframeMode = false;
    bool m_IsBoatVisible = true; // boat is visible by default
};
#endif // MAINOPENGLWINDOW_H
