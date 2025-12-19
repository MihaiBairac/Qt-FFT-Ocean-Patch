/* Author: BAIRAC MIHAI */

#include "oceantile2difft.h"
#include "mathhelper.h"
#include "config.h"
#include <QWindow>
#include <QOpenGLFunctions_4_4_Core>
#include <QOpenGLShaderProgram>
#include <math.h>

static const short kFFTLayerCount = 3;
static const short kMipMapCount = 3;

static const short int kIndicesTexUnit = 10;
static const short int kWeightsTexUnit = 11;
static const short int kPingPongArrayTexUnit_0 = 12;
//static const short int kPingPongArrayTexUnit_1 = 13;
static const short int kNormalGradientFoldingTexUnit = 14;
static const short int kFFTInitDataTexUnit = 15;

OceanTile2DIFFT::OceanTile2DIFFT(QSharedPointer<Config> pConfig)
    : m_pConfig(pConfig)
    , m_NumButterflies()
    , m_FFTSize(0)
{
    Q_ASSERT(m_pConfig != nullptr);
}

OceanTile2DIFFT::~OceanTile2DIFFT()
{
    Destroy();
}

void OceanTile2DIFFT::Initialize(QOpenGLFunctions_4_4_Core *pGLFuncs)
{
    m_pGLFuncs = pGLFuncs;
    Q_ASSERT(m_pGLFuncs != nullptr);

    InitConfig();

    InitShaders();

    InitTextures();
}

void OceanTile2DIFFT::Destroy()
{
    // QScopedPointer(s) are released automatically

    // release GL resources
    m_pGLFuncs->glBindTexture(GL_TEXTURE_1D, 0);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, 0);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    m_pGLFuncs->glDeleteTextures(1, &m_IndicesTexId);
    m_pGLFuncs->glDeleteTextures(1, &m_WeightsTexId);
    m_pGLFuncs->glDeleteTextures(m_kPingPongLayerCount, m_PingPongTexIds);
    m_pGLFuncs->glDeleteTextures(1, &m_FFTInitDataTexId);
    m_pGLFuncs->glDeleteTextures(1, &m_NormalGradientFoldingTexId);

    //
    m_pGLFuncs = nullptr;
}


void OceanTile2DIFFT::InitConfig()
{
    m_FFTSize = m_pConfig->Scene.Ocean.FFTPatch.FFTSize;

    // the FFT algorithm need log(n) base 2 steps
    m_NumButterflies = static_cast<unsigned short>(log2(static_cast<float>(m_FFTSize)));

    switch(m_FFTSize)
    {
    case 1024:
        m_WaveAmplitudeScale = 1e-7f;
        break;
    case 512:
        m_WaveAmplitudeScale = 1e-6f;
        break;
    case 256:
        m_WaveAmplitudeScale = 1e-6f;
        break;
    case 128:
        m_WaveAmplitudeScale = 1e-5f;
        break;
    default:
        break;
    }
}

void OceanTile2DIFFT::InitShaders()
{
    QOpenGLShader ComputeShader(QOpenGLShader::Compute);

    // Ht fft
    bool Success = ComputeShader.compileSourceFile(":/resources/shaders/FFTHt.comp.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute Ht fft shader failed to compile!";
    }
    m_pFFTHtProgram.reset(new QOpenGLShaderProgram());
    Success = m_pFFTHtProgram->addShader(&ComputeShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute Ht fft program failed to add shader!";
    }
    Success = m_pFFTHtProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute Ht fft rogram failed to link!";
    }

    m_pFFTHtProgram->bind();

    int FftSizeUniformLoc = m_pFFTHtProgram->uniformLocation("u_FFTSize");
    m_pFFTHtProgram->setUniformValue(FftSizeUniformLoc, static_cast<float>(m_FFTSize));

    int PatchSizeUniformLoc = m_pFFTHtProgram->uniformLocation("u_PatchSize");
    m_pFFTHtProgram->setUniformValue(PatchSizeUniformLoc, static_cast<float>(m_pConfig->Scene.Ocean.FFTPatch.PatchSize));

    m_FFTHtTimeUniformLoc = m_pFFTHtProgram->uniformLocation("u_Time");

    m_pFFTHtProgram->release();


    //////////// IFFT 2D

    // Horizontal fft
    Success = ComputeShader.compileSourceFile(":/resources/shaders/FFTHorizontal.comp.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute horizontal fft shader failed to compile!";
    }
    m_pHorizontalProgram.reset(new QOpenGLShaderProgram());
    Success = m_pHorizontalProgram->addShader(&ComputeShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute horizontal fft program failed to add shader!";
    }
    Success = m_pHorizontalProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute horizontal fft program failed to link!";
    }

    m_pHorizontalProgram->bind();

    int StepsUniformLoc = m_pHorizontalProgram->uniformLocation("u_Steps");
    m_pHorizontalProgram->setUniformValue(StepsUniformLoc, m_NumButterflies);

    m_pHorizontalProgram->release();

    // Vertical fft
    Success = ComputeShader.compileSourceFile(":/resources/shaders/FFTVertical.comp.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute vertical fft shader failed to compile!";
    }
    m_pVerticalProgram.reset(new QOpenGLShaderProgram());
    Success = m_pVerticalProgram->addShader(&ComputeShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute vertical fft program failed to add shader!";
    }
    Success = m_pVerticalProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute vertical fft rogram failed to link!";
    }

    m_pVerticalProgram->bind();

    StepsUniformLoc = m_pVerticalProgram->uniformLocation("u_Steps");
    m_pVerticalProgram->setUniformValue(StepsUniformLoc, m_NumButterflies);

    m_pVerticalProgram->release();


    /////////////////
    // FFT Normal gradient folding
    Success = ComputeShader.compileSourceFile(":/resources/shaders/FFTNormalGradientFolding.comp.glsl");
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute Ht fft shader failed to compile!";
    }
    m_pFFTNormalGradientFoldingProgram.reset(new QOpenGLShaderProgram());
    Success = m_pFFTNormalGradientFoldingProgram->addShader(&ComputeShader);
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute Ht fft program failed to add shader!";
    }
    Success = m_pFFTNormalGradientFoldingProgram->link();
    if (! Success)
    {
        qDebug() << Q_FUNC_INFO << "Compute Ht fft rogram failed to link!";
    }

    m_pFFTNormalGradientFoldingProgram->bind();

    FftSizeUniformLoc = m_pFFTNormalGradientFoldingProgram->uniformLocation("u_FFTSize");
    m_pFFTNormalGradientFoldingProgram->setUniformValue(FftSizeUniformLoc, m_FFTSize); // int

    PatchSizeUniformLoc = m_pFFTNormalGradientFoldingProgram->uniformLocation("u_PatchSize");
    m_pFFTNormalGradientFoldingProgram->setUniformValue(PatchSizeUniformLoc, static_cast<float>(m_pConfig->Scene.Ocean.FFTPatch.PatchSize));

    int ChoppyScaleUniformLoc = m_pFFTNormalGradientFoldingProgram->uniformLocation("u_ChoppyScale");
    m_pFFTNormalGradientFoldingProgram->setUniformValue(ChoppyScaleUniformLoc, static_cast<float>(m_pConfig->Scene.Ocean.FFTPatch.Wave.ChoppyScale));

    int CoverageFactorUniformLoc = m_pFFTNormalGradientFoldingProgram->uniformLocation("u_CoverageFactor");
    m_pFFTNormalGradientFoldingProgram->setUniformValue(CoverageFactorUniformLoc, static_cast<float>(m_pConfig->Scene.Ocean.FFTPatch.Foam.CoverageFactor));

    m_pFFTNormalGradientFoldingProgram->release();
}

void OceanTile2DIFFT::InitTextures()
{
    /////////////// IFFT 2D

    // Create the pingpong textures first, so that they ids don't change in case we need to create other textures !!!
    for (unsigned short i = 0; i < m_kPingPongLayerCount; ++i)
    {
        m_pGLFuncs->glGenTextures(1, &m_PingPongTexIds[i]);

        m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kPingPongArrayTexUnit_0 + i);
        m_pGLFuncs->glBindTexture(GL_TEXTURE_2D_ARRAY, m_PingPongTexIds[i]);
        // allocate memory and load the texture data
        m_pGLFuncs->glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA16F, m_FFTSize, m_FFTSize, kFFTLayerCount, 0, GL_RGBA, GL_FLOAT, nullptr);
        m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT);
        m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
        m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        //glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, m_MaxAnisotropy);
        m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BASE_LEVEL, 0);
        m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, kMipMapCount - 1);
        m_pGLFuncs->glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    }

    // Indices
    QVector<float> Indices(m_FFTSize);
    ComputeIndicesLookupTexture(Indices);

    m_pGLFuncs->glGenTextures(1, &m_IndicesTexId);

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kIndicesTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_1D, m_IndicesTexId);
    // allocate memory and load the texture data
    m_pGLFuncs->glTexImage1D(GL_TEXTURE_1D, 0, GL_R16F, m_FFTSize, 0, GL_RED, GL_FLOAT, &Indices[0]);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    //glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, m_MaxAnisotropy);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_BASE_LEVEL, 0);
    Indices.clear();


    // Weights
    QVector<float> Weights(m_NumButterflies * m_FFTSize * 2);
    ComputeWeightsLookupTexture(Weights);

    m_pGLFuncs->glGenTextures(1, &m_WeightsTexId);

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kWeightsTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_WeightsTexId);
    // allocate memory and load the texture data
    m_pGLFuncs->glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, m_FFTSize, m_NumButterflies, 0, GL_RG, GL_FLOAT, &Weights[0]);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    //glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, m_MaxAnisotropy);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    Weights.clear();

    /////////////// FFT Init data aka H0 Omega

    /*
    Now, the init data for FFT is being created.
    Based on the Cooley–Tukey algorithm: https://en.wikipedia.org/wiki/Cooley%E2%80%93Tukey_FFT_algorithm
    We compute 2D IFFT - meaning an Inverse FFT on 2 dimensions: horizontally and vertically.
    This approach is the right one, because we have a grid of points that will later be displaced by the IFFT data
    To displace 2D geometry we need 2D FFT. FFT goes from time domain to frquency one, we need the other way around
    meaning Inverse FFT - from frquency domain to time. Time domain being the proper domain to make a simulation in real-time
    We work with complex numbers hence the 4d vectors: which hold 2 complex numbers: [r1, i1], [r2, i2]
    */

    m_FFTInitData.resize(m_FFTSize * m_FFTSize);
    InitFFTData();

    m_pGLFuncs->glGenTextures(1, &m_FFTInitDataTexId);

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kFFTInitDataTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_FFTInitDataTexId);
    // allocate memory and load the texture data
    m_pGLFuncs->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_FFTSize, m_FFTSize, 0, GL_RGBA, GL_FLOAT, &m_FFTInitData[0]);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    //glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, m_MaxAnisotropy);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);


    /////// Normal gradient folding

    //////////
    // the normal map also contains the folding factor, so for it to be spread also farther away from the camera position we need mipmaps!
    // 3 levels of mipmaps will suffice, because foam is needed more where fft waves are localized, and those are only near camera!

    m_pGLFuncs->glGenTextures(1, &m_NormalGradientFoldingTexId);

    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kNormalGradientFoldingTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_NormalGradientFoldingTexId);
    // allocate memory and load the texture data
    m_pGLFuncs->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, m_FFTSize, m_FFTSize, 0, GL_RGBA, GL_FLOAT, nullptr);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    //glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY, m_MaxAnisotropy);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
    m_pGLFuncs->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, kMipMapCount - 1);
    m_pGLFuncs->glGenerateMipmap(GL_TEXTURE_2D);

}

void OceanTile2DIFFT::InitFFTData()
{
    srand(0);

    QVector2D WaveVector(0.0f, 0.0f);
    float fPatchSize = static_cast<float>(m_pConfig->Scene.Ocean.FFTPatch.PatchSize);
    float Min = PI / fPatchSize;
    for (unsigned short I = 0; I < m_FFTSize; ++ I)
    {
        WaveVector.setY(PI * (2.0f * I - m_FFTSize) / fPatchSize);

        for (unsigned short J = 0; J < m_FFTSize; ++ J)
        {
            WaveVector.setX(PI * (2.0f * J - m_FFTSize) / fPatchSize);

            unsigned int Index = I * m_FFTSize + J;

            if (qAbs(WaveVector.x()) < Min && qAbs(WaveVector.y()) < Min)
            {
                m_FFTInitData[Index].setX(0.0f);
                m_FFTInitData[Index].setY(0.0f);
                m_FFTInitData[Index].setZ(0.0f);
            }
            else
            {
                float SpecFactor = sqrt(PhillipsSpectrum(WaveVector) / 2.0f);

                QVector2D HTilde0 = GaussianRandomVariable() * SpecFactor;
                m_FFTInitData[Index].setX(HTilde0.x());
                m_FFTInitData[Index].setY(HTilde0.y());
                m_FFTInitData[Index].setZ(DispersionFrequency(WaveVector));
            }
        }
    }
}

float OceanTile2DIFFT::PhillipsSpectrum (const QVector2D& WaveVector) const
{
    // Jerry Tessendorf - Simulating Ocean Water - 2001 paper
    // paper: https://people.cs.clemson.edu/~jtessen/papers_files/coursenotes2004.pdf

    // Phillips spectrum implementation accroding to Jerry Tesendorf paper (23)

    float WaveVectorSqr = WaveVector.x() * WaveVector.x() + WaveVector.y() * WaveVector.y();

    // NOTE!  WindDirection is already normalized
    float WaveDotWind = QVector2D::dotProduct(WaveVector.normalized(), m_pConfig->Scene.Ocean.FFTPatch.Wave.Wind.Direction);

    // L - largest possible waves arising, L = W^2 / g, W - wind velocity, g - gravitational constant, g = 9.81 m^2/s
    float WindSpeed = m_pConfig->Scene.Ocean.FFTPatch.Wave.Wind.Speed;
    float L = WindSpeed * WindSpeed / PhysicsConstants::kG;

    // Ec. (23)
    // A - amplitude, influences the wave height

    float Phillips = m_pConfig->Scene.Ocean.FFTPatch.Wave.Ampltitude * m_WaveAmplitudeScale * exp(-1.0f / (WaveVectorSqr * L * L)) * (WaveDotWind * WaveDotWind) / (WaveVectorSqr * WaveVectorSqr);

    //Avoid division by zero
    if (L == 0.0f || WaveVectorSqr == 0.0f)
    {
        return 0.0f;
    }

    // removing the waves that go against the wind
    // details can be found between Ec. (23) and (24)
    if (WaveDotWind < 0.0f)
    {
        Phillips *= m_pConfig->Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor;;
    }


    // eliminating the capillary waves
    float SmallL = L * m_pConfig->Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactor;;
    // Ec. (24)
    float Damp = exp(-WaveVectorSqr * SmallL * SmallL);

    return Phillips * Damp;
}

QVector2D OceanTile2DIFFT::GaussianRandomVariable() const
{
    // Gaussian random number generator with mean 0 and standard deviation 1

    /* Keith Lantz implementation
    check the source code:
    https://www.keithlantz.net/2011/11/ocean-simulation-part-two-using-the-fast-fourier-transform/
    */
    float X1 = 0.0f, X2 = 0.0f, W = 0.0f;
    do {
        X1 = 2.0f * UniformRandomVariable() - 1.0f;
        X2 = 2.0f * UniformRandomVariable() - 1.0f;
        W = X1 * X1 + X2 * X2;
    } while (W >= 1.0f);

    W = sqrt((-2.0f * log(W)) / W);

    return QVector2D(X1 * W, X2 * W);
}

float OceanTile2DIFFT::UniformRandomVariable () const
{
    // generates a random number between 0.0f and 1.0f
    return static_cast<float>(std::rand()) / RAND_MAX;
}

float OceanTile2DIFFT::DispersionFrequency(const QVector2D& WaveVector) const
{
    float W0 = 2 * PI / m_pConfig->Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod;

    return floor(sqrt(PhysicsConstants::kG * WaveVector.length()) / W0) * W0;
}

void OceanTile2DIFFT::ComputeIndicesLookupTexture(QVector<float>& IndicesOut)
{
    for (unsigned short I = 0; I < m_FFTSize; ++I)
    {
        IndicesOut[I] = I;
    }

    ShuffleIndices(m_FFTSize, 0, IndicesOut);
}

void OceanTile2DIFFT::ShuffleIndices(unsigned short N, unsigned short Offset, QVector<float>& IndicesOut)
{
    if (N > 1)
    {
        unsigned short I, K;
        unsigned short M = N / 2;

        float Temp;
        for (I = 1; I < M; ++I)
        {
            for (K = 0; K < M - I; K++)
            {
                Temp = IndicesOut[Offset + 2 * K + I];
                IndicesOut[Offset + 2 * K + I] = IndicesOut[Offset + 2 * K + 1 + I];
                IndicesOut[Offset + 2 * K + 1 + I] = Temp;
            }
        }

        ShuffleIndices(M, Offset, IndicesOut);
        ShuffleIndices(M, Offset + M, IndicesOut);
    }
    else
    {
        // c0 = v0, so do nothing.
    }
}

void OceanTile2DIFFT::ComputeWeightsLookupTexture(QVector<float>& WeightsOut)
{
    for (unsigned short I = 0; I < m_NumButterflies; ++I)
    {
        unsigned short nBlocks = static_cast<unsigned short>(pow(2.0f, static_cast<float>(m_NumButterflies - 1 - I)));
        unsigned short nHInputs = static_cast<unsigned short>(pow(2.0f, static_cast<float>(I)));
        for (unsigned short J = 0; J < nBlocks; ++J)
        {
            for (unsigned short K = 0; K < nHInputs; ++K)
            {
                unsigned short I1 = J * nHInputs * 2 + K;

                float Wr = 0, Wi = 0;
                ComputeWeight(K * nBlocks, Wr, Wi);

                unsigned short offset = 2 * (I * m_FFTSize + I1);
                WeightsOut[offset + 0] = Wr;
                WeightsOut[offset + 1] = Wi;
            }
        }
    }
}

void OceanTile2DIFFT::ComputeWeight(unsigned short K, float& Wr, float& Wi)
{
    Wr = cos(2 * PI * K / static_cast<float>(m_FFTSize));
    Wi = sin(2 * PI * K / static_cast<float>(m_FFTSize));
}

void OceanTile2DIFFT::EvaluateWaves(float DeltaTime)
{
    PerformIFFTHT(DeltaTime);

    Perform2DIFFT();

    ComputeIFFTNormalGradientFolding();

}

void OceanTile2DIFFT::PerformIFFTHT(float DeltaTime)
{
    // FFT Ht
    m_pFFTHtProgram->bind();

    m_pFFTHtProgram->setUniformValue(m_FFTHtTimeUniformLoc, DeltaTime);

    // input - H0
    m_pGLFuncs->glBindImageTexture(0, m_FFTInitDataTexId, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);

    // output - Ht
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[0], 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[0], 0, GL_TRUE, 1, GL_WRITE_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[0], 0, GL_TRUE, 2, GL_WRITE_ONLY, GL_RGBA16F);

    // Process all vertices. No synchronization needed, so start NxN threads with local size of 1x1.
    m_pGLFuncs->glDispatchCompute(m_FFTSize, m_FFTSize, 1);

    // Make sure, all values are written.
    m_pGLFuncs->glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    m_pFFTHtProgram->release();
}

void OceanTile2DIFFT::Perform2DIFFT(void)
{
     /////// Horizontal pass
    m_pHorizontalProgram->bind();

    m_pGLFuncs->glBindImageTexture(2, m_IndicesTexId, 0, GL_FALSE, 0, GL_READ_ONLY, GL_R16F);
    m_pGLFuncs->glBindImageTexture(3, m_WeightsTexId, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RG16F);

    // input - Ht
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[0], 0, GL_TRUE, 0, GL_READ_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[0], 0, GL_TRUE, 1, GL_READ_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[0], 0, GL_TRUE, 2, GL_READ_ONLY, GL_RGBA16F);

    // output - displacement
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[1], 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[1], 0, GL_TRUE, 1, GL_WRITE_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[1], 0, GL_TRUE, 2, GL_WRITE_ONLY, GL_RGBA16F);

    // compute
    m_pGLFuncs->glDispatchCompute(1, m_FFTSize, 1);

    // Make sure, all values are written.
    m_pGLFuncs->glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    m_pHorizontalProgram->release();

    /////// Vertical pass
    m_pVerticalProgram->bind();

    m_pGLFuncs->glBindImageTexture(2, m_IndicesTexId, 0, GL_FALSE, 0, GL_READ_ONLY, GL_R16F);
    m_pGLFuncs->glBindImageTexture(3, m_WeightsTexId, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RG16F);

    // input - displacement
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[1], 0, GL_TRUE, 0, GL_READ_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[1], 0, GL_TRUE, 1, GL_READ_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[1], 0, GL_TRUE, 2, GL_READ_ONLY, GL_RGBA16F);

    // output - final displacement
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[0], 0, GL_TRUE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[0], 0, GL_TRUE, 1, GL_WRITE_ONLY, GL_RGBA16F);
    m_pGLFuncs->glBindImageTexture(1, m_PingPongTexIds[0], 0, GL_TRUE, 2, GL_WRITE_ONLY, GL_RGBA16F);

    // compute
    m_pGLFuncs->glDispatchCompute(1, m_FFTSize, 1);

    // Make sure, all values are written.
    m_pGLFuncs->glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    m_pVerticalProgram->release();
}

void OceanTile2DIFFT::ComputeIFFTNormalGradientFolding()
{
    m_pFFTNormalGradientFoldingProgram->bind();

    // input
    m_pGLFuncs->glBindImageTexture(0, m_PingPongTexIds[0], 0, GL_TRUE, 0, GL_READ_ONLY, GL_RGBA16F);

    // output
    m_pGLFuncs->glBindImageTexture(1, m_NormalGradientFoldingTexId, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);

    // Process all vertices. No synchronization needed, so start NxN threads with local size of 1x1.
    m_pGLFuncs->glDispatchCompute(m_FFTSize, m_FFTSize, 1);

    // Make sure, all values are written.
    m_pGLFuncs->glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    m_pFFTNormalGradientFoldingProgram->release();
}

void OceanTile2DIFFT::BindFFTWaveDataTexture(void) const
{
    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kPingPongArrayTexUnit_0);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D_ARRAY, m_PingPongTexIds[0]);
}

void OceanTile2DIFFT::BindNormalFoldingTexture() const
{
    m_pGLFuncs->glActiveTexture(GL_TEXTURE0 + kNormalGradientFoldingTexUnit);
    m_pGLFuncs->glBindTexture(GL_TEXTURE_2D, m_NormalGradientFoldingTexId);
}

unsigned short OceanTile2DIFFT::GetFFTWaveDataTexUnitId(void) const
{
    return GetDestinationTexUnitId();
}

unsigned short OceanTile2DIFFT::GetNormalGradientFoldingTexUnitId() const
{
    return kNormalGradientFoldingTexUnit;
}

unsigned int OceanTile2DIFFT::GetSourceTexId ( void ) const
{
    return m_PingPongTexIds[0];
}

unsigned short OceanTile2DIFFT::GetSourceTexUnitId ( void ) const
{
    return kPingPongArrayTexUnit_0;
}

unsigned int OceanTile2DIFFT::GetDestinationTexId ( void ) const
{
    return m_PingPongTexIds[0];
}

unsigned short OceanTile2DIFFT::GetDestinationTexUnitId ( void ) const
{
    return kPingPongArrayTexUnit_0;
}
