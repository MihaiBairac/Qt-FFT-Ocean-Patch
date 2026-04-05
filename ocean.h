/* Author: BAIRAC MIHAI */

#ifndef OCEAN_H
#define OCEAN_H

#include <QSharedPointer>
#include <QScopedPointer>
#include <QVector2D>
#include <QVector3D>


class QOpenGLFunctions_4_5_Core;
class QWindow;

class Camera;
class QVector3D;
class QOpenGLBuffer;
class QOpenGLVertexArrayObject;
class QOpenGLShaderProgram;
class OceanTile2DIFFT;
struct Config;

class Ocean
{
public:
    Ocean(QSharedPointer<Config> pConfig);
    ~Ocean();

    void Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs);
    void Destroy();

    void Update(float DeltaTime);
    void Render(const Camera& Camera);

    void SetDebugWireframeMode(bool Val);

private:
    enum class ACCESS_TYPE
    {
        AT_STATIC = 0,
        AT_DYNAMIC,
        AT_COUNT
    };

    struct VertexData
    {
        QVector3D position; //0 * 4 = 0
    //    QVector3D normal; //3 * 4 = 12
        QVector2D uv; //6 * 4 = 24
    };

    enum class VERTEX_ATTRIBUTE_TYPE
    {
        VAT_POSITION = 0,
        // VAT_NORMAL,
        // VAT_TANGENT,
        // VAT_BITANGENT,
        VAT_UV,
        // VAT_COLOR,
        VAT_COUNT
    };

    enum ELEMENT_TYPE
    {
        ET_BI = 2,
        ET_TRI = 3,
        ET_QUADRO = 4,
        ET_COUNT
    };

    void SetupGrid();
    void SetupOceanSurface();

    //////
    QSharedPointer<Config> m_pConfig;
    QOpenGLFunctions_4_5_Core *m_pGLFuncs = nullptr;

    QScopedPointer<OceanTile2DIFFT> m_pOceanTile;

    /////
    QScopedPointer<QOpenGLBuffer> m_pGridVertexBuffer, m_pGridIndexBuffer;
    int m_GridIndexCount = 0;
    QScopedPointer<QOpenGLVertexArrayObject> m_pGridVAO;

    //

    QScopedPointer<QOpenGLShaderProgram> m_pOceanSurfaceProgram;

    int m_CrrTimeUniformLoc = -1;
    int m_WorldToClipMatrixUniformLoc = -1;
    int m_CameraPosUniformLoc = -1;

    unsigned int m_WaveFoamTexId = 0;

    bool m_IsDebugWireframeMode = false;
};

#endif // OCEAN_H
