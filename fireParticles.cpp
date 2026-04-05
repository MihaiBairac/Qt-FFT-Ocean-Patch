/* Author: BAIRAC MIHAI */

#include "fireParticles.h"
#include "camera.h"
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>
#include <math.h>

#define COMPUTE_THREAD_COUNT 512


FireParticles::FireParticles(const QVector3D& pos, const QVector3D& colour)
    : m_Pos(pos)
    , m_Colour(colour)
{

}

FireParticles::~FireParticles()
{
    Destroy();
}


void FireParticles::Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs)
{
    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    // shader setup

    // Simulation program
    QOpenGLShader ComputeShader(QOpenGLShader::Compute);
    bool Success = ComputeShader.compileSourceFile(":/resources/shaders/FireParticles.comp.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile compute shader";
    }
    m_pSimulationProgram.reset(new QOpenGLShaderProgram());
    Success = m_pSimulationProgram->addShader(&ComputeShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pSimulationProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to link!";
    }

    // Render program
    m_pRenderProgram.reset(new QOpenGLShaderProgram());
    QOpenGLShader vertexShader(QOpenGLShader::Vertex);
    Success = vertexShader.compileSourceFile(":/resources/shaders/FireParticles.vert.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile vertex shader!";
    }
    QOpenGLShader fragmentShader(QOpenGLShader::Fragment);
    Success = fragmentShader.compileSourceFile(":/resources/shaders/FireParticles.frag.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile fragment shader!";
    }
    Success = m_pRenderProgram->addShader(&vertexShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pRenderProgram->addShader(&fragmentShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pRenderProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to link!";
    }

    // uniforms
    m_pSimulationProgram->bind();
    m_pSimulationProgram->setUniformValue(m_pSimulationProgram->uniformLocation("u_emitterPos"), m_Pos);
    m_pSimulationProgram->release();

    m_pRenderProgram->bind();
    m_pRenderProgram->setUniformValue(m_pRenderProgram->uniformLocation("u_colour"), m_Colour);
    m_pRenderProgram->release();

    //////////////////////////////////////////
    // define a quad geometry (4 vertices) to be used a sprite

    // triangle strip, coords in [-1, 1] interval
    float quad[] = {-1.0, -1.0, 1.0, -1.0, -1.0, 1.0, 1.0, 1.0};

    m_pVBO.reset(new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer));
    m_pVBO->create();
    m_pVBO->bind();
    m_pVBO->allocate((const void*)quad, sizeof(quad));
    m_pVBO->release();

    m_pVAO.reset(new QOpenGLVertexArrayObject());
    m_pVAO->create();
    m_pVAO->bind();

    m_pVBO->bind();
    // pos attr
    int posAttrLoc = m_pRenderProgram->attributeLocation("a_quadPos");

    constexpr int c_tupleSize = 2;
    m_pRenderProgram->setAttributeArray(posAttrLoc, GL_FLOAT, 0, c_tupleSize, sizeof(float) * c_tupleSize);
    m_pRenderProgram->enableAttributeArray(posAttrLoc);;

    m_pVAO->release();
    m_pVBO->release();

    // SSBO buffer setup
    m_ParticleCount = 5000;

    m_pGLFuncs->glGenBuffers(1, &m_SSBOId);
    m_pGLFuncs->glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_SSBOId);

    m_pGLFuncs->glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_SSBOId); // use binding point 0

    // Allocate memory and upload data
    m_pGLFuncs->glBufferData(GL_SHADER_STORAGE_BUFFER, m_ParticleCount * sizeof(Particle), nullptr, GL_DYNAMIC_DRAW);

    m_pGLFuncs->glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void FireParticles::Destroy()
{
    // QScopedPointer(s) are released automatically

    //
    m_pGLFuncs = nullptr;
}

void FireParticles::InitShaders()
{
 //TODO
}

void FireParticles::Update(float CrrTimeSec, float DeltaTimeSec)
{
    m_pSimulationProgram->bind();
    m_pSimulationProgram->setUniformValue(m_pSimulationProgram->uniformLocation("u_dt"), DeltaTimeSec);
    m_pSimulationProgram->setUniformValue(m_pSimulationProgram->uniformLocation("u_time"), CrrTimeSec * 0.1f);
    m_pSimulationProgram->release();

    m_pRenderProgram->bind();
    m_pRenderProgram->setUniformValue(m_pRenderProgram->uniformLocation("u_time"), CrrTimeSec * 0.1f);
    m_pRenderProgram->release();
}

void FireParticles::Render(const Camera& Camera)
{
    // Compute
    m_pSimulationProgram->bind();
    m_pGLFuncs->glDispatchCompute(m_ParticleCount / COMPUTE_THREAD_COUNT, 1, 1);
    m_pGLFuncs->glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);


    // Render
    m_pGLFuncs->glEnable(GL_BLEND);
    m_pGLFuncs->glBlendEquation(GL_FUNC_ADD); //default
//    m_pGLFuncs->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // transparent
    m_pGLFuncs->glBlendFunc(GL_SRC_ALPHA, GL_ONE); // looks great
    //m_pGLFuncs->glBlendFunc(GL_ONE, GL_ONE); //additive - too bight
    m_pGLFuncs->glDepthMask(GL_FALSE);

    m_pRenderProgram->bind();
    m_pRenderProgram->setUniformValue(m_pRenderProgram->uniformLocation("u_view"), Camera.GetViewMatrix());
    m_pRenderProgram->setUniformValue(m_pRenderProgram->uniformLocation("u_proj"), Camera.GetProjectionMatrix());

    m_pGLFuncs->glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_SSBOId);

    m_pVAO->bind();
    m_pGLFuncs->glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, m_ParticleCount);

    m_pVAO->release();
    m_pRenderProgram->release();

    m_pGLFuncs->glDisable(GL_BLEND);
    m_pGLFuncs->glDepthMask(GL_TRUE);
}
