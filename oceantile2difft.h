/* Author: BAIRAC MIHAI */

#ifndef OCEANTILE2DIFFT_H
#define OCEANTILE2DIFFT_H

#include <QSharedPointer>
#include <QScopedPointer>
#include <QVector>
#include <QString>
#include <QVector2D>

class QOpenGLFunctions_4_4_Core;
class QOpenGLShaderProgram;
struct Config;

/*
 * This class compute 2 IFFT, 1 vertically and 1 horziontally being a 2D IFFT
 */
class OceanTile2DIFFT
{
public:
    OceanTile2DIFFT(QSharedPointer<Config> pConfig);
    ~OceanTile2DIFFT();

    void Initialize(QOpenGLFunctions_4_4_Core* pGLFuncs);
    void EvaluateWaves(float DeltaTime);

    void BindFFTWaveDataTexture() const;
    void BindNormalFoldingTexture() const;

    unsigned short GetFFTWaveDataTexUnitId() const;
    unsigned short GetNormalGradientFoldingTexUnitId() const;

    void BindDestinationTexture() const;

    unsigned int GetSourceTexId() const;
    unsigned short GetSourceTexUnitId() const;
    unsigned int GetDestinationTexId() const;
    unsigned short GetDestinationTexUnitId() const;

private:
    void Destroy();

    void InitConfig();
    void InitShaders();
    void InitTextures();

    void PerformIFFTHT(float DeltaTime);
    void Perform2DIFFT();
    void ComputeIFFTNormalGradientFolding();

    void InitFFTData();
    float PhillipsSpectrum (const QVector2D& WaveVector) const;
    QVector2D GaussianRandomVariable() const;
    float UniformRandomVariable() const;
    float DispersionFrequency(const QVector2D& WaveVector) const;

    void ComputeIndicesLookupTexture(QVector<float>& IndicesOut);
    void ShuffleIndices(unsigned short N, unsigned short Offset, QVector<float>& IndicesOut);

    void ComputeWeightsLookupTexture(QVector<float>& WeightsOut);
    void ComputeWeight(unsigned short K, float& Wr, float& Wi);


    QSharedPointer<Config> m_pConfig;

    /// IFFT 2D
    unsigned short m_NumButterflies;
    int m_FFTSize;
    float m_WaveAmplitudeScale;

    static const unsigned short m_kPingPongLayerCount = 2;

    unsigned int m_IndicesTexId, m_WeightsTexId = 0;
    unsigned int m_PingPongTexIds[m_kPingPongLayerCount];
    unsigned int m_FFTInitDataTexId = 0;
    unsigned int m_NormalGradientFoldingTexId = 0;

    QOpenGLFunctions_4_4_Core *m_pGLFuncs = nullptr;

    QScopedPointer<QOpenGLShaderProgram> m_pHorizontalProgram, m_pVerticalProgram;

    //// IFFT Ht
    QScopedPointer<QOpenGLShaderProgram> m_pFFTHtProgram;
    int m_FFTHtTimeUniformLoc = -1;

    //// IFFT Normal gradient folding
    QScopedPointer<QOpenGLShaderProgram> m_pFFTNormalGradientFoldingProgram;

    ////////
    QVector<QVector4D> m_FFTInitData;
};

#endif // OCEANTILE2DIFFT_H
