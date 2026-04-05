/* Author: BAIRAC MIHAI */

#include "renderer.h"
#include "config.h"
#include "ocean.h"
#include "textrenderer.h"
#include "gltfmodelrenderer.h"
#include "fireRaymarch.h"
#include "fireParticles.h"
#include <QOpenGLFunctions_4_5_Core> // GL 4.5 core
#include <QOpenGLFramebufferObject>

#ifdef USE_4_CAMERAS
constexpr static const float c_OrtoSizeFactor = 0.33f;
#endif

Renderer::Renderer(QSharedPointer<Config> pConfig)
    : m_pConfig(pConfig)
    , m_pCamera(new Camera())
#ifdef USE_4_CAMERAS
    , m_pFrontCamera(new Camera())
    , m_pLeftCamera(new Camera())
    , m_pTopCamera(new Camera())
#endif
    , m_pOcean(new Ocean(pConfig))
    , m_pTextRenderer(new TextRenderer)
    , m_pGLTFModelRenderer(new GLTFModelRenderer)
    , m_pFireRaymarch(new FireRaymarch())
{
    Q_ASSERT(m_pConfig != nullptr);
}

Renderer::~Renderer()
{
    // QScopedPointer(s) are released automatically

    m_pGLFuncs = nullptr;
}

void Renderer::Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs)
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
    m_pGLFuncs->glEnable(GL_DEPTH_TEST); //enabled on demand

    // Point Size
    //m_pGLFuncs->glPointSize(10.0f);
    //m_pGLFuncs->glEnable(GL_PROGRAM_POINT_SIZE);

    // Anti-Aliasing Sample Mode
    m_pGLFuncs->glEnable(GL_MULTISAMPLE); //anti-aliasing

    /////////////////
    m_pCamera->SetPosition(m_pConfig->Scene.Camera.InitialPosition);
    m_pTextRenderer->AddText("Perspective", {5.0f, 1280.0f}, QVector3D(0.0f, 0.0f, 1.0f));

#ifdef USE_4_CAMERAS
    m_pFrontCamera->SetFrontViewOnly(true);
    m_pFrontCamera->SetPosition(QVector3D(QVector3D(150.0f, 0.0f, 350.0f)));
    m_pTextRenderer->AddText("Front", {5.0f, 390.0f}, QVector3D(0.0f, 0.0f, 1.0f));

    m_pLeftCamera->SetLeftViewOnly(true);
    m_pLeftCamera->SetPosition(QVector3D(680.0f, 0.0f, 350.0f));
    m_pTextRenderer->AddText("Left", {5.0f, 1250.0f}, QVector3D(0.0f, 0.0f, 1.0f));

    m_pTopCamera->SetTopViewOnly(true);
    m_pTopCamera->SetPosition(QVector3D(150.0f, 345.0f, 350.0f));
    m_pTextRenderer->AddText("Top", {5.0f, 1250.0f}, QVector3D(0.0f, 0.0f, 1.0f));

    //
    m_pFrontCamera->UpdateOrientationWithMouse(0, 0);
    m_pLeftCamera->UpdateOrientationWithMouse(0, 0);
    m_pTopCamera->UpdateOrientationWithMouse(0, 0);
#endif

    m_pOcean->Initialize(m_pGLFuncs);
    m_pGLTFModelRenderer->Initialize(m_pConfig, m_pGLFuncs, "D:/Qt_Projects/Qt_FFT_Ocean_GL/resources/models/marlow_boat.glb", //TODO
                                    GLTFModelRenderer::LoadingFlags::GE_LF_TRANSFORM_POS | GLTFModelRenderer::LoadingFlags::GE_LF_TEXTURED | GLTFModelRenderer::LoadingFlags::GE_LF_LIT);

    m_pTextRenderer->Initialize(m_pGLFuncs);


    m_pFireRaymarch->Initialize(m_pGLFuncs);

    constexpr int fireCount = 1;//1000;
    m_FireContainer.resize(fireCount);
    for (QSharedPointer<FireParticles>& firePtr : m_FireContainer)
    {
        firePtr.reset(new FireParticles(QVector3D(std::rand() % fireCount + 100.0f, std::rand() % 100, std::rand() % fireCount + 30.0f),
                              QVector3D((float)(std::rand() % fireCount) / (float)fireCount,
                                         (float)(std::rand() % fireCount) / (float)fireCount,
                                         (float)(std::rand() % fireCount) / (float)fireCount)));
        firePtr->Initialize(m_pGLFuncs);
    }
}


void Renderer::Resize(const QSize& Size)
{
    // Viewport
    m_ViewSize = Size;

#ifdef USE_4_CAMERAS
    // resize the 4 camera views

    // perspective view
    const QRect c_PerspViewRect{0, 0, (int)(Size.width() * c_OrtoSizeFactor * 2.0f), Size.height()};
    m_PerspectiveView = c_PerspViewRect;

    const QRect c_OrthoViewRect{0, 0, (int)(Size.width() * c_OrtoSizeFactor), (int)(Size.height() * c_OrtoSizeFactor)};
    m_OrtographicView = c_OrthoViewRect;

    QOpenGLFramebufferObjectFormat FboFormat;
    FboFormat.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);

    m_pPerspectiveFbo.reset(new QOpenGLFramebufferObject(m_PerspectiveView.size(), FboFormat));
    m_pFrontFbo.reset(new QOpenGLFramebufferObject(m_OrtographicView.size(), FboFormat));
    m_pLeftFbo.reset(new QOpenGLFramebufferObject(m_OrtographicView.size(), FboFormat));
    m_pTopFbo.reset(new QOpenGLFramebufferObject(m_OrtographicView.size(), FboFormat));
#endif

    m_pGLFuncs->glViewport(0, 0, m_ViewSize.width(), m_ViewSize.height());
    UpdateCameraMatrices();

    m_pTextRenderer->ResizeView({0, 0, m_ViewSize.width(), m_ViewSize.height()});
}

void Renderer::Update(float CrrTimeSec, float DeltaTimeSec)
{
    m_pOcean->Update(CrrTimeSec);

    m_pFireRaymarch->Update(CrrTimeSec, DeltaTimeSec);
    for (QSharedPointer<FireParticles>& firePtr : m_FireContainer)
    {
        firePtr->Update(CrrTimeSec, DeltaTimeSec);
    }
}

void Renderer::Render(QOpenGLFramebufferObject* pRenderFBO)
{
    const QVector4D& ClearColour = m_pConfig->Rendering.FrameBuffer.ClearColour;

#ifdef USE_4_CAMERAS
    m_pGLFuncs->glClearColor(0, 0, 0, 1); // black window
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // perspective view
    m_pPerspectiveFbo->bind();

    m_pGLFuncs->glViewport(m_PerspectiveView.x(), m_PerspectiveView.y(), m_PerspectiveView.width(), m_PerspectiveView.height());

    m_pGLFuncs->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pGLFuncs->glEnable(GL_DEPTH_TEST);

    m_pOcean->Render(*m_pCamera);
    m_pGLTFModelRenderer->Draw(*m_pCamera);

    m_pGLFuncs->glDisable(GL_DEPTH_TEST);

    m_pTextRenderer->Render(0);

    // ortographic views
    m_pGLFuncs->glViewport(m_OrtographicView.x(), m_OrtographicView.y(), m_OrtographicView.width(), m_OrtographicView.height());


    // front view
    m_pFrontFbo->bind();

    m_pGLFuncs->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pGLFuncs->glEnable(GL_DEPTH_TEST);

    m_pOcean->Render(*m_pFrontCamera);
    m_pGLTFModelRenderer->Draw(*m_pFrontCamera);

    m_pGLFuncs->glDisable(GL_DEPTH_TEST);

    m_pTextRenderer->Render(1);

    // left view
    m_pLeftFbo->bind();

    m_pGLFuncs->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pGLFuncs->glEnable(GL_DEPTH_TEST);

    m_pOcean->Render(*m_pLeftCamera);
    m_pGLTFModelRenderer->Draw(*m_pLeftCamera);

    m_pGLFuncs->glDisable(GL_DEPTH_TEST);

    m_pTextRenderer->Render(2);

    // top view
    m_pTopFbo->bind();

    m_pGLFuncs->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pGLFuncs->glEnable(GL_DEPTH_TEST);

    m_pOcean->Render(*m_pTopCamera);
    m_pGLTFModelRenderer->Draw(*m_pTopCamera);

    m_pGLFuncs->glDisable(GL_DEPTH_TEST);

    m_pTextRenderer->Render(3);

    m_pTopFbo->release();
    // we release the previous fbo by binding to the render one!
    //pRenderFBO->bind();
    //

    // postion views on main view
    // const int c_BorderSize = 5; // in px
    // const int c_HalfBorderSize = c_BorderSize / 2;

    // const QMargins c_Margins{c_HalfBorderSize, c_HalfBorderSize, c_HalfBorderSize, c_HalfBorderSize};

    // // viewport screen coords
    // // OX ->
    // //     ^
    // // OY  |

    // constexpr static const float c_DoubleOrtoSizeFactor = c_OrtoSizeFactor * 2.0f;

    // // in the order they are layed out in the window
    // QRect perspectiveDestView{0, 0, (int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), m_ViewSize.height()};
    // perspectiveDestView -= c_Margins;

    // QRect frontDestView{(int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), (int)(m_ViewSize.height() * c_DoubleOrtoSizeFactor), m_ViewSize.width(), m_ViewSize.height()};
    // frontDestView -= c_Margins;

    // QRect leftDestView{(int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), (int)(m_ViewSize.height() * c_OrtoSizeFactor), m_ViewSize.width(), (int)(m_ViewSize.height() * c_OrtoSizeFactor)};
    // leftDestView -= c_Margins;

    // QRect topDestView{(int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), 0, m_ViewSize.width(), (int)(m_ViewSize.height() * c_OrtoSizeFactor)};
    // topDestView -= c_Margins;

    // // blit main view
    // QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, perspectiveDestView, m_pPerspectiveFbo.get(), m_PerspectiveView);

    // // blit secondary views from bottom to top height (0 -> height)
    // QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, topDestView, m_pTopFbo.get(), m_OrtographicView);
    // QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, leftDestView, m_pLeftFbo.get(), m_OrtographicView);
    // QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, frontDestView, m_pFrontFbo.get(), m_OrtographicView);

#else
    m_pGLFuncs->glViewport(0, 0, m_ViewSize.width(), m_ViewSize.height());
    m_pGLFuncs->glClearColor(ClearColour[0], ClearColour[1], ClearColour[2], ClearColour[3]);
    m_pGLFuncs->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_pOcean->Render(*m_pCamera);
    m_pGLTFModelRenderer->Draw(*m_pCamera);

    m_pTextRenderer->Render(0);

     m_pFireRaymarch->Render(*m_pCamera);
     for (QSharedPointer<FireParticles>& firePtr : m_FireContainer)
     {
         firePtr->Render(*m_pCamera);
     };

#endif
}

void Renderer::BlitFBOs(QOpenGLFramebufferObject* pRenderFBO)
{
#ifdef USE_4_CAMERAS
    // postion views on main view
    const int c_BorderSize = 5; // in px
    const int c_HalfBorderSize = c_BorderSize / 2;

    const QMargins c_Margins{c_HalfBorderSize, c_HalfBorderSize, c_HalfBorderSize, c_HalfBorderSize};

    // viewport screen coords
    // OX ->
    //     ^
    // OY  |

    constexpr static const float c_DoubleOrtoSizeFactor = c_OrtoSizeFactor * 2.0f;

    // in the order they are layed out in the window
    QRect perspectiveDestView{0, 0, (int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), m_ViewSize.height()};
    perspectiveDestView -= c_Margins;

    QRect frontDestView{(int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), (int)(m_ViewSize.height() * c_DoubleOrtoSizeFactor), m_ViewSize.width(), m_ViewSize.height()};
    frontDestView -= c_Margins;

    QRect leftDestView{(int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), (int)(m_ViewSize.height() * c_OrtoSizeFactor), m_ViewSize.width(), (int)(m_ViewSize.height() * c_OrtoSizeFactor)};
    leftDestView -= c_Margins;

    QRect topDestView{(int)(m_ViewSize.width() * c_DoubleOrtoSizeFactor), 0, m_ViewSize.width(), (int)(m_ViewSize.height() * c_OrtoSizeFactor)};
    topDestView -= c_Margins;

    // blit main view
    QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, perspectiveDestView, m_pPerspectiveFbo.get(), m_PerspectiveView);

    // blit secondary views from bottom to top height (0 -> height)
    QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, topDestView, m_pTopFbo.get(), m_OrtographicView);
    QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, leftDestView, m_pLeftFbo.get(), m_OrtographicView);
    QOpenGLFramebufferObject::blitFramebuffer(pRenderFBO, frontDestView, m_pFrontFbo.get(), m_OrtographicView);
#endif
}

void Renderer::OnKeyRelease(float Val, Camera::CAMERA_DIRECTIONS CameraDir)
{
    m_pCamera->UpdatePositionWithKeyboard(Val, CameraDir);
    UpdateCameraMatrices();

    //qDebug() << "-----------------------------------";
}

void Renderer::OnMouseMove(float Dx, float Dy)
{
    m_pCamera->UpdateOrientationWithMouse(Dx, Dy);
    UpdateCameraMatrices();
}

void Renderer::UpdateCameraMatrices()
{    
#ifdef USE_4_CAMERAS
    m_pCamera->UpdateViewMatrix();
    m_pCamera->UpdatePerspectiveProjectionMatrix(m_pConfig->Scene.Camera.InitialFieldOfView, m_PerspectiveView.width() / (float)m_PerspectiveView.height(), m_pConfig->Scene.Camera.InitialZNear, m_pConfig->Scene.Camera.InitialZFar);
    m_pFrontCamera->UpdateViewMatrix();
    m_pFrontCamera->UpdateOrtographicProjectionMatrix(0.0f, m_OrtographicView.width(), 0.0f, m_OrtographicView.height()/2, m_pConfig->Scene.Camera.InitialZNear, m_pConfig->Scene.Camera.InitialZFar);
    m_pLeftCamera->UpdateViewMatrix();
    m_pLeftCamera->UpdateOrtographicProjectionMatrix(0.0f, m_OrtographicView.width(), 0.0f, m_OrtographicView.height()/2, m_pConfig->Scene.Camera.InitialZNear, m_pConfig->Scene.Camera.InitialZFar);
    m_pTopCamera->UpdateViewMatrix();
    m_pTopCamera->UpdateOrtographicProjectionMatrix(0.0f, m_OrtographicView.width(), 0.0f, m_OrtographicView.height()/2, m_pConfig->Scene.Camera.InitialZNear, m_pConfig->Scene.Camera.InitialZFar);
#else
    m_pCamera->UpdateViewMatrix();
    m_pCamera->UpdatePerspectiveProjectionMatrix(m_pConfig->Scene.Camera.InitialFieldOfView, m_ViewSize.width() / (float)m_ViewSize.height(), m_pConfig->Scene.Camera.InitialZNear, m_pConfig->Scene.Camera.InitialZFar);
#endif
}

void Renderer::SetDebugWireframeMode(bool Val)
{
    m_pOcean->SetDebugWireframeMode(Val);
    m_pGLTFModelRenderer->SetDebugWireframeMode(Val);
    m_pTextRenderer->SetDebugWireframeMode(Val);
}

void Renderer::ToggleBoatVisible(bool Val)
{
    m_pGLTFModelRenderer->ToggleBoatVisible(Val);
}
