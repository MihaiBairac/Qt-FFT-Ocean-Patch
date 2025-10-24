/* Author: BAIRAC MIHAI */

#ifndef RENDERER_H
#define RENDERER_H

#include "Camera.h"
#include <QSize>
#include <QSharedPointer>
#include <QScopedPointer>

struct Config;
class QOpenGLFunctions_4_4_Core;
class Camera;
class Ocean;

class Renderer
{
public:
    Renderer(QSharedPointer<Config> pConfig);
    ~Renderer();

    void Initialize(QOpenGLFunctions_4_4_Core *pGLFuncs);
    void Resize(const QSize& Size);
    void Update(float DeltaTimeSec);
    void Render();

    void OnKeyRelease(float Val, Camera::CAMERA_DIRECTIONS CameraDir);
    void OnMouseMove(float Dx, float Dy);
    void UpdateCameraMatrices();

private:
    QSharedPointer<Config> m_pConfig;
    QOpenGLFunctions_4_4_Core *m_pGLFuncs = nullptr;

    QScopedPointer<Camera> m_pCamera;
    QScopedPointer<Ocean> m_pOcean;

    QSize m_ViewSize;
};


#endif // RENDERER_H
