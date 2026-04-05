/* Author: BAIRAC MIHAI */

#include "fireRaymarch.h"
#include "camera.h"
#include "mathhelper.h"
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>

FireRaymarch::FireRaymarch()
{}

FireRaymarch::~FireRaymarch()
{
    Destroy();
}


void FireRaymarch::Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs)
{
    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    // shader setup
    QOpenGLShader vertexShader(QOpenGLShader::Vertex);
    QOpenGLShader fragmentShader(QOpenGLShader::Fragment);

    // Raymarch program
    m_pRaymarchProgram.reset(new QOpenGLShaderProgram());
    bool Success = vertexShader.compileSourceFile(":/resources/shaders/FireRaymarch.vert.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile vertex shader!";
    }
    Success = fragmentShader.compileSourceFile(":/resources/shaders/FireRaymarch.frag.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile fragment shader!";
    }
    Success = m_pRaymarchProgram->addShader(&vertexShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pRaymarchProgram->addShader(&fragmentShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pRaymarchProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to link!";
    }

    // geometry buffer setup
    m_pVBO.reset(new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer));
    Success = m_pVBO->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pVBO->setUsagePattern(QOpenGLBuffer::StaticDraw);

    constexpr int c_tupleSize = 3;

    // input
    uint numberSlices = 50;//100;
    float halfExtend = 3.0f; // half cylinder height
    float radius = 2.0f;

    //
    uint numberVertices = (numberSlices + 2) * 2 + (numberSlices + 1) * 2;
    uint numberIndices = numberSlices * 3 * 2 + numberSlices * 6;

    float angleStep = (2.0f * PI) / ((float) numberSlices);
    uint vertexCounter = 0;

    std::vector<float> vertices;
    vertices.resize(numberVertices * c_tupleSize);

    // Center bottom
    vertices[vertexCounter * c_tupleSize + 0] = 0.0f;
    vertices[vertexCounter * c_tupleSize + 1] = - halfExtend;
    vertices[vertexCounter * c_tupleSize + 2] = 0.0f;

    vertexCounter++;

    // Bottom
    for (uint i = 0; i < numberSlices + 1; i++)
    {
        float currentAngle = angleStep * (float)i;

        vertices[vertexCounter * c_tupleSize + 0] = cosf(currentAngle) * radius;
        vertices[vertexCounter * c_tupleSize + 1] = - halfExtend;
        vertices[vertexCounter * c_tupleSize + 2] = - sinf(currentAngle) * radius;

        vertexCounter++;
    }

    // Center top
    vertices[vertexCounter * c_tupleSize + 0] = 0.0f;
    vertices[vertexCounter * c_tupleSize + 1] = halfExtend;
    vertices[vertexCounter * c_tupleSize + 2] = 0.0f;

    vertexCounter++;

    // Top
    for (uint i = 0; i < numberSlices + 1; i++)
    {
        float currentAngle = angleStep * (float)i;

        vertices[vertexCounter * c_tupleSize + 0] = cosf(currentAngle) * radius;
        vertices[vertexCounter * c_tupleSize + 1] = halfExtend;
        vertices[vertexCounter * c_tupleSize + 2] = - sinf(currentAngle) * radius;


        vertexCounter++;
    }

    // Sides
    for (uint i = 0; i < numberSlices + 1; i++)
    {
        float currentAngle = angleStep * (float)i;

        float sign = -1.0f;

        for (uint j = 0; j < 2; j++)
        {
            vertices[vertexCounter * c_tupleSize + 0] = cosf(currentAngle) * radius;
            vertices[vertexCounter * c_tupleSize + 1] = halfExtend * sign;
            vertices[vertexCounter * c_tupleSize + 2] = -sinf(currentAngle) * radius;

            vertexCounter++;

            sign = 1.0f;
        }
    }

    uint indexIndices = 0;
    std::vector<uint> indices;
    indices.resize(numberIndices);

    uint centerIndex = 0;
    uint indexCounter = 1;

    // Bottom
    for (uint i = 0; i < numberSlices; i++)
    {
        indices[indexIndices++] = centerIndex;
        indices[indexIndices++] = indexCounter + 1;
        indices[indexIndices++] = indexCounter;

        indexCounter++;
    }
    indexCounter++;

    // Top
    centerIndex = indexCounter;
    indexCounter++;

    for (uint i = 0; i < numberSlices; i++)
    {
        indices[indexIndices++] = centerIndex;
        indices[indexIndices++] = indexCounter;
        indices[indexIndices++] = indexCounter + 1;

        indexCounter++;
    }
    indexCounter++;

    // Sides
    for (uint i = 0; i < numberSlices; i++)
    {
        indices[indexIndices++] = indexCounter;
        indices[indexIndices++] = indexCounter + 2;
        indices[indexIndices++] = indexCounter + 1;

        indices[indexIndices++] = indexCounter + 2;
        indices[indexIndices++] = indexCounter + 3;
        indices[indexIndices++] = indexCounter + 1;

        indexCounter += 2;
    }

    m_pVBO->bind();
    m_pVBO->allocate(vertices.data(), (int)vertices.size() * sizeof(float));
    m_pVBO->release();

    m_pRaymarchProgram->bind();
    m_pRaymarchProgram->setUniformValue(m_pRaymarchProgram->uniformLocation("u_cylinderSize"), QVector2D(radius, halfExtend * 2.0));
    m_pRaymarchProgram->release();

    m_pIBO.reset(new QOpenGLBuffer(QOpenGLBuffer::IndexBuffer));
    Success = m_pIBO->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pIBO->setUsagePattern(QOpenGLBuffer::StaticDraw);

    // GL - CCW
    m_pIBO->bind();
    m_pIBO->allocate(indices.data(), (int)indices.size() * sizeof(uint));
    m_IndexCount = m_pIBO->size() / sizeof(uint);
    m_pIBO->release();

    m_pVAO.reset(new QOpenGLVertexArrayObject());
    Success = m_pVAO->create();
    if (! Success)
    {
        qDebug() << "Failed to create VAO!";
    }

    m_pVAO->bind();

    m_pVBO->bind();

    int posAttrLoc = m_pRaymarchProgram->attributeLocation("a_volumePos");
    m_pRaymarchProgram->setAttributeArray(posAttrLoc, GL_FLOAT, 0, c_tupleSize, sizeof(float) * c_tupleSize);
    m_pRaymarchProgram->enableAttributeArray(posAttrLoc);

    m_pIBO->bind();

    m_pVAO->release();
    m_pVBO->release();
    m_pIBO->release();
}

void FireRaymarch::Destroy()
{
    // QScopedPointer(s) are released automatically

    //
    m_pGLFuncs = nullptr;
}

void FireRaymarch::InitShaders()
{
 //TODO
}

void FireRaymarch::Update(float CrrTimeSec, float DeltaTimeSec)
{
    m_pRaymarchProgram->bind();
    m_pRaymarchProgram->setUniformValue(m_pRaymarchProgram->uniformLocation("u_time"), CrrTimeSec * 0.05f);
    m_pRaymarchProgram->release();
}

void FireRaymarch::Render(const Camera& Camera)
{
    // scale up the fire volume
    QMatrix4x4 model;
    model.scale(QVector3D(10.0f, 10.0f, 10.0f));

    m_pRaymarchProgram->bind();
    m_pRaymarchProgram->setUniformValue(m_pRaymarchProgram->uniformLocation("u_MVP"), Camera.GetProjectionViewMatrix() * model);
    m_pRaymarchProgram->setUniformValue(m_pRaymarchProgram->uniformLocation("u_cameraPos"), Camera.GetPosition());

    m_pGLFuncs->glDepthMask(GL_FALSE);

    m_pGLFuncs->glEnable(GL_BLEND);
    m_pGLFuncs->glBlendEquation(GL_FUNC_ADD); //default
    //m_pGLFuncs->glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); // transparent
    //m_pGLFuncs->glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    m_pGLFuncs->glBlendFunc(GL_SRC_ALPHA, GL_ONE); // looks great
    //m_pGLFuncs->glBlendFunc(GL_ONE, GL_ONE); //additive - too bright

    m_pVAO->bind();
    //m_pGLFuncs->glDrawElements(GL_LINES, m_IndexCount, GL_UNSIGNED_INT, 0); //debug
    m_pGLFuncs->glDrawElements(GL_TRIANGLES, m_IndexCount, GL_UNSIGNED_INT, 0);
    m_pVAO->release();

    m_pRaymarchProgram->release();

    m_pGLFuncs->glDisable(GL_BLEND);
    m_pGLFuncs->glDepthMask(GL_TRUE);
}
