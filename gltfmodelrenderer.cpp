#include "gltfmodelrenderer.h"
#include "camera.h"
#include "config.h"
#include <QVector3D>
#include <QVector4D>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QOpenGLFunctions_4_5_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLBuffer>

#include <vector>
#include <functional>

///// tinygltf setup ////////
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
//#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "tinygltf/tiny_gltf.h"
//

//TODO
#define GE_ALLOC(T) ::new (T)
#define GE_ALLOC_ARRAY(T, size) ::new T[size]
#define GE_FREE(T) if (T) { ::delete (T); T = nullptr; }
#define GE_FREE_ARRAY(T) if (T) { ::delete[] (T); T = nullptr; }

#define BUFFER_OFFSET(i) ((char *)NULL + (i))
#define offset_of(s,m) ((size_t)&reinterpret_cast<char const volatile&>((((s*)0)->m)))


struct GLTFModelRenderer::Impl
{
    struct Node;

    /*
        wrapper for glTF texture
    */
    struct Texture
    {
        uint32_t width, height;
        uint32_t mipLevels;
        uint32_t layerCount;

        Texture()
            : width(0), height(0), mipLevels(0), layerCount(0)
        {}
    };

    /*
         wrapper for glTF material class
    */
    struct Material
    {
        enum AlphaMode { ALPHAMODE_OPAQUE = 0, ALPHAMODE_MASK, ALPHAMODE_BLEND };
        AlphaMode alphaMode;
        float alphaCutoff;
        float metallicFactor;
        float roughnessFactor;
        QVector4D baseColorFactor;

        GLTFModelRenderer::Impl::Texture* pBaseColorTexture;
        GLTFModelRenderer::Impl::Texture* pMetallicRoughnessTexture;
        GLTFModelRenderer::Impl::Texture* pNormalTexture;
        GLTFModelRenderer::Impl::Texture* pOcclusionTexture;
        GLTFModelRenderer::Impl::Texture* pEmissiveTexture;

        GLTFModelRenderer::Impl::Texture* pSpecularGlossinessTexture;
        GLTFModelRenderer::Impl::Texture* pDiffuseTexture;

        Material()
            : alphaMode(AlphaMode::ALPHAMODE_OPAQUE), alphaCutoff(1.0f), metallicFactor(1.0f), roughnessFactor(1.0f), baseColorFactor(1.0f, 1.0f, 1.0f, 1.0f)
            , pBaseColorTexture(nullptr), pMetallicRoughnessTexture(nullptr), pNormalTexture(nullptr), pOcclusionTexture(nullptr), pEmissiveTexture(nullptr)
            , pSpecularGlossinessTexture(nullptr), pDiffuseTexture(nullptr)
        {}
    };

    struct Dimensions
    {
        QVector3D min = QVector3D(FLT_MAX, FLT_MAX, FLT_MAX);
        QVector3D max = QVector3D(-FLT_MAX, -FLT_MAX, -FLT_MAX);
        QVector3D size;
        QVector3D center;
        float radius;

        Dimensions()
            : min(+FLT_MAX, +FLT_MAX, +FLT_MAX), max(-FLT_MAX, -FLT_MAX, -FLT_MAX), size(0, 0, 0), center(0, 0, 0), radius(0.0f)
        {}

    } dimensions;

    /*
        wrapper for glTF primitive
    */
    struct Primitive
    {
        uint32_t firstIndex;
        uint32_t indexCount;
        uint32_t firstVertex;
        uint32_t vertexCount;
        GLTFModelRenderer::Impl::Material& material;

        Dimensions dimensions;

        Primitive(uint32_t firstIndex, uint32_t indexCount, GLTFModelRenderer::Impl::Material& material)
            : firstIndex(firstIndex), indexCount(indexCount)
            , firstVertex(0), vertexCount(0)
            , material(material)
        {};

        void setDimensions(QVector3D min, QVector3D max);
    };

    /*
        wrapper for glTF mesh
    */
    struct Mesh
    {
        std::vector<GLTFModelRenderer::Impl::Primitive*> primitives;
        std::string name;

        Mesh()
            : name()
        {}

        ~Mesh();
    };

    /*
        wrapper for glTF node
    */
    struct Node
    {
        GLTFModelRenderer::Impl::Node* pParent;
        uint32_t index;
        std::vector<GLTFModelRenderer::Impl::Node*> children;
        std::string name;
        GLTFModelRenderer::Impl::Mesh* pMesh;

        QMatrix4x4 matrix;
        QVector3D translation;
        QVector3D scale;
        QQuaternion rotation; // w,x,y,z

        Node()
            : pParent(nullptr), index(0), pMesh(nullptr),
            matrix(), translation(0.0f, 0.0f, 0.0f), scale(1.0f, 1.0f, 1.0f), rotation()
        {}

        ~Node();

        QMatrix4x4 LocalMatrix();
        QMatrix4x4 GetMatrix();
    };

    Impl();
    virtual ~Impl();

    bool LoadFromFile(const std::string& FilePath, uint32_t LoadingFlags);

    bool LoadImages(tinygltf::Model& GltfModel);
    bool LoadMaterials(tinygltf::Model& GltfModel);
    bool LoadNode(GLTFModelRenderer::Impl::Node* pParent, const tinygltf::Node& Node, uint32_t NodeIndex, const tinygltf::Model& Model, uint32_t LoadingFlags);

    void ApplyFlagsOnNode(GLTFModelRenderer::Impl::Node* pNode, uint32_t LoadingFlags);

    GLTFModelRenderer::Impl::Texture* GetTexture(uint32_t Index);

    void Draw(std::function<void(uint32_t IndexCount, uint32_t FirstVertex)> OnDrawCB);
    void DrawNode(GLTFModelRenderer::Impl::Node* pNode, std::function<void(uint32_t IndexCount, uint32_t FirstVertex)> OnDrawCB);

    std::vector<GLTFModelRenderer::Impl::Node*> m_Nodes;

    std::vector<GLTFModelRenderer::Impl::Texture> m_Textures;
    std::vector<GLTFModelRenderer::Impl::Material> m_Materials;

    std::vector<float> m_VertexBuffer;
    std::vector<uint32_t> m_IndexBuffer;



    /*
    Attribute order convention:
    POSITION
    NORMAL
    TANGENT
    COLOR
    UV
    ...
    */

    struct VertexAttributes
    {
        VertexAttributes()
           : pos(0), normal(0), tangent(0), color(0), uv(0)
        {}

        uint32_t size()
        {
            return (pos + normal + tangent + color + uv);
        }

        uint32_t posOffset()
        {
            return 0;
        }

        uint32_t normalOffset()
        {
            return pos;
        }

        uint32_t tangentOffset()
        {
            return pos + normal;
        }

        uint32_t colorOffset()
        {
            return pos + normal + tangent;
        }


        uint32_t uvOffset()
        {
            return pos + normal + tangent + color;
        }

        uint32_t pos;
        uint32_t normal;
        uint32_t tangent;
        uint32_t color;
        uint32_t uv;
    };
    GLTFModelRenderer::Impl::VertexAttributes m_VertexAttributes;
};

GLTFModelRenderer::Impl::Impl()
{}

GLTFModelRenderer::Impl::~Impl()
{}


static bool LoadImageDataFunc(tinygltf::Image* pImage, const int32_t ImageIndex, std::string* pError, std::string* pWarning, int32_t Req_width, int32_t Req_height, const unsigned char* pBytes, int32_t Size, void* pUserData)
{
    //TODO
    // KTX files will be handled by our own code
    // if (pImage && (pImage->uri.find_last_of(".") != std::string::npos))
    // {
    //     if (pImage->uri.substr(pImage->uri.find_last_of(".") + 1) == "ktx2")
    //     {
    //         return true;
    //     }
    // }

    return true;
}

bool GLTFModelRenderer::Impl::LoadFromFile(const std::string& FilePath, uint32_t LoadingFlags)
{
    if (FilePath.empty())
    {
        //LOG_ERROR("Empty file path!");
        return false;
    }

    tinygltf::TinyGLTF GltfContext;
    tinygltf::Model GltfModel;
    std::string Error, Warning;

    GltfContext.SetImageLoader(::LoadImageDataFunc, nullptr);

    bool Result = GltfContext.LoadBinaryFromFile(&GltfModel, &Error, &Warning, FilePath);
    if (Result == false)
    {
        qDebug() << "Failed to load file!";
        return false;
    }

    Result = LoadImages(GltfModel);
    if (Result == false)
    {
        qDebug() << "Failed to load images!";
        return false;
    }

    Result = LoadMaterials(GltfModel);
    if (Result == false)
    {
        qDebug() << "Failed to load materials!";
        return false;
    }

    const tinygltf::Scene& Scene = GltfModel.scenes[GltfModel.defaultScene > -1 ? GltfModel.defaultScene : 0];
    for (size_t I = 0; I < Scene.nodes.size(); I++)
    {
        const tinygltf::Node& Node = GltfModel.nodes[Scene.nodes[I]];

        //TODO for now we skip Light and Camera nodes
        if ((Node.name == "Camera") || ((Node.name == "Light")))
            continue;

        Result = LoadNode(nullptr, Node, Scene.nodes[I], GltfModel, LoadingFlags);
        if (Result == false)
        {
            qDebug() << "Failed to load node!";
            return false;
        }
    }

    // Pre-Calculations for requested features
    if ((LoadingFlags & LoadingFlags::GE_LF_TRANSFORM_POS) ||
        (LoadingFlags & LoadingFlags::GE_LF_COLORED) ||
        (LoadingFlags & LoadingFlags::GE_LF_TEXTURED) ||
        (LoadingFlags & LoadingFlags::GE_LF_LIT))
    {
        for (auto* pNode : m_Nodes)
        {
            ApplyFlagsOnNode(pNode, LoadingFlags);
        }
    }

    return true;
}

bool GLTFModelRenderer::Impl::LoadImages(tinygltf::Model& GltfModel)
{
    //TODO

    return true;
}

bool GLTFModelRenderer::Impl::LoadMaterials(tinygltf::Model& GltfModel)
{
    for (tinygltf::Material& Mat : GltfModel.materials)
    {
        GLTFModelRenderer::Impl::Material Material;
        if (Mat.values.find("baseColorTexture") != Mat.values.end())
        {
            Material.pBaseColorTexture = GetTexture(GltfModel.textures[Mat.values["baseColorTexture"].TextureIndex()].source);
        }
        // Metallic roughness workflow
        if (Mat.values.find("metallicRoughnessTexture") != Mat.values.end())
        {
            Material.pMetallicRoughnessTexture = GetTexture(GltfModel.textures[Mat.values["metallicRoughnessTexture"].TextureIndex()].source);
        }
        if (Mat.values.find("roughnessFactor") != Mat.values.end())
        {
            Material.roughnessFactor = static_cast<float>(Mat.values["roughnessFactor"].Factor());
        }
        if (Mat.values.find("metallicFactor") != Mat.values.end())
        {
            Material.metallicFactor = static_cast<float>(Mat.values["metallicFactor"].Factor());
        }
        if (Mat.values.find("baseColorFactor") != Mat.values.end())
        {
            auto Colour = Mat.values["baseColorFactor"].ColorFactor().data();
            Material.baseColorFactor = QVector4D(Colour[0], Colour[1], Colour[2], Colour[3]);
        }
        if (Mat.additionalValues.find("normalTexture") != Mat.additionalValues.end())
        {
            Material.pNormalTexture = GetTexture(GltfModel.textures[Mat.additionalValues["normalTexture"].TextureIndex()].source);
        }
        else
        {
            //	material.normalTexture = &emptyTexture; //TODO
        }
        if (Mat.additionalValues.find("emissiveTexture") != Mat.additionalValues.end())
        {
            Material.pEmissiveTexture = GetTexture(GltfModel.textures[Mat.additionalValues["emissiveTexture"].TextureIndex()].source);
        }
        if (Mat.additionalValues.find("occlusionTexture") != Mat.additionalValues.end())
        {
            Material.pOcclusionTexture = GetTexture(GltfModel.textures[Mat.additionalValues["occlusionTexture"].TextureIndex()].source);
        }
        if (Mat.additionalValues.find("alphaMode") != Mat.additionalValues.end())
        {
            tinygltf::Parameter Param = Mat.additionalValues["alphaMode"];
            if (Param.string_value == "BLEND")
            {
                Material.alphaMode = Material::ALPHAMODE_BLEND;
            }
            if (Param.string_value == "MASK")
            {
                Material.alphaMode = Material::ALPHAMODE_MASK;
            }
        }
        if (Mat.additionalValues.find("alphaCutoff") != Mat.additionalValues.end())
        {
            Material.alphaCutoff = static_cast<float>(Mat.additionalValues["alphaCutoff"].Factor());
        }

        m_Materials.push_back(Material);
    }
    // Push a default material at the end of the list for meshes with no material assigned
    m_Materials.push_back(Material());

    return true;
}

bool GLTFModelRenderer::Impl::LoadNode(GLTFModelRenderer::Impl::Node* pParent, const tinygltf::Node& Node, uint32_t NodeIndex, const tinygltf::Model& Model, uint32_t LoadingFlags)
{
    GLTFModelRenderer::Impl::Node* pNewNode = GE_ALLOC(GLTFModelRenderer::Impl::Node);
    pNewNode->index = NodeIndex;
    pNewNode->pParent = pParent;
    pNewNode->name = Node.name;

    // Generate local node matrix
    if (Node.translation.size() == 3)
    {
        auto Trans = Node.translation.data();
        pNewNode->translation = QVector3D(Trans[0], Trans[1], Trans[2]);
    }
    if (Node.rotation.size() == 4)
    {
        auto Quat = Node.rotation;
        // tiny gltf quternion is defined: x,y,z,w, but QQuaternion is defined: w,x,y,z
        pNewNode->rotation = QQuaternion(Quat[3], Quat[0], Quat[1], Quat[2]);
    }
    if (Node.scale.size() == 3)
    {
        auto Scale = Node.scale;
        pNewNode->scale = QVector3D(Scale[0], Scale[1], Scale[2]);
    }
    if (Node.matrix.size() == 16)
    {
        auto Matrix = Node.matrix;
        // tiny gltf uses a column-major layout, but QMatrix4x4 uses a row-major layout
        pNewNode->matrix = QMatrix4x4(Matrix[0], Matrix[4], Matrix[8], Matrix[12],
                                      Matrix[1], Matrix[5], Matrix[9], Matrix[13],
                                      Matrix[2], Matrix[6], Matrix[10], Matrix[14],
                                      Matrix[3], Matrix[7], Matrix[11], Matrix[15]);
    }
    else
    {
        pNewNode->matrix.setToIdentity();
    }

    // Node with children
    if (Node.children.size() > 0)
    {
        for (auto I = 0; I < Node.children.size(); I++)
        {
            LoadNode(pNewNode, Model.nodes[Node.children[I]], Node.children[I], Model, LoadingFlags);
        }
    }

    // Node contains mesh data
    if (Node.mesh > -1)
    {
        const tinygltf::Mesh& Mesh = Model.meshes[Node.mesh];
        GLTFModelRenderer::Impl::Mesh* pNewMesh = GE_ALLOC(GLTFModelRenderer::Impl::Mesh);
        pNewMesh->name = Mesh.name;
        for (size_t J = 0; J < Mesh.primitives.size(); J++)
        {
            const tinygltf::Primitive& Primitive = Mesh.primitives[J];
            if (Primitive.indices < 0)
            {
                continue;
            }
            uint32_t VertexStart = 0;
            uint32_t IndexStart = 0;
            uint32_t VertexCount = 0;
            uint32_t IndexCount = 0;
            QVector3D PosMin{};
            QVector3D PosMax{};


            // Vertices
            {
                const float* pBufferPos = nullptr;
                const float* pBufferNormals = nullptr;
                const float* pBufferTexCoords = nullptr;
                const float* pBufferColors = nullptr;
                const float* pBufferTangents = nullptr;
                uint32_t NumColorComponents;

                const float DefaultColor[3] = { 1.0f, 1.0f, 1.0f }; // white

                // Position attribute is required
                Q_ASSERT(Primitive.attributes.find("POSITION") != Primitive.attributes.end());

                const tinygltf::Accessor& PosAccessor = Model.accessors[Primitive.attributes.find("POSITION")->second];
                const tinygltf::BufferView& PosView = Model.bufferViews[PosAccessor.bufferView];
                pBufferPos = reinterpret_cast<const float*>(&(Model.buffers[PosView.buffer].data[PosAccessor.byteOffset + PosView.byteOffset])); // no copy, just reference to
                PosMin = QVector3D(PosAccessor.minValues[0], PosAccessor.minValues[1], PosAccessor.minValues[2]);
                PosMax = QVector3D(PosAccessor.maxValues[0], PosAccessor.maxValues[1], PosAccessor.maxValues[2]);
                m_VertexAttributes.pos = 3;

                if (LoadingFlags & LoadingFlags::GE_LF_LIT
                    && Primitive.attributes.find("NORMAL") != Primitive.attributes.end())
                {
                    const tinygltf::Accessor& NormAccessor = Model.accessors[Primitive.attributes.find("NORMAL")->second];
                    const tinygltf::BufferView& NormView = Model.bufferViews[NormAccessor.bufferView];
                    pBufferNormals = reinterpret_cast<const float*>(&(Model.buffers[NormView.buffer].data[NormAccessor.byteOffset + NormView.byteOffset])); // no copy, just reference to
                    m_VertexAttributes.normal = 3;
                }

                if (LoadingFlags & LoadingFlags::GE_LF_TEXTURED
                    && Primitive.attributes.find("TEXCOORD_0") != Primitive.attributes.end())
                {
                    const tinygltf::Accessor& UVAccessor = Model.accessors[Primitive.attributes.find("TEXCOORD_0")->second];
                    const tinygltf::BufferView& UVView = Model.bufferViews[UVAccessor.bufferView];
                    pBufferTexCoords = reinterpret_cast<const float*>(&(Model.buffers[UVView.buffer].data[UVAccessor.byteOffset + UVView.byteOffset])); // no copy, just reference to
                    m_VertexAttributes.uv = 2;
                }

                if (LoadingFlags & LoadingFlags::GE_LF_COLORED)
                {
                    if (Primitive.attributes.find("COLOR_0") != Primitive.attributes.end())
                    {
                        const tinygltf::Accessor& ColorAccessor = Model.accessors[Primitive.attributes.find("COLOR_0")->second];
                        const tinygltf::BufferView& ColorView = Model.bufferViews[ColorAccessor.bufferView];
                        // Color buffer is either of type vec3 or vec4
                        NumColorComponents = ColorAccessor.type == TINYGLTF_PARAMETER_TYPE_FLOAT_VEC3 ? 3 : 4;
                        pBufferColors = reinterpret_cast<const float*>(&(Model.buffers[ColorView.buffer].data[ColorAccessor.byteOffset + ColorView.byteOffset])); // no copy, just reference to
                        m_VertexAttributes.color = NumColorComponents;
                    }
                    else // defaults to vec3 white color
                    {
                        m_VertexAttributes.color = sizeof(DefaultColor)/sizeof(float);
                        pBufferColors = DefaultColor;
                    }
                }

                if (false && //TODO - add tangent support
                    Primitive.attributes.find("TANGENT") != Primitive.attributes.end())
                {
                    const tinygltf::Accessor& TangentAccessor = Model.accessors[Primitive.attributes.find("TANGENT")->second];
                    const tinygltf::BufferView& TangentView = Model.bufferViews[TangentAccessor.bufferView];
                    pBufferTangents = reinterpret_cast<const float*>(&(Model.buffers[TangentView.buffer].data[TangentAccessor.byteOffset + TangentView.byteOffset])); // no copy, just reference to
                    m_VertexAttributes.tangent = 4;
                }

                VertexStart = static_cast<uint32_t>(m_VertexBuffer.size() / m_VertexAttributes.size());
                VertexCount = static_cast<uint32_t>(PosAccessor.count);

                uint32_t Offset = m_VertexBuffer.size();
                size_t NewVBSize = VertexCount * m_VertexAttributes.size() + Offset;
                m_VertexBuffer.resize(NewVBSize);

                /*
                Attribute order convention:
                POSITION
                NORMAL
                TANGENT
                COLOR
                UV
                ...
                */

                for (uint32_t V = 0; V < VertexCount; V++)
                {
                    uint32_t Index = 0;
                    if (pBufferPos)
                    {
                        Index = Offset + m_VertexAttributes.posOffset();
                        ::memcpy(&m_VertexBuffer[Index], &pBufferPos[V * m_VertexAttributes.pos], sizeof(float) * m_VertexAttributes.pos);
                    }

                    if (pBufferNormals)
                    {
                        Index = Offset + m_VertexAttributes.normalOffset();
                        ::memcpy(&m_VertexBuffer[Index], &pBufferNormals[V * m_VertexAttributes.normal], sizeof(float) * m_VertexAttributes.normal);
                    }

                    if (pBufferTangents)
                    {
                        Index = Offset + m_VertexAttributes.tangentOffset();
                        ::memcpy(&m_VertexBuffer[Index], &pBufferTangents[V * m_VertexAttributes.tangent], sizeof(float) * m_VertexAttributes.tangent);
                    }

                    if (pBufferColors)
                    {
                        Index = Offset + m_VertexAttributes.colorOffset();
                        ::memcpy(&m_VertexBuffer[Index], &pBufferColors[V * m_VertexAttributes.color], sizeof(float) * m_VertexAttributes.color);
                    }
                    // else if (m_VertexAttributes.color > 0) // defaults to vec3 white color
                    // {
                    //     Index = Offset + m_VertexAttributes.colorOffset();
                    //     ::memcpy(&m_VertexBuffer[Index], defaultColor, sizeof(float) * m_VertexAttributes.color);
                    // }

                    if (pBufferTexCoords)
                    {
                        Index = Offset + m_VertexAttributes.uvOffset();
                        ::memcpy(&m_VertexBuffer[Index], &pBufferTexCoords[V * m_VertexAttributes.uv], sizeof(float) * m_VertexAttributes.uv);
                    }

                    Offset += m_VertexAttributes.size();
                }
            }

            // Indices
            {
                const tinygltf::Accessor& Accessor = Model.accessors[Primitive.indices];
                const tinygltf::BufferView& BufferView = Model.bufferViews[Accessor.bufferView];
                const tinygltf::Buffer& Buffer = Model.buffers[BufferView.buffer];

                IndexStart = static_cast<uint32_t>(m_IndexBuffer.size());
                IndexCount = static_cast<uint32_t>(Accessor.count);

                uint32_t Offset = m_IndexBuffer.size();
                m_IndexBuffer.resize(Offset + IndexCount);

                switch (Accessor.componentType) {
                case TINYGLTF_PARAMETER_TYPE_UNSIGNED_INT:
                {
                    uint32_t* pBuf = GE_ALLOC_ARRAY(uint32_t, Accessor.count);
                    ::memcpy(pBuf, &Buffer.data[Accessor.byteOffset + BufferView.byteOffset], Accessor.count * sizeof(uint32_t));

                    for (size_t Index = 0; Index < Accessor.count; Index++)
                    {
                        m_IndexBuffer[Offset + Index] = (pBuf[Index] + VertexStart);
                    }
                    GE_FREE_ARRAY(pBuf);
                    break;
                }
                case TINYGLTF_PARAMETER_TYPE_UNSIGNED_SHORT:
                {
                    uint16_t* pBuf = GE_ALLOC_ARRAY(uint16_t, Accessor.count);
                    ::memcpy(pBuf, &Buffer.data[Accessor.byteOffset + BufferView.byteOffset], Accessor.count * sizeof(uint16_t));

                    for (size_t Index = 0; Index < Accessor.count; Index++)
                    {
                        m_IndexBuffer[Offset + Index] = (pBuf[Index] + VertexStart);
                    }
                    GE_FREE_ARRAY(pBuf);
                    break;
                }
                case TINYGLTF_PARAMETER_TYPE_UNSIGNED_BYTE:
                {
                    uint8_t* pBuf = GE_ALLOC_ARRAY(uint8_t, Accessor.count);
                    ::memcpy(pBuf, &Buffer.data[Accessor.byteOffset + BufferView.byteOffset], Accessor.count * sizeof(uint8_t));

                    for (size_t Index = 0; Index < Accessor.count; Index++)
                    {
                        m_IndexBuffer[Offset + Index] = (pBuf[Index] + VertexStart);
                    }
                    GE_FREE_ARRAY(pBuf);
                    break;
                }
                default:
                    qDebug() << "Index component type" << Accessor.componentType << "not supported!";
                    return false;
                }
            }
            GLTFModelRenderer::Impl::Primitive* pNewPrimitive = GE_ALLOC(GLTFModelRenderer::Impl::Primitive)(IndexStart, IndexCount, Primitive.material > -1 ? m_Materials[Primitive.material] : m_Materials.back());
            pNewPrimitive->firstVertex = VertexStart;
            pNewPrimitive->vertexCount = VertexCount;
            pNewPrimitive->setDimensions(PosMin, PosMax);
            pNewMesh->primitives.push_back(pNewPrimitive);
        }
        pNewNode->pMesh = pNewMesh;
    }

    if (pParent)
    {
        pParent->children.push_back(pNewNode);
    }
    else
    {
        m_Nodes.push_back(pNewNode);
    }

    return true;
}

void GLTFModelRenderer::Impl::ApplyFlagsOnNode(GLTFModelRenderer::Impl::Node* pNode, uint32_t LoadingFlags)
{
    if (pNode && (pNode->pMesh || pNode->children.size() > 0))
    {
        const bool PreTransform = LoadingFlags & LoadingFlags::GE_LF_TRANSFORM_POS;
        const bool PreMultiplyColor = LoadingFlags & LoadingFlags::GE_LF_COLORED;

        if (pNode->pMesh)
        {
            const QMatrix4x4 LocalMatrix = pNode->GetMatrix();
            for (auto* pPrimitive : pNode->pMesh->primitives)
            {
                if (pPrimitive)
                {
                    Q_ASSERT(pPrimitive->vertexCount * m_VertexAttributes.size() <= m_VertexBuffer.size());

                    for (uint32_t I = 0; I < pPrimitive->vertexCount; I++)
                    {
                        uint32_t VertexIndex = (pPrimitive->firstVertex + I) * m_VertexAttributes.size();

                        //// Pre-transform vertex positions by node-hierarchy
                        if (PreTransform)
                        {
                            if (m_VertexAttributes.pos > 0)
                            {
                                uint32_t PosIndex = VertexIndex + m_VertexAttributes.posOffset();

                                QVector4D LocalPos(m_VertexBuffer[PosIndex], m_VertexBuffer[PosIndex + 1], m_VertexBuffer[PosIndex + 2], 1.0f);
                                QVector3D WorldPos3d = (LocalMatrix * LocalPos).toVector3D();
                                ::memcpy(&m_VertexBuffer[PosIndex], &WorldPos3d[0], sizeof(WorldPos3d));
                            }

                            if (m_VertexAttributes.normal > 0)
                            {

                                uint32_t NormIndex = VertexIndex + m_VertexAttributes.normalOffset();

                                QVector4D LocalNormal(m_VertexBuffer[NormIndex], m_VertexBuffer[NormIndex + 1], m_VertexBuffer[NormIndex + 2], 1.0f);
                                //get 4x4 normal matrix (usually it's 3x3, but QMatrix doesn't support that)
                                //QMatrix3x3 normalMatrix = LocalMatrix.normalMatrix();
                                QMatrix4x4 NormalMat = LocalMatrix.inverted().transposed();
                                QVector3D WorldNormal3d = (NormalMat * LocalNormal).normalized().toVector3D();
                                ::memcpy(&m_VertexBuffer[NormIndex], &WorldNormal3d[0], sizeof(WorldNormal3d));
                            }
                        }

                        //// Pre-multiply color with the material base color
                        if (PreMultiplyColor)
                        {
                            if (m_VertexAttributes.color > 0)
                            {
                                uint32_t ColorIndex = VertexIndex + m_VertexAttributes.colorOffset();
                                if (m_VertexAttributes.color == 3) //vec3
                                {
                                    // when caching a vec4 in a vec3, w is ditched away
                                    QVector4D Color(m_VertexBuffer[ColorIndex], m_VertexBuffer[ColorIndex + 1], m_VertexBuffer[ColorIndex + 2], 1.0f);
                                    Color *= pPrimitive->material.baseColorFactor;

                                    ::memcpy(&m_VertexBuffer[ColorIndex], &Color[0], sizeof(Color));
                                }
                                else // vec4 - default
                                {
                                    QVector4D Color(m_VertexBuffer[ColorIndex], m_VertexBuffer[ColorIndex + 1], m_VertexBuffer[ColorIndex + 2], 1.0f);
                                    Color *= pPrimitive->material.baseColorFactor;

                                    ::memcpy(&m_VertexBuffer[ColorIndex], &Color[0], sizeof(Color));
                                }
                            }
                        }
                    }
                }
            }
        }

        // Node with children
        for (auto* pChild : pNode->children)
        {
            ApplyFlagsOnNode(pChild, LoadingFlags);
        }
    }
}

void GLTFModelRenderer::Impl::Primitive::setDimensions(QVector3D Min, QVector3D Max)
{
    dimensions.min = Min;
    dimensions.max = Max;
    dimensions.size = Max - Min;
    dimensions.center = (Min + Max) / 2.0f;
    dimensions.radius = Min.distanceToPoint(Max) / 2.0f;
}

GLTFModelRenderer::Impl::Mesh::~Mesh()
{
    for (auto& Prim : primitives)
    {
        GE_FREE(Prim);
    }
}

QMatrix4x4 GLTFModelRenderer::Impl::Node::LocalMatrix()
{
    // T * R * S
    QMatrix4x4 ModelMatrix(matrix);
    ModelMatrix.translate(translation);
    ModelMatrix.rotate(rotation);
    ModelMatrix.scale(scale);

    return ModelMatrix;
}

QMatrix4x4 GLTFModelRenderer::Impl::Node::GetMatrix()
{
    QMatrix4x4 Mat = LocalMatrix();
    while (pParent)
    {
        Mat = pParent->LocalMatrix() * Mat;
        pParent = pParent->pParent;
    }
    return Mat;
}

GLTFModelRenderer::Impl::Node::~Node()
{
    if (pMesh)
    {
        GE_FREE(pMesh);
    }

    for (auto& child : children)
    {
        GE_FREE(child);
    }
}

GLTFModelRenderer::Impl::Texture* GLTFModelRenderer::Impl::GetTexture(uint32_t Index)
{
    if (Index < m_Textures.size())
    {
        return &m_Textures[Index];
    }

    return nullptr;
}

void GLTFModelRenderer::Impl::Draw(std::function<void(uint32_t IndexCount, uint32_t FirstIndex)> OnDrawCB)
{
    for (auto& Node : m_Nodes)
    {
        DrawNode(Node, OnDrawCB);
    }
}

void GLTFModelRenderer::Impl::DrawNode(GLTFModelRenderer::Impl::Node* pNode, std::function<void(uint32_t IndexCount, uint32_t FirstIndex)> OnDrawCB)
{
    if (pNode && pNode->pMesh)
    {
        for (auto* pPrimitive : pNode->pMesh->primitives)
        {
            if (pPrimitive)
            {
                OnDrawCB(pPrimitive->indexCount, pPrimitive->firstIndex);
            }
        }

        for (auto* pChild : pNode->children)
        {
            DrawNode(pChild, OnDrawCB);
        }
    }
}


GLTFModelRenderer::GLTFModelRenderer()
    : m_pImpl(GE_ALLOC(Impl))
{}

GLTFModelRenderer::~GLTFModelRenderer()
{
    GE_FREE(m_pImpl);
}

void GLTFModelRenderer::Initialize(QSharedPointer<Config> pConfig, QOpenGLFunctions_4_5_Core *pGLFuncs, const std::string& FilePath, uint32_t LoadingFlags)
{
    m_pConfig = pConfig;
    Q_ASSERT(m_pConfig != nullptr);

    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    Q_ASSERT(m_pImpl != nullptr);
    m_pImpl->LoadFromFile(FilePath, LoadingFlags);

    InitShaders();
    UploadModelToGPU();
}

void GLTFModelRenderer::InitShaders()
{
    m_pModelProgram.reset(new QOpenGLShaderProgram());
    QOpenGLShader VertexShader(QOpenGLShader::Vertex);
    bool Success = VertexShader.compileSourceFile(":/resources/shaders/Model.vert.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile vertex shader!";
    }
    QOpenGLShader FragmentShader(QOpenGLShader::Fragment);
    Success = FragmentShader.compileSourceFile(":/resources/shaders/Model.frag.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile fragment shader!";
    }
    Success = m_pModelProgram->addShader(&VertexShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pModelProgram->addShader(&FragmentShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pModelProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to link!";
    }
}

void GLTFModelRenderer::UploadModelToGPU()
{
    // upload text to GPU

    // vertex buffer
    m_pModelVertexBuffer.reset(new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer));
    bool Success = m_pModelVertexBuffer->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pModelVertexBuffer->setUsagePattern(QOpenGLBuffer::StaticDraw);

    m_pModelVertexBuffer->bind();
    m_pModelVertexBuffer->allocate(m_pImpl->m_VertexBuffer.data(), m_pImpl->m_VertexBuffer.size() * sizeof(float));
    m_pModelVertexBuffer->release();

    // index buffer
    m_pModelIndexBuffer.reset(new QOpenGLBuffer(QOpenGLBuffer::IndexBuffer));
    Success = m_pModelIndexBuffer->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pModelIndexBuffer->setUsagePattern(QOpenGLBuffer::StaticDraw);

    m_pModelIndexBuffer->bind();
    m_pModelIndexBuffer->allocate(m_pImpl->m_IndexBuffer.data(), m_pImpl->m_IndexBuffer.size() * sizeof(unsigned int));
    m_pModelIndexBuffer->release();

    // VAO
    m_pModelVAO.reset(new QOpenGLVertexArrayObject());
    Success = m_pModelVAO->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create VAO!";
    }
    // setup VAO state
    m_pModelVAO->bind();

    m_pModelVertexBuffer->bind();

    // vertex attributes
    //TODO - for now we only support: pos, normal and uv attributes~
    int NormalOffset = m_pImpl->m_VertexAttributes.pos * sizeof(float);
    int UVOffset = NormalOffset + m_pImpl->m_VertexAttributes.normal * sizeof(float);
    int TotalStride = m_pImpl->m_VertexAttributes.pos * sizeof(float) + m_pImpl->m_VertexAttributes.normal * sizeof(float) + m_pImpl->m_VertexAttributes.uv * sizeof(float);

    int PosAttrLoc = m_pModelProgram->attributeLocation("a_position");
    // position (x,y,z) -> 3 floats
    m_pModelProgram->setAttributeArray(PosAttrLoc, GL_FLOAT, reinterpret_cast<void*>(0), m_pImpl->m_VertexAttributes.pos, TotalStride);
    m_pModelProgram->enableAttributeArray(PosAttrLoc);
    // normal (x,y,z) -> 3 floats
    int NormalAttrLoc = m_pModelProgram->attributeLocation("a_normal");
    m_pModelProgram->setAttributeArray(NormalAttrLoc, GL_FLOAT, reinterpret_cast<void*>(NormalOffset), m_pImpl->m_VertexAttributes.normal, TotalStride);
    m_pModelProgram->enableAttributeArray(NormalAttrLoc);
    // uv (x,y) -> 2 floats
    int UVAttrLoc = m_pModelProgram->attributeLocation("a_uv");
    m_pModelProgram->setAttributeArray(UVAttrLoc, GL_FLOAT, reinterpret_cast<void*>(UVOffset), m_pImpl->m_VertexAttributes.uv, TotalStride);
    m_pModelProgram->enableAttributeArray(UVAttrLoc);

    m_pModelIndexBuffer->bind();

    m_pModelVAO->release();
    m_pModelVertexBuffer->release();
    m_pModelIndexBuffer->release();
}

void GLTFModelRenderer::Draw(const Camera& Camera)
{
    if (! m_IsBoatVisible)
        return;

    Q_ASSERT(m_pImpl != nullptr);

    m_pModelProgram->bind();
    int MVPLoc = m_pModelProgram->uniformLocation("u_ModelToClipMatrix");

    // Model matrix
    QMatrix4x4 Model;
    Model.translate(QVector3D(250.0f, 0.0f, 250.0f));
    //Model.rotate(QQuaternion::fromAxisAndAngle(0.0f, 1.0f, 0.0f, -90.0f));
    Model.scale(QVector3D(10.0f, 10.0f, 10.0f));
    //

    m_pModelProgram->setUniformValue(MVPLoc, Camera.GetProjectionViewMatrix() * Model);

    int CameraPosLoc = m_pModelProgram->uniformLocation("u_CameraPos");
    m_pModelProgram->setUniformValue(CameraPosLoc, Camera.GetPosition());


    float Theta = m_pConfig->Scene.Sun.InitialTheta;
    float Phi = m_pConfig->Scene.Sun.InitialPhi;

    QVector3D SunDir;
    SunDir.setX(sin(Theta) * cos(Phi));
    SunDir.setY(sin(Theta) * sin(Phi));
    SunDir.setZ(cos(Theta));

    int LightDirLoc = m_pModelProgram->uniformLocation("u_lightDir");
    m_pModelProgram->setUniformValue(LightDirLoc, SunDir);

    m_pModelVAO->bind();

    m_pImpl->Draw([this](uint32_t IndexCount, uint32_t FirstIndex)
                {
                    m_pGLFuncs->glDrawElements(m_IsDebugWireframeMode ? GL_LINES : GL_TRIANGLES, IndexCount, GL_UNSIGNED_INT, (void*)(FirstIndex * sizeof(unsigned int)));
                });

    m_pModelVAO->release();
    m_pModelProgram->release();
}

void GLTFModelRenderer::SetDebugWireframeMode(bool Val)
{
    m_IsDebugWireframeMode = Val;
}

void GLTFModelRenderer::ToggleBoatVisible(bool Val)
{
    m_IsBoatVisible = Val;
}
