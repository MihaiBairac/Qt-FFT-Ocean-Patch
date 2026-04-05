/* Author: BAIRAC MIHAI */

#include "renderthread.h"
#include "renderer.h"
#include "config.h"
#include <QApplication>
#include <QOffscreenSurface>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLFramebufferObject>
#include <QTime>

static const float kFrameCountInterval = 60.0f;

RenderThread::RenderThread(QSharedPointer<Config> pConfig)
    : m_pConfig(pConfig)
    , m_pUpdateTimer(new QTimer(this))
    , m_pGLLogger(new QOpenGLDebugLogger(this))
{
    Q_ASSERT(m_pConfig != nullptr);
    m_ViewSize = m_pConfig->Window.size;

    m_NeedsInitGL = true;
}

void RenderThread::Shutdown()
{
    m_IsShuttingDown = true;
    m_pUpdateTimer->stop(); //stop timer

    pGLContext->makeCurrent(pSurface);

    m_pRenderer.reset();
    m_pRenderFbo.reset();
    m_pPresentFbo.reset();
    m_pGLLogger.reset();
    m_pGLFuncs = nullptr;

    /////////////////////////////

    pGLContext->doneCurrent();
    delete pGLContext;

    // schedule this to be deleted only after we're done cleaning up
    pSurface->deleteLater(); // shall be deleted on the GUI thread as it was created on the GUI thread

    m_pUpdateTimer.reset();
}

void RenderThread::run()
{
    qDebug() << Q_FUNC_INFO << " called from thread: " << QThread::currentThreadId();

    bool Success = QObject::connect(m_pUpdateTimer.get(), &QTimer::timeout, this, &RenderThread::OnUpdate);
    Q_ASSERT(Success != false);
    m_pUpdateTimer->setInterval(1000.0f / kFrameCountInterval);
    m_pUpdateTimer->start();

    QThread::exec(); // enters event loop and stays there unti QThread::quit() is called - aka while(true){} loop
}

void RenderThread::OnKeyRelease(float Val, Camera::CAMERA_DIRECTIONS CameraDir)
{
    if (m_Resizing.load() || m_IsShuttingDown)
        return;

    m_pRenderer->OnKeyRelease(Val, CameraDir);
}

void RenderThread::OnMouseMove(float Dx, float Dy)
{
    if (m_Resizing.load() || m_IsShuttingDown)
        return;

    m_pRenderer->OnMouseMove(Dx, Dy);
}


QOpenGLFramebufferObject* RenderThread::GetPresentFbo()
{
    if (m_Resizing.load() || m_IsShuttingDown)
        return nullptr;

    return m_pPresentFbo.get();
}

void RenderThread::OnMessageLogged(const QOpenGLDebugMessage &Message)
{
    qDebug() << Q_FUNC_INFO << " called from thread: " << QThread::currentThreadId();

    qDebug() << Message;
}


void RenderThread::OnUpdate()
{
    if (m_Resizing.load() || m_IsShuttingDown)
        return;

    //qDebug() << Q_FUNC_INFO << " called from thread: " << QThread::currentThreadId();

    // NOTE!
    // m_CrrTimeSec - crr time in seconds (counter going forward
    // m_DeltaTimeSec - delta time between rendered frames

    static QTime OldTime = QTime::currentTime();
    QTime CrrTime = QTime::currentTime();
    m_CrrTimeSec = OldTime.msecsTo(CrrTime) / 1000.0f * m_pConfig->Simulation.TimeSpeed;

    Render();

    m_DeltaTimeSec = CrrTime.msecsTo(QTime::currentTime()) / 1000.0f * m_pConfig->Simulation.TimeSpeed;

    Q_EMIT requestUpdate();
}

void RenderThread::OnResize(const QSize& ViewSize)
{
    if (m_IsShuttingDown)
        return;

    m_Resizing.store(true);

    qDebug() << Q_FUNC_INFO << " called from thread: " << QThread::currentThreadId();

    m_ViewSize = ViewSize;

    pGLContext->makeCurrent(pSurface);

    ResizeGL();

    pGLContext->doneCurrent();

    m_Resizing.store(false);
}

void RenderThread::Render()
{
    //qDebug() << Q_FUNC_INFO << " called from thread: " << QThread::currentThreadId();

    pGLContext->makeCurrent(pSurface);

    if (m_NeedsInitGL)
    {
        InitializeGL();
        m_NeedsInitGL = false;
    }

    PaintGL();

    pGLContext->swapBuffers(pSurface); // finish gl frame (also calls doneCurrent())
}

void RenderThread::InitializeGL()
{
    qDebug() << Q_FUNC_INFO << " called from thread: " << QThread::currentThreadId();

    m_pGLFuncs = new QOpenGLFunctions_4_5_Core;
    Q_ASSERT(m_pGLFuncs != nullptr);
    bool Success = m_pGLFuncs->initializeOpenGLFunctions();
    Q_ASSERT(Success != false);

    Success = QObject::connect( m_pGLLogger.get(), &QOpenGLDebugLogger::messageLogged,
                                    this, &RenderThread::OnMessageLogged,
                                    Qt::DirectConnection );
    Q_ASSERT(Success != false);

    Success = m_pGLLogger->initialize();
    if (Success)
    {
        m_pGLLogger->startLogging(QOpenGLDebugLogger::SynchronousLogging);
        m_pGLLogger->enableMessages();
    }

    m_pRenderer.reset(new Renderer(m_pConfig));
    m_pRenderer->Initialize(m_pGLFuncs);

    ResizeGL(); //first time
}

void RenderThread::ResizeGL()
{
    // recrete the render FBOs with the new size
    m_pRenderFbo.reset();
    m_pPresentFbo.reset();

    QOpenGLFramebufferObjectFormat FboFormat;
    FboFormat.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
 //   FboFormat.setSamples(4);

    m_pRenderFbo.reset(new QOpenGLFramebufferObject(m_ViewSize, FboFormat));
    m_pPresentFbo.reset(new QOpenGLFramebufferObject(m_ViewSize, FboFormat));

    m_pGLFuncs->glViewport(0, 0, m_ViewSize.width(), m_ViewSize.height());

    m_pRenderer->Resize(m_ViewSize);
}

void RenderThread::PaintGL()
{
    m_pRenderer->Update(m_CrrTimeSec, m_DeltaTimeSec);

    //
    m_pRenderFbo->bind();
    m_pGLFuncs->glViewport(0, 0, m_ViewSize.width(), m_ViewSize.height());

    m_pRenderer->Render(m_pRenderFbo.get());

    // We need to flush the contents to the FBO before posting
    // the texture to the other thread, otherwise, we might
    // get unexpected results.
    m_pGLFuncs->glFinish();
    m_pRenderFbo->release();

    m_pRenderer->BlitFBOs(m_pRenderFbo.get());

    qSwap(m_pRenderFbo, m_pPresentFbo); // swap fbos
}

void RenderThread::SetDebugWireframeMode(bool Val)
{
    m_pRenderer->SetDebugWireframeMode(Val);
}

void RenderThread::ToggleBoatVisible(bool Val)
{
    m_pRenderer->ToggleBoatVisible(Val);
}
