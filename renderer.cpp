/* Author: BAIRAC MIHAI */

#include "renderer.h"
#include "config.h"
#include "Ocean.h"
#include <QOpenGLFunctions_4_4_Core>

Renderer::Renderer(QSharedPointer<Config> pConfig)
    : m_pConfig(pConfig)
    , m_pCamera(new Camera())
    , m_pOcean(new Ocean(pConfig))
{
    Q_ASSERT(m_pConfig != nullptr);
}

Renderer::~Renderer()
{
    // QScopedPointer(s) are released automatically

    m_pGLFuncs = nullptr;
}

void Renderer::Initialize(QOpenGLFunctions_4_4_Core *pGLFuncs)
{
    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    // Print OpenGL Renderer context information
    qDebug() << "///////////////// OpenGL Renderer Info ////////////////\n";
    qDebug() << "Vendor: " << (char*)(m_pGLFuncs->glGetString(GL_VENDOR));
    qDebug() << "Renderer: " << (char*)(m_pGLFuncs->glGetString(GL_RENDERER));
    qDebug() << "Version: " << (char*)(m_pGLFuncs->glGetString(GL_VERSION));
    qDebug() << "GLSL: " << (char*)(m_pGLFuncs->glGetString(GL_SHADING_LANGUAGE_VERSION));

    // Cull Face
    m_pGLFuncs->glCullFace(GL_BACK);
    m_pGLFuncs->glEnable(GL_CULL_FACE);

    // Facing
    m_pGLFuncs->glFrontFace(GL_CCW);
    //
    // Depth
    //glClearDepth(1.0f);
    //glDepthRange(0.0f, 1.0f);
    m_pGLFuncs->glClearDepthf(1.0f);
    m_pGLFuncs->glDepthRangef(0.0f, 1.0f);
    m_pGLFuncs->glDepthFunc(GL_LESS);
    m_pGLFuncs->glEnable(GL_DEPTH_TEST);

    // Point Size
    //m_pGL->glPointSize(1.0f);
    m_pGLFuncs->glEnable(GL_PROGRAM_POINT_SIZE);

    // Anti-Aliasing Sample Mode
    m_pGLFuncs->glEnable(GL_MULTISAMPLE); //anti-aliasing

    /////////////////
    m_pCamera->SetPosition(m_pConfig->Scene.Camera.InitialPosition);

    m_pOcean->Initialize(m_pGLFuncs);
}


void Renderer::Resize(const QSize& Size)
{
    // Viewport
    m_ViewSize = Size;
    m_pGLFuncs->glViewport(0, 0, Size.width(), Size.height());

    UpdateCameraMatrices();
}

void Renderer::Update(float DeltaTimeSec)
{
    m_pOcean->Update(*m_pCamera, DeltaTimeSec);
}

void Renderer::Render()
{
    m_pGLFuncs->glViewport(0, 0, m_ViewSize.width(), m_ViewSize.height());

    const QVector4D& ClearColour = m_pConfig->Rendering.FrameBuffer.ClearColour;
    m_pGLFuncs->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pOcean->Render();
}

void Renderer::OnKeyRelease(float Val, Camera::CAMERA_DIRECTIONS CameraDir)
{
    m_pCamera->UpdatePositionWithKeyboard(Val, CameraDir);
    UpdateCameraMatrices();
}

void Renderer::OnMouseMove(float Dx, float Dy)
{
    m_pCamera->UpdateOrientationWithMouse(Dx, Dy);
    UpdateCameraMatrices();
}

void Renderer::UpdateCameraMatrices()
{
    m_pCamera->UpdateViewMatrix();
    m_pCamera->UpdatePerspectiveProjectionMatrix(m_pConfig->Scene.Camera.InitialFieldOfView, m_ViewSize.width() / (float)m_ViewSize.height(), m_pConfig->Scene.Camera.InitialZNear, m_pConfig->Scene.Camera.InitialZFar);
}
