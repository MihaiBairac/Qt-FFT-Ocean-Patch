/* Author: BAIRAC MIHAI */

#include "mainopenglwindow.h"
#include "renderthread.h"
#include <QApplication>
#include <QInputEvent>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLFramebufferObject>
#include <QGridLayout>

MainOpenGLWindow::MainOpenGLWindow(QWindow *pParent, QSharedPointer<Config> pConfig)
    : QWindow(pParent)
    , m_pConfig(pConfig)
{
    Q_ASSERT(m_pConfig != nullptr);

    this->setSurfaceType(QWindow::OpenGLSurface);

    Initialize();
}

MainOpenGLWindow::~MainOpenGLWindow()
{
    Destroy();
}

void MainOpenGLWindow::Initialize()
{
    qDebug() << "From main/gui thread: " << QThread::currentThreadId();

    InitGLContext();

    StartRenderThread();
}

void MainOpenGLWindow::Destroy()
{
    m_IsShuttingDown = true;

    // QScopedPointer(s) are released automatically
}

void MainOpenGLWindow::InitGLContext()
{
    QSurfaceFormat Format;
    Format.setDepthBufferSize(24);
    Format.setStencilBufferSize(8);
    Format.setSamples(16);

    // Request OpenGL 4.4 core
    if (QOpenGLContext::openGLModuleType() == QOpenGLContext::LibGL)
    {
        qDebug("Requesting OpenGL core context");

        int glMajorVer = m_pConfig->Rendering.OpenGLContext.MajorVersion;
        int glMinorVer = m_pConfig->Rendering.OpenGLContext.MinorVersion;
        Format.setVersion(glMajorVer, glMinorVer);

        if (m_pConfig->Rendering.OpenGLContext.IsCoreProfile)
        {
            Format.setProfile(QSurfaceFormat::CoreProfile);
        }
        else
        {
            Format.setProfile(QSurfaceFormat::CompatibilityProfile);
        }

        if (m_pConfig->Rendering.OpenGLContext.IsDebugContext)
        {
            Format.setOption(QSurfaceFormat::DebugContext);
        }

        if (false == m_pConfig->Rendering.OpenGLContext.IsVSyncON)
        {
            Format.setSwapInterval(0); // turn VSync OFF
        }

        Format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    }

    m_pGLContext.reset(new QOpenGLContext());
    m_pGLContext->setFormat(Format);
    bool Success = m_pGLContext->create();
    Q_ASSERT(Success);

    QWindow::setFormat(Format);
}

void MainOpenGLWindow::StartRenderThread()
{
    // The idea:
    // the Renderer Thread renders a complex scene in an offscreen FBO (native GL logic) via a separate thread
    // the Main GL Window presents the ofsscreen FBO scene to screen on the main GUI thread

    //NOTE! At this point is too early and window size is still (0,0)
    m_pRenderThread = new RenderThread(m_pConfig);

    bool Success = QObject::connect(m_pRenderThread, &RenderThread::requestUpdate, this, &QWindow::requestUpdate, Qt::QueuedConnection);
    Q_ASSERT(Success);
    Success = QObject::connect(m_pRenderThread, &QThread::finished, m_pRenderThread, &RenderThread::Shutdown);
    Q_ASSERT(Success);

    // Some GL implementations requres that the currently bound context is
    // made non-current before we set up sharing, so we doneCurrent here
    // and makeCurrent down below while setting up our own context.
    m_pGLContext->doneCurrent();

    // create a 2nd gl context for the render thread and set it as shared with the window GL context
    m_pRenderThread->pGLContext = new QOpenGLContext();
    m_pRenderThread->pGLContext->setFormat(this->m_pGLContext->format());
    m_pRenderThread->pGLContext->setShareContext(this->m_pGLContext.get()); // IMPORTANT !!!
    m_pRenderThread->pGLContext->create();
    m_pRenderThread->pGLContext->moveToThread(m_pRenderThread); // move ctx obj to render thread

    // render thread surface can be created only on the main/guid thread
    m_pRenderThread->pSurface = new QOffscreenSurface();
    m_pRenderThread->pSurface->setFormat(m_pRenderThread->pGLContext->format());
    m_pRenderThread->pSurface->create();
    //

    // move the thread obj to the render thread itself to that objects like: timer, signals all propagete on the render thread correctly
    m_pRenderThread->moveToThread(m_pRenderThread);
    m_pRenderThread->start();
}


bool MainOpenGLWindow::event(QEvent *pEvent)
{
    if (this->isExposed() && false == m_IsShuttingDown) // only if window is visible
    {
        switch (pEvent->type()) {
        case QEvent::UpdateRequest:
            Present();

            CalcFPSAndUpdateTitle();
            return true;

        case QEvent::Close: //fallthrough - on window close
            m_pRenderThread->quit(); // ensure the render thread quits
            return QWindow::event(pEvent);
        default:
            return QWindow::event(pEvent);
        }
    }
    return false;
}

void MainOpenGLWindow::resizeEvent(QResizeEvent *pEvent)
{
    QSize newSize = pEvent->size();
    if (newSize.width() <= 0 || newSize.height() <= 0) // skip invalid sizes
        return;

    m_pGLContext->doneCurrent();;

    m_ViewSize = newSize;

    // call OnResize() on the render thread - QueuedConnection ensures the slot is executed on the render thread
    bool ret = QMetaObject::invokeMethod(m_pRenderThread, "OnResize", Qt::QueuedConnection, Q_ARG(const QSize&, m_ViewSize));
    Q_ASSERT(ret);

    QWindow::resizeEvent(pEvent);
}

void MainOpenGLWindow::Present()
{
    m_pGLContext->makeCurrent(this);

    m_pGLContext->functions()->glViewport(0, 0, m_ViewSize.width(), m_ViewSize.height());

    const QVector4D& ClearColour = m_pConfig->Rendering.FrameBuffer.ClearColour;
    m_pGLContext->functions()->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLContext->functions()->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (m_pRenderThread->GetPresentFbo())
        QOpenGLFramebufferObject::blitFramebuffer(0, m_pRenderThread->GetPresentFbo());

    m_pGLContext->swapBuffers(this); // finish gl frame (also calls doneCurrent())
}


void MainOpenGLWindow::keyReleaseEvent(QKeyEvent *pEvent)
{
    float Val = m_pConfig->Input.KeySpeed;

    Camera::CAMERA_DIRECTIONS CameraDir = Camera::CAMERA_DIRECTIONS::CD_COUNT;
    switch (pEvent->key())
    {
    case Qt::Key_1:
        m_IsDebugWireframeMode = ! m_IsDebugWireframeMode;
        m_pRenderThread->SetDebugWireframeMode(m_IsDebugWireframeMode);
        break;
    case Qt::Key_2:
        m_IsBoatVisible = ! m_IsBoatVisible;
        m_pRenderThread->ToggleBoatVisible(m_IsBoatVisible);
        break;

    case Qt::Key_W:
        CameraDir = Camera::CAMERA_DIRECTIONS::CD_FORWARD;
        break;
    case Qt::Key_S:
        CameraDir = Camera::CAMERA_DIRECTIONS::CD_BACKWARD;
        break;
    case Qt::Key_D:
        CameraDir = Camera::CAMERA_DIRECTIONS::CD_RIGHT;
        break;
    case Qt::Key_A:
        CameraDir = Camera::CAMERA_DIRECTIONS::CD_LEFT;
        break;
    case Qt::Key_U:
        CameraDir = Camera::CAMERA_DIRECTIONS::CD_UP;
        break;
    case Qt::Key_B:
        CameraDir = Camera::CAMERA_DIRECTIONS::CD_DOWN;
        break;
    case Qt::Key_Escape: // exit main app
        m_pRenderThread->quit();
        QApplication::quit();
        break;
    }


    m_pRenderThread->OnKeyRelease(Val, CameraDir);

    QWindow::keyReleaseEvent(pEvent);
}

void MainOpenGLWindow::mouseMoveEvent(QMouseEvent *pEvent)
{
    QPoint center = geometry().center();

    if (pEvent->buttons() & Qt::LeftButton && pEvent->pos() != center)
    {
        QPoint CursorPosDelta = (pEvent->pos() - center);
        QCursor::setPos(QWindow::mapToGlobal(center));

        float Dx = - CursorPosDelta.x() * m_pConfig->Input.MouseSpeed;
        float Dy = - CursorPosDelta.y() * m_pConfig->Input.MouseSpeed;

        m_pRenderThread->OnMouseMove(Dx, Dy);
    }

    QWindow::mouseMoveEvent(pEvent);
}

void MainOpenGLWindow::CalcFPSAndUpdateTitle()
{
    static int StartTime = QTime::currentTime().second(); // Set the initial time to now
    static float Fps = 0.0f;           // Set the initial FPS value to 0.0

    // Set the initial frame count to -1.0 (it gets set to 0.0 on the next line). Because
    // we don't have a start time we simply cannot get an accurate FPS value on our very
    // first read if the time interval is zero, so we'll settle for an FPS value of zero instead.
    static int FrameCount = -1;

    // Here again? Increment the frame count
    FrameCount ++;

    // Get the duration in seconds since the last FPS reporting interval elapsed
    // as the current time minus the interval start time
    int Duration = QTime::currentTime().second() - StartTime;

    const int kTimeInterval = 3; // interval in seconds
    // If the time interval has elapsed...
    if (Duration > kTimeInterval)
    {
        // Calculate the FPS as the number of frames divided by the duration in seconds
        Fps = FrameCount / Duration;
        QString WinTitle = m_pConfig->App.Name + QString(" - FPS: %1").arg(Fps);

        Q_EMIT UpdateWindowTitle(WinTitle);

        // Reset the frame count to zero and set the initial time to be now
        FrameCount = 0;
        StartTime = QTime::currentTime().second();
    }
}
