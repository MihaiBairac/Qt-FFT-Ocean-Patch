/* Author: BAIRAC MIHAI */

#ifndef FIRE_PARTICLES_H
#define FIRE_PARTICLES_H

#include <QScopedPointer>
#include <QVector3D>
#include <QVector4D>

class QOpenGLFunctions_4_5_Core;
class QOpenGLBuffer;
class QOpenGLVertexArrayObject;
class QOpenGLShaderProgram;
class Camera;

class FireParticles
{
 public:
    FireParticles(const QVector3D& pos, const QVector3D& colour);
    ~FireParticles();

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


    unsigned int m_SSBOId;

    QScopedPointer<QOpenGLShaderProgram> m_pSimulationProgram;
    QScopedPointer<QOpenGLShaderProgram> m_pRenderProgram;

    struct Particle
    {
        QVector4D pos_age;   // xyz = position, w = age
        QVector4D vel_life;  // xyz = velocity, w = lifetime
        QVector4D params;    // x = size, y = temperature, z = seed, w = unused - TODO
    };
    int m_ParticleCount;

    QVector3D m_Pos;
    QVector3D m_Colour;

    bool m_IsDebugWireframeMode = false;

};

#endif // FIRE_PARTICLES_H
