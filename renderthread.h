/* Author: BAIRAC MIHAI */

#ifndef RENDERTHREAD_H
#define RENDERTHREAD_H

#include "Camera.h"
#include <QOpenGLDebugLogger>
#include <QSharedPointer>
#include <QScopedPointer>
#include <QThread>
#include <QTimer>


struct Config;
class QOffscreenSurface;
class QOpenGLContext;
class QOpenGLFunctions_4_5_Core;
class QOpenGLFramebufferObject;
class QTimer;
class Renderer;

class RenderThread : public QThread
{
    Q_OBJECT
public:
    explicit RenderThread(QSharedPointer<Config> pConfig);
    Q_SLOT void Shutdown();

    Q_INVOKABLE void OnResize(const QSize& ViewSize);

    void OnKeyRelease(float Val, Camera::CAMERA_DIRECTIONS CameraDir);
    void OnMouseMove(float Dx, float Dy);

    QOpenGLFramebufferObject* GetPresentFbo();

    QOffscreenSurface *pSurface = nullptr;
    QOpenGLContext *pGLContext = nullptr;

    Q_SIGNAL void requestUpdate();

    void SetDebugWireframeMode(bool Val);
    void ToggleBoatVisible(bool Val);

protected:
    void run() override;

private:
    Q_SLOT void OnMessageLogged(const QOpenGLDebugMessage& Message);
    Q_SLOT void OnUpdate();

    void Render();

    void InitializeGL();
    void ResizeGL();
    void PaintGL();

    QSharedPointer<Config> m_pConfig;

    QScopedPointer<QTimer> m_pUpdateTimer;
    float m_CrrTimeSec = 0.0f;
    float m_DeltaTimeSec = 0.0f;

    QOpenGLFunctions_4_5_Core *m_pGLFuncs = nullptr;
    QScopedPointer<QOpenGLDebugLogger> m_pGLLogger;

    QScopedPointer<QOpenGLFramebufferObject> m_pRenderFbo;
    QScopedPointer<QOpenGLFramebufferObject> m_pPresentFbo;
    QSize m_ViewSize;

    QScopedPointer<Renderer> m_pRenderer;
    bool m_NeedsInitGL = false;

    std::atomic<bool> m_Resizing = false;
    bool m_IsShuttingDown = false;
};

#endif // RENDERTHREAD_H
