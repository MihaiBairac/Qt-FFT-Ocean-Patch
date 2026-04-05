/* Author: BAIRAC MIHAI */

#ifndef RENDERER_H
#define RENDERER_H

#include "Camera.h"
#include <QSize>
#include <QSharedPointer>
#include <QScopedPointer>

//#define USE_4_CAMERAS


struct Config;
class QOpenGLFunctions_4_5_Core;
class QOpenGLFramebufferObject;
class Ocean;
class TextRenderer;
class GLTFModelRenderer;
class FireParticles;
class FireRaymarch;

class Renderer
{
public:
    Renderer(QSharedPointer<Config> pConfig);
    ~Renderer();

    void Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs);
    void Resize(const QSize& Size);
    void Update(float CrrTimeSec, float DeltaTimeSec);
    void Render(QOpenGLFramebufferObject* pRenderFBO);

    void BlitFBOs(QOpenGLFramebufferObject *pRenderFBO);

    void OnKeyRelease(float Val, Camera::CAMERA_DIRECTIONS CameraDir);
    void OnMouseMove(float Dx, float Dy);
    void UpdateCameraMatrices();

    void SetDebugWireframeMode(bool Val);
    void ToggleBoatVisible(bool Val);

private:
    QSharedPointer<Config> m_pConfig;
    QOpenGLFunctions_4_5_Core *m_pGLFuncs = nullptr;

    QScopedPointer<Camera> m_pCamera;
    QSize m_ViewSize;

#ifdef USE_4_CAMERAS
    QScopedPointer<Camera> m_pFrontCamera;
    QScopedPointer<Camera> m_pLeftCamera;
    QScopedPointer<Camera> m_pTopCamera;

    QRect m_PerspectiveView;
    QRect m_OrtographicView;

    QScopedPointer<QOpenGLFramebufferObject> m_pPerspectiveFbo;
    QScopedPointer<QOpenGLFramebufferObject> m_pFrontFbo;
    QScopedPointer<QOpenGLFramebufferObject> m_pLeftFbo;
    QScopedPointer<QOpenGLFramebufferObject> m_pTopFbo;
#endif

    QScopedPointer<Ocean> m_pOcean;
    QScopedPointer<TextRenderer> m_pTextRenderer;
    QScopedPointer<GLTFModelRenderer> m_pGLTFModelRenderer;
    QScopedPointer<FireRaymarch> m_pFireRaymarch;
    QVector<QSharedPointer<FireParticles>> m_FireContainer;
};


#endif // RENDERER_H
