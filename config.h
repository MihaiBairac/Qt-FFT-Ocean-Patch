/* Author: BAIRAC MIHAI */

#ifndef CONFIG_H
#define CONFIG_H

#include <QSize>
#include <QString>
#include <QVector2D>
#include <QVector3D>
#include <QVector4D>
#include <QDebug>

struct Config
{
    Config();

    struct App
    {
        QString Name;
        QString Version;
    } App;

    struct Window
    {
        QSize size;
    } Window;

    struct Simulation
    {
        float TimeSpeed;
    } Simulation;

    struct Input
    {
        float MouseSpeed;
        float KeySpeed;
    } Input;

    struct Rendering
    {
        struct OpenGLContext
        {
            int MajorVersion;
            int MinorVersion;

            bool IsCoreProfile;
            bool IsDebugContext;

            bool IsVSyncON;

        } OpenGLContext;

        struct FrameBuffer
        {
            QVector4D ClearColour;

        } FrameBuffer;
    } Rendering;

    // Light
    struct HDR
    {
        float Exposure;
    } HDR;

    struct Scene
    {
        struct Camera
        {
            QVector3D InitialPosition;
            float InitialPitch;
            float InitialYaw;
            float InitialFieldOfView;
            float InitialZNear;
            float InitialZFar;
        } Camera;

        struct Sun
        {
            float InitialTheta;
            float InitialPhi;
            float Shininess;
            float Strength;
        } Sun;

        struct Ocean
        {
            struct Grid
            {
                int Width;
                int Height;
                int Length;
            } Grid;

            struct FFTPatch
            {
                int FFTSize;
                int PatchSize;
                float TileScale;

                struct Wave
                {
                    float Ampltitude;
                    float ChoppyScale;

                    struct Wind
                    {
                        QVector2D Direction;
                        float Speed;
                        float SpeedMaxLimit;
                    } Wind;

                    struct SpectrumPhillips
                    {
                        float OpposingWavesFactor;
                        float VerySmallWavesFactor;
                    } SpectrumPhillips;

                    struct DispersionFrequency
                    {
                        float TimePeriod;
                    } DispersionFrequency;
                } Wave;

                struct Foam
                {
                    float CoverageFactor;
                    float ScaleFactor;
                } Foam;
            } FFTPatch;

            struct Surface
            {
                QVector3D WaterColour;
                QVector3D WaterRefrColour;

                struct SubSurfaceScattering
                {
                    QVector3D Colour;
                    float Scale;
                    float Power;
                    float WaveHeightScale;
                    float MaxAllowedValue;
                } SubSurfaceScattering;
            } Surface;
        } Ocean;
    } Scene;

    QString Text;

private:
    void Initialize();
    void ListConfig();
    void PopulateText();
};

#endif // CONFIG_H
