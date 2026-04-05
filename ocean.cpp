/* Author: BAIRAC MIHAI */

#include "ocean.h"
#include "oceantile2difft.h"
#include "camera.h"
#include "config.h"
#include <QWindow>
#include <QOpenGLFunctions_4_5_Core>
#include <QVector>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>
#include <math.h>

#define offset_of(s,m) ((size_t)&reinterpret_cast<char const volatile&>((((s*)0)->m)))

static const short kWaveFoamTexUnit = 6;
static const short kMipMapCount = 5;


Ocean::Ocean(QSharedPointer<Config> pConfig)
    : m_pConfig(pConfig)
    , m_pOceanTile(new OceanTile2DIFFT(pConfig))
{
    Q_ASSERT(m_pConfig != nullptr);
}

Ocean::~Ocean()
{
    Destroy();
}


void Ocean::Initialize(QOpenGLFunctions_4_5_Core *pGLFuncs)
{
    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    // init m_pOceanTile
    m_pOceanTile->Initialize(pGLFuncs);

    //
    SetupGrid();
    SetupOceanSurface();
}

void Ocean::Destroy()
{
    // QScopedPointer(s) are released automatically

    // release GL resources
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, 0);
    m_pGLFuncs->glDeleteTextures(1, &m_WaveFoamTexId);

    //
    m_pGLFuncs = nullptr;
}

void Ocean::SetupGrid()
{

    unsigned short GridWidth = m_pConfig->Scene.Ocean.Grid.Width;
    unsigned short GridHeight = m_pConfig->Scene.Ocean.Grid.Height;

    uint GridLength = m_pConfig->Scene.Ocean.Grid.Length;
    //float fftSize = m_pConfig->Scene.Ocean.FFTPatch.FFTSize;

    /// world space grid
    QVector<VertexData> GridVertexData;
    QVector<unsigned int> GridIndices;

    GridVertexData.resize(GridWidth * GridHeight);

    float Du = 1.0f / static_cast<float>(GridWidth - 1),
        Dv = 1.0f / static_cast<float>(GridHeight - 1),
        U = 0.0f, V = 0.0f;
    unsigned int Index = 0;
    for (unsigned short I = 0; I < GridHeight; ++I)
    {
        U = 0.0f;
        for (unsigned short J = 0; J < GridWidth; ++J)
        {
            Index = I * GridWidth + J;

            GridVertexData[Index].position.setX(U * GridLength);
            GridVertexData[Index].position.setZ(V * GridLength);
            //GridVertexData[Index].position.setX((J - fftSize / 2.0f) * GridWidth / fftSize);
            //GridVertexData[Index].position.setZ((I - fftSize / 2.0f) * GridHeight / fftSize);
            GridVertexData[Index].position.setY(0.0f);
            GridVertexData[Index].uv.setX(U);
            GridVertexData[Index].uv.setY(V);

            U += Du;
        }
        V += Dv;
    }

    /////////// Indices //////////////
    GridIndices.resize(2 * GridWidth * (GridHeight - 1));

    for (unsigned short I = 0; I < GridHeight - 1; ++I)
    {
        for (unsigned short J = 0; J < GridWidth; ++J)
        {
            Index = (J + I * GridWidth) * 2;

            // CCW winding
            if (I % 2 == 0)
            {
                GridIndices[Index] = J + I * GridWidth;
                GridIndices[Index + 1] = J + (I + 1) * GridWidth;
            }
            else
            {
                GridIndices[Index] = GridWidth - 1 - J + (I + 1) * GridWidth;
                GridIndices[Index + 1] = GridWidth - 1 - J + I * GridWidth;
            }

            // CW winding
            // if (i % 2 == 0)
            // {
            //     GridIndices[Index] = j + (i + 1) * GridWidth;
            //     GridIndices[Index + 1] = j + i * GridWidth;
            // }
            // else
            // {
            //     GridIndices[Index] = GridWidth - 1 - j + i * GridWidth;
            //     GridIndices[Index + 1] = GridWidth - 1 - j + (i + 1) * GridWidth;
            // }
        }
    }



    ///////////////////////////////////
    m_pGridVertexBuffer.reset(new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer));
    bool Success = m_pGridVertexBuffer->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pGridVertexBuffer->setUsagePattern(QOpenGLBuffer::StaticDraw);

    m_pGridVertexBuffer->bind();
    m_pGridVertexBuffer->allocate((const void*)&GridVertexData[0], GridVertexData.size() * sizeof(VertexData));
    m_pGridVertexBuffer->release();

    m_pGridIndexBuffer.reset(new QOpenGLBuffer(QOpenGLBuffer::IndexBuffer));
    Success = m_pGridIndexBuffer->create();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to create buffer!";
    }
    m_pGridIndexBuffer->setUsagePattern(QOpenGLBuffer::StaticDraw);

    m_pGridIndexBuffer->bind();
    m_pGridIndexBuffer->allocate((const void*)&GridIndices[0], GridIndices.size() * sizeof(unsigned int));
    m_pGridIndexBuffer->release();

    m_GridIndexCount = GridIndices.size();
}

void Ocean::SetupOceanSurface()
{
    m_pOceanSurfaceProgram.reset(new QOpenGLShaderProgram());
    QOpenGLShader vertexShader(QOpenGLShader::Vertex);
    bool Success = vertexShader.compileSourceFile(":/resources/shaders/OceanSurface.vert.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile vertex shader!";
    }
    QOpenGLShader fragmentShader(QOpenGLShader::Fragment);
    Success = fragmentShader.compileSourceFile(":/resources/shaders/OceanSurface.frag.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to compile fragment shader!";
    }
    Success = m_pOceanSurfaceProgram->addShader(&vertexShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pOceanSurfaceProgram->addShader(&fragmentShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to add shader!";
    }
    Success = m_pOceanSurfaceProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Failed to link!";
    }


    //
    std::map<VERTEX_ATTRIBUTE_TYPE, int> OceanSurfaceAttributes;
    OceanSurfaceAttributes[VERTEX_ATTRIBUTE_TYPE::VAT_POSITION] = m_pOceanSurfaceProgram->attributeLocation("a_position");
    OceanSurfaceAttributes[VERTEX_ATTRIBUTE_TYPE::VAT_UV] = m_pOceanSurfaceProgram->attributeLocation("a_uv");


    //////////////////////
    // setup grid vao context

    m_pGridVAO.reset(new QOpenGLVertexArrayObject());
    Success = m_pGridVAO->create();
    if (! Success)
    {
        qDebug() << "Failed to create VAO!";
    }

    m_pGridVAO->bind();

    m_pGridVertexBuffer->bind();

    // pos attr
    m_pOceanSurfaceProgram->setAttributeArray(OceanSurfaceAttributes[VERTEX_ATTRIBUTE_TYPE::VAT_POSITION], GL_FLOAT, reinterpret_cast<void*>(offset_of(VertexData, position)), ELEMENT_TYPE::ET_TRI, sizeof(VertexData));
    m_pOceanSurfaceProgram->enableAttributeArray(OceanSurfaceAttributes[VERTEX_ATTRIBUTE_TYPE::VAT_POSITION]);
    // uv attr
    m_pOceanSurfaceProgram->setAttributeArray(OceanSurfaceAttributes[VERTEX_ATTRIBUTE_TYPE::VAT_UV], GL_FLOAT, reinterpret_cast<void*>(offset_of(VertexData, uv)), ELEMENT_TYPE::ET_BI, sizeof(VertexData));
    m_pOceanSurfaceProgram->enableAttributeArray(OceanSurfaceAttributes[VERTEX_ATTRIBUTE_TYPE::VAT_UV]);

    m_pGridIndexBuffer->bind();

    m_pGridVAO->release();

    m_pGridVertexBuffer->release();
    m_pGridIndexBuffer->release();

    //
    m_pOceanSurfaceProgram->bind();

    int HdrExposureUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_HDRExposure");
    m_pOceanSurfaceProgram->setUniformValue(HdrExposureUniformLoc, m_pConfig->HDR.Exposure);

    m_CrrTimeUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_CrrTime");
    m_WorldToClipMatrixUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WorldToClipMatrix");
    m_CameraPosUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_CameraPosition");


    // FFT Ocean Patch data
    if (m_pOceanTile)
    {
        int FftWaveDataMapUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.FFTWaveDataMap");
        m_pOceanSurfaceProgram->setUniformValue(FftWaveDataMapUniformLoc, m_pOceanTile->GetFFTWaveDataTexUnitId());

        int NormalGradinetFoldingUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.NormalGradientFoldingMap");
        m_pOceanSurfaceProgram->setUniformValue(NormalGradinetFoldingUniformLoc, m_pOceanTile->GetNormalGradientFoldingTexUnitId());

        int PatchSizeUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.PatchSize");
        m_pOceanSurfaceProgram->setUniformValue(PatchSizeUniformLoc, m_pConfig->Scene.Ocean.FFTPatch.PatchSize);

        int WaveAmplitudeUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.WaveAmplitude");
        m_pOceanSurfaceProgram->setUniformValue(WaveAmplitudeUniformLoc, m_pConfig->Scene.Ocean.FFTPatch.Wave.Ampltitude);

        int WindSpeedUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.WindSpeed");
        m_pOceanSurfaceProgram->setUniformValue(WindSpeedUniformLoc, m_pConfig->Scene.Ocean.FFTPatch.Wave.Wind.Speed);

        int WindpspeedMaxLimitUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.WindSpeedMixLimit");
        m_pOceanSurfaceProgram->setUniformValue(WindpspeedMaxLimitUniformLoc, m_pConfig->Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit);

        int ChoppyScaleUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_FFTOceanPatchData.ChoppyScale");
        m_pOceanSurfaceProgram->setUniformValue(ChoppyScaleUniformLoc, m_pConfig->Scene.Ocean.FFTPatch.Wave.ChoppyScale);
    }


    int WaterColorUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WaterColor");
    m_pOceanSurfaceProgram->setUniformValue(WaterColorUniformLoc, m_pConfig->Scene.Ocean.Surface.WaterColour);

    int WaterRefrColorUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WaterRefrColor");
    m_pOceanSurfaceProgram->setUniformValue(WaterRefrColorUniformLoc, m_pConfig->Scene.Ocean.Surface.WaterRefrColour);

    int FoamMapUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesFoamData.Map");
    m_pOceanSurfaceProgram->setUniformValue(FoamMapUniformLoc, kWaveFoamTexUnit);

    int FoamScaleFactorUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesFoamData.ScaleFactor");
    m_pOceanSurfaceProgram->setUniformValue(FoamScaleFactorUniformLoc, m_pConfig->Scene.Ocean.FFTPatch.Foam.ScaleFactor);

    int SssColorUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesSSSData.Color");
    m_pOceanSurfaceProgram->setUniformValue(SssColorUniformLoc, m_pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Colour);

    int SssScaleUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesSSSData.Scale");
    m_pOceanSurfaceProgram->setUniformValue(SssScaleUniformLoc, m_pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Scale);

    int SssPowerUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesSSSData.Power");
    m_pOceanSurfaceProgram->setUniformValue(SssPowerUniformLoc, m_pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Power);

    int SssWaveHeightScaleUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesSSSData.WaveHeightScale");
    m_pOceanSurfaceProgram->setUniformValue(SssWaveHeightScaleUniformLoc, m_pConfig->Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale);

    int SssMaxAllowedValueUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_WavesSSSData.MaxAllowedValue");
    m_pOceanSurfaceProgram->setUniformValue(SssMaxAllowedValueUniformLoc, m_pConfig->Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedValue);

    // Sun data
    int SunShininessUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_SunData.Shininess");
    m_pOceanSurfaceProgram->setUniformValue(SunShininessUniformLoc, m_pConfig->Scene.Sun.Shininess);

    int SunStrengthUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_SunData.Strength");
    m_pOceanSurfaceProgram->setUniformValue(SunStrengthUniformLoc, m_pConfig->Scene.Sun.Strength);


    // initial sun direction
    // more info: http://mathworld.wolfram.com/SphericalCoordinates.html
    float Theta = m_pConfig->Scene.Sun.InitialTheta;
    float Phi = m_pConfig->Scene.Sun.InitialPhi;

    QVector3D SunDir;
    SunDir.setX(sin(Theta) * cos(Phi));
    SunDir.setY(sin(Theta) * sin(Phi));
    SunDir.setZ(cos(Theta));

    int SunDirUniformLoc = m_pOceanSurfaceProgram->uniformLocation("u_SunData.Direction");
    m_pOceanSurfaceProgram->setUniformValue(SunDirUniformLoc, SunDir);

    m_pOceanSurfaceProgram->release();


    ////////// waves foam texture
    QImage FoamImage;
    Success = FoamImage.load(":/resources/textures/foam_highres.bmp", "BMP"); //NOTE! We know this texture is in RGB format
    if (! Success)
    {
        qDebug() << "Failed to load foam image!";
    }

    m_pGLFuncs->glGenTextures(1, &m_WaveFoamTexId);

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kWaveFoamTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_WaveFoamTexId);
    // use GL_SRGB_ALPHA as internal format - for gamma correction
    m_pGLFuncs->glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB_ALPHA, FoamImage.width(), FoamImage.height(), 0, GL_BGRA, GL_UNSIGNED_BYTE, FoamImage.bits());
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    //glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, m_MaxAnisotropy);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, kMipMapCount - 1);
    m_pGLFuncs->glGenerateMipmap(GL_TEXTURE_2D);

    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, 0);
}

void Ocean::Update(float DeltaTime)
{
    m_pOceanTile->EvaluateWaves(DeltaTime);

    m_pOceanSurfaceProgram->bind();
    m_pOceanSurfaceProgram->setUniformValue(m_CrrTimeUniformLoc, DeltaTime);
    m_pOceanSurfaceProgram->release();
}


void Ocean::Render(const Camera& Camera)
{
    m_pOceanTile->BindFFTWaveDataTexture();
    m_pOceanTile->BindNormalFoldingTexture();

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kWaveFoamTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_WaveFoamTexId);

    m_pOceanSurfaceProgram->bind();

    m_pOceanSurfaceProgram->setUniformValue(m_WorldToClipMatrixUniformLoc, Camera.GetProjectionViewMatrix());
    m_pOceanSurfaceProgram->setUniformValue(m_CameraPosUniformLoc, Camera.GetPosition());

    m_pGridVAO->bind();

    m_pGLFuncs->glDrawElements(m_IsDebugWireframeMode ? GL_LINE_STRIP : GL_TRIANGLE_STRIP, m_GridIndexCount, GL_UNSIGNED_INT, nullptr); // grid defined as triangle strip

    m_pGridVAO->release();
    m_pOceanSurfaceProgram->release();
}

void Ocean::SetDebugWireframeMode(bool Val)
{
    m_IsDebugWireframeMode = Val;
}
