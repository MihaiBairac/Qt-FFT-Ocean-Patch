/* Author: BAIRAC MIHAI */

#ifndef FIRE_RAYMARCH_H
#define FIRE_RAYMARCH_H

#include <QScopedPointer>

class QOpenGLFunctions_4_5_Core;
class QOpenGLBuffer;
class QOpenGLVertexArrayObject;
class QOpenGLShaderProgram;
class Camera;

class FireRaymarch
{
 public:
    FireRaymarch();
    ~FireRaymarch();

    void Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs);
    void Destroy();

    void Update(float CrrTimeSec, float DeltaTimeSec);
    void Render(const Camera& Camera);

    void SetDebugWireframeMode(bool Val);

private:

    void InitShaders();

    QOpenGLFunctions_4_5_Core *m_pGLFuncs = nullptr;

    QScopedPointer<QOpenGLBuffer> m_pVBO, m_pIBO;
    QScopedPointer<QOpenGLVertexArrayObject> m_pVAO;

    QScopedPointer<QOpenGLShaderProgram> m_pRaymarchProgram;

    bool m_IsDebugWireframeMode = false;

    unsigned int m_IndexCount = 0;
};

#endif // FIRE_RAYMARCH_H
