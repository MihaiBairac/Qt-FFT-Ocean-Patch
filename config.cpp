/* Author: BAIRAC MIHAI */

#include "config.h"
#include "mathhelper.h"
#include <QTextStream>

Config::Config()
{
    Initialize();
    ListConfig();
    PopulateText();
}

void Config::Initialize()
{
    App.Name = "Qt Native GL - FFT Ocean Tile - RenderThread";
    App.Version = "1.0";

    Window.size.setWidth(1920);
    Window.size.setHeight(1080);

    Simulation.TimeSpeed = 5.0f;

    Input.KeySpeed = 25.0f;
    Input.MouseSpeed = 0.001f;

    Rendering.OpenGLContext.MajorVersion = 4;
    Rendering.OpenGLContext.MinorVersion = 5;
    Rendering.OpenGLContext.IsCoreProfile = true;
    Rendering.OpenGLContext.IsDebugContext = true;
    Rendering.OpenGLContext.IsVSyncON = false;

    //Rendering.FrameBuffer.ClearColour = QVector4D(0.5f, 0.5f, 0.5f, 1.0f);
    //Rendering.FrameBuffer.ClearColour = QVector4D(0.3f, 0.3f, 0.3f, 1.0f);
    Rendering.FrameBuffer.ClearColour = QVector4D(0.1f, 0.1f, 0.1f, 1.0f);

    HDR.Exposure = 2.0f;

    Scene.Camera.InitialPosition = QVector3D(250.0, 150.0, 750.0);//213.581, 132.064, 709.859);//-195.058, 81.2343, 311.478);//250.0f, 100.5f, 165.0f);
    Scene.Camera.InitialPitch = 0.0f;
    Scene.Camera.InitialYaw = PI;
    Scene.Camera.InitialFieldOfView = 45.0;
    Scene.Camera.InitialZNear = 0.1f;
    Scene.Camera.InitialZFar = 10000.0f;

    Scene.Sun.InitialTheta = 117.5f;
    Scene.Sun.InitialPhi = 66.5f;
    Scene.Sun.Shininess = 500.0f;//300.0f;
    Scene.Sun.Strength = 2.0f;//5.0f;//10.0f; - TODO not used anymore

    Scene.Ocean.Grid.Width = 512;//256;
    Scene.Ocean.Grid.Height = 512;//256;
    Scene.Ocean.Grid.Length = 512;//256;

    Scene.Ocean.FFTPatch.FFTSize = 512;//256;
    Scene.Ocean.FFTPatch.PatchSize = 512;//384;
    Scene.Ocean.FFTPatch.TileScale = 1.0f;
    Scene.Ocean.FFTPatch.Wave.Ampltitude = 1.0f;
    Scene.Ocean.FFTPatch.Wave.ChoppyScale = 1.0f;
    Scene.Ocean.FFTPatch.Wave.Wind.Direction = QVector2D(0.5, 1.0);
    Scene.Ocean.FFTPatch.Wave.Wind.Speed = 50.0f;
    Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit = 100.0f;
    Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor = 0.01f;
    Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactor = 0.0001f;
    Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod = 200.0f;
    Scene.Ocean.FFTPatch.Foam.CoverageFactor = 1.0f;//1.5f;
    Scene.Ocean.FFTPatch.Foam.ScaleFactor = 1.0f;

    Scene.Ocean.Surface.WaterColour = QVector3D(0.17f, 0.26f, 0.31f);
    Scene.Ocean.Surface.WaterRefrColour = QVector3D(0.01f, 0.045f, 0.057f);
    Scene.Ocean.Surface.SubSurfaceScattering.Colour = QVector3D(0.05f, 0.2f, 0.25f);
    Scene.Ocean.Surface.SubSurfaceScattering.Scale = 2.0f; //2.0
    Scene.Ocean.Surface.SubSurfaceScattering.Power = 4.0f; //2.0f
    Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale = 1.0f;
    Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedValue = 15.0f;//1.5f;
}

void Config::ListConfig()
{
    qDebug() << "App.Name " << App.Name;
    qDebug() << "App.Version " << App.Version;
    qDebug() << "Window.size " << Window.size.width() << "," << Window.size.height();
    qDebug() << "Simulation.TimeSpeed " << Simulation.TimeSpeed;
    qDebug() << "Input.KeySpeed " << Input.KeySpeed;
    qDebug() << "Input.MouseSpeed " << Input.MouseSpeed;
    qDebug() << "Rendering.OpenGLContext.MajorVersion " << Rendering.OpenGLContext.MajorVersion;
    qDebug() << "Rendering.OpenGLContext.MinorVersion " << Rendering.OpenGLContext.MinorVersion;
    qDebug() << "Rendering.OpenGLContext.IsCoreProfile " << Rendering.OpenGLContext.IsCoreProfile;
    qDebug() << "Rendering.OpenGLContext.IsDebugContext " << Rendering.OpenGLContext.IsDebugContext;
    qDebug() << "Rendering.OpenGLContext.IsVSyncON " << Rendering.OpenGLContext.IsVSyncON;
    qDebug() << "Rendering.FrameBuffer.ClearColour " << Rendering.FrameBuffer.ClearColour;
    qDebug() << "HDR.Exposure " << HDR.Exposure;
    qDebug() << "Scene.Camera.InitialPosition " << Scene.Camera.InitialPosition;
    qDebug() << "Scene.Camera.InitialPitch " << Scene.Camera.InitialPitch;
    qDebug() << "Scene.Camera.InitialYaw " << Scene.Camera.InitialYaw;
    qDebug() << "Scene.Camera.InitialFieldOfView " << Scene.Camera.InitialFieldOfView;
    qDebug() << "Scene.Camera.InitialZNear " << Scene.Camera.InitialZNear;
    qDebug() << "Scene.Camera.InitialZFar " << Scene.Camera.InitialZFar;
    qDebug() << "Scene.Sun.InitialTheta " << Scene.Sun.InitialTheta;
    qDebug() << "Scene.Sun.InitialPhi " << Scene.Sun.InitialPhi;
    qDebug() << "Scene.Sun.Shininess " << Scene.Sun.Shininess;
    qDebug() << "Scene.Sun.Strength " << Scene.Sun.Strength;
    qDebug() << "Scene.Ocean.Grid.Width " << Scene.Ocean.Grid.Width;
    qDebug() << "Scene.Ocean.Grid.Height " << Scene.Ocean.Grid.Height;
    qDebug() << "Scene.Ocean.Grid.Length " << Scene.Ocean.Grid.Length;
    qDebug() << "Scene.Ocean.FFTPatch.FFTSize " << Scene.Ocean.FFTPatch.FFTSize;
    qDebug() << "Scene.Ocean.FFTPatch.PatchSize " << Scene.Ocean.FFTPatch.PatchSize;
    qDebug() << "Scene.Ocean.FFTPatch.TileScale " << Scene.Ocean.FFTPatch.TileScale;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.Ampltitude " << Scene.Ocean.FFTPatch.Wave.Ampltitude;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.ChoppyScal " << Scene.Ocean.FFTPatch.Wave.ChoppyScale;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.Wind.Direction " << Scene.Ocean.FFTPatch.Wave.Wind.Direction;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.Wind.Speed " << Scene.Ocean.FFTPatch.Wave.Wind.Speed;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit " << Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor " << Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactore " << Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactor;
    qDebug() << "Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod " << Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod;
    qDebug() << "Scene.Ocean.FFTPatch.Foam.CoverageFactor " << Scene.Ocean.FFTPatch.Foam.CoverageFactor;
    qDebug() << "Scene.Ocean.FFTPatch.Foam.ScaleFactor " << Scene.Ocean.FFTPatch.Foam.ScaleFactor;
    qDebug() << "Scene.Ocean.Surface.WaterColour " << Scene.Ocean.Surface.WaterColour;
    qDebug() << "Scene.Ocean.Surface.WaterRefrColour " << Scene.Ocean.Surface.WaterRefrColour;
    qDebug() << "Scene.Ocean.Surface.SubSurfaceScattering.Colour " << Scene.Ocean.Surface.SubSurfaceScattering.Colour;
    qDebug() << "Scene.Ocean.Surface.SubSurfaceScattering.Scale " << Scene.Ocean.Surface.SubSurfaceScattering.Scale;
    qDebug() << "Scene.Ocean.Surface.SubSurfaceScattering.Power " << Scene.Ocean.Surface.SubSurfaceScattering.Power;
    qDebug() << "Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale " << Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale;
    qDebug() << "Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedVale " << Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedValue;
}

void Config::PopulateText()
{
    QTextStream TextStream(&Text);

    TextStream << "Scene.Camera.InitialPosition " << &Scene.Camera.InitialPosition << "\n";
    TextStream << "Scene.Camera.InitialPitch " << Scene.Camera.InitialPitch << "\n";
    TextStream << "Scene.Camera.InitialYaw " << Scene.Camera.InitialYaw << "\n";
    TextStream << "Scene.Camera.InitialFieldOfView " << Scene.Camera.InitialFieldOfView << "\n";
    TextStream << "Scene.Camera.InitialZNear " << Scene.Camera.InitialZNear << "\n";
    TextStream << "Scene.Camera.InitialZFar " << Scene.Camera.InitialZFar << "\n";
    TextStream << "Scene.Sun.InitialTheta " << Scene.Sun.InitialTheta << "\n";
    TextStream << "Scene.Sun.InitialPhi " << Scene.Sun.InitialPhi << "\n";
    TextStream << "Scene.Sun.Shininess " << Scene.Sun.Shininess << "\n";
    TextStream << "Scene.Sun.Strength " << Scene.Sun.Strength << "\n";
    TextStream << "Scene.Ocean.Grid.Width " << Scene.Ocean.Grid.Width << "\n";
    TextStream << "Scene.Ocean.Grid.Height " << Scene.Ocean.Grid.Height << "\n";
    TextStream << "Scene.Ocean.Grid.Length " << Scene.Ocean.Grid.Length << "\n";
    TextStream << "Scene.Ocean.FFTPatch.FFTSize " << Scene.Ocean.FFTPatch.FFTSize << "\n";
    TextStream << "Scene.Ocean.FFTPatch.PatchSize " << Scene.Ocean.FFTPatch.PatchSize << "\n";
    TextStream << "Scene.Ocean.FFTPatch.TileScale " << Scene.Ocean.FFTPatch.TileScale << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.Ampltitude " << Scene.Ocean.FFTPatch.Wave.Ampltitude << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.ChoppyScal " << Scene.Ocean.FFTPatch.Wave.ChoppyScale << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.Wind.Direction " << &Scene.Ocean.FFTPatch.Wave.Wind.Direction << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.Wind.Speed " << Scene.Ocean.FFTPatch.Wave.Wind.Speed << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit " << Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor " << Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactore " << Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactor << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod " << Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Foam.CoverageFactor " << Scene.Ocean.FFTPatch.Foam.CoverageFactor << "\n";
    TextStream << "Scene.Ocean.FFTPatch.Foam.ScaleFactor " << Scene.Ocean.FFTPatch.Foam.ScaleFactor << "\n";
    TextStream << "Scene.Ocean.Surface.WaterColour " << &Scene.Ocean.Surface.WaterColour << "\n";
    TextStream << "Scene.Ocean.Surface.WaterRefrColour " << &Scene.Ocean.Surface.WaterRefrColour << "\n";
    TextStream << "Scene.Ocean.Surface.SubSurfaceScattering.Colour " << &Scene.Ocean.Surface.SubSurfaceScattering.Colour << "\n";
    TextStream << "Scene.Ocean.Surface.SubSurfaceScattering.Scale " << Scene.Ocean.Surface.SubSurfaceScattering.Scale << "\n";
    TextStream << "Scene.Ocean.Surface.SubSurfaceScattering.Power " << Scene.Ocean.Surface.SubSurfaceScattering.Power << "\n";
    TextStream << "Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale " << Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale << "\n";
    TextStream << "Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedVale " << Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedValue << "\n";
}
