#ifndef GLTFMODELRENDERER_H
#define GLTFMODELRENDERER_H

#include <stdint.h>
#include <string>
#include <QScopedPointer>
#include <QSharedPointer>

class QOpenGLFunctions_4_5_Core;
class QOpenGLShaderProgram;
class QOpenGLVertexArrayObject;
class QOpenGLBuffer;
class Camera;
struct Config;

class GLTFModelRenderer
{
public:
    enum LoadingFlags
    {
        GE_LF_NONE = 0,
        GE_LF_TRANSFORM_POS = 1,
        GE_LF_COLORED = 2,
        GE_LF_TEXTURED = 4,
        GE_LF_LIT = 8,
        GE_LF_DEFAULT = GE_LF_NONE
        // Others
    };

    GLTFModelRenderer();
    virtual ~GLTFModelRenderer();

    void Initialize(QSharedPointer<Config> pConfig, QOpenGLFunctions_4_5_Core *pGLFuncs, const std::string& FilePath, uint32_t LoadingFlags = GLTFModelRenderer::LoadingFlags::GE_LF_DEFAULT);
    void Draw(const Camera& Camera);

    void SetDebugWireframeMode(bool Val);
    void ToggleBoatVisible(bool Val);

private:

    void InitShaders();
    void UploadModelToGPU();

    struct Impl; // hidden gltf loader impl
    Impl* m_pImpl = nullptr;

    QSharedPointer<Config> m_pConfig;
    QOpenGLFunctions_4_5_Core *m_pGLFuncs = nullptr;

    QScopedPointer<QOpenGLShaderProgram> m_pModelProgram;
    QScopedPointer<QOpenGLBuffer> m_pModelVertexBuffer, m_pModelIndexBuffer;
    QScopedPointer<QOpenGLVertexArrayObject> m_pModelVAO;

    bool m_IsDebugWireframeMode = false;
    bool m_IsBoatVisible = true;
};

#endif // GLTFMODELRENDERER_H
