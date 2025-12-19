/* Author: BAIRAC MIHAI */

#include "mainwidgetwindow.h"
#include "mainopenglwindow.h"
#include "config.h"
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>

MainWidgetWindow::MainWidgetWindow(QWidget* pParent, QSharedPointer<Config> pConfig)
    : QWidget(pParent)
{
    m_pGLWindow = new MainOpenGLWindow(nullptr, pConfig);

    bool Success = QObject::connect(m_pGLWindow, &MainOpenGLWindow::UpdateWindowTitle, this, &MainWidgetWindow::OnWindowTitleUpdate);
    Q_ASSERT(Success != false);

    QWidget* pGlWinContainer = QWidget::createWindowContainer(m_pGLWindow);
    QGroupBox* pConfigParamsGroup = InitConfigWidgets(pConfig);

    QHBoxLayout* pHBoxLayout = new QHBoxLayout(this);
    pHBoxLayout->setSpacing(1);

    pHBoxLayout->addWidget(pGlWinContainer);
    pHBoxLayout->addWidget(pConfigParamsGroup);
    pHBoxLayout->setStretch(0, 9); // first widget takes 80% of horizontal space
    pHBoxLayout->setStretch(1, 1); // second widget takes w0% of horizontal space

    this->setLayout(pHBoxLayout);
    this->setWindowState(Qt::WindowFullScreen);
}

QGroupBox* MainWidgetWindow::InitConfigWidgets(QSharedPointer<Config> pConfig)
{
    QGroupBox* pConfigParamsGroup = new QGroupBox(this);
    pConfigParamsGroup->setTitle("Scene Parameters");
    QVBoxLayout* pConfigParamsLayout = new QVBoxLayout(pConfigParamsGroup);

    // Camera
    QGroupBox* pCameraGroup = new QGroupBox(pConfigParamsGroup);
    pCameraGroup->setTitle("Camera Parameters");
    QVBoxLayout* pCameraLayout = new QVBoxLayout(pCameraGroup);

    QString CameraText;
    QTextStream CameraStream(&CameraText);
    CameraStream << "InitialPosition: " << pConfig->Scene.Camera.InitialPosition[0] << " " << pConfig->Scene.Camera.InitialPosition[1] << " " << pConfig->Scene.Camera.InitialPosition[2] << "\n";
    CameraStream << "InitialPitch: " << pConfig->Scene.Camera.InitialPitch << "\n";
    CameraStream << "InitialYaw: " << pConfig->Scene.Camera.InitialYaw << "\n";
    CameraStream << "InitialFieldOfView: " << pConfig->Scene.Camera.InitialFieldOfView << "\n";
    CameraStream << "InitialZNear: " << pConfig->Scene.Camera.InitialZNear << "\n";
    CameraStream << "InitialZFar: " << pConfig->Scene.Camera.InitialZFar << "\n";

    QLabel* pCameraLabel = new QLabel(pCameraGroup);
    pCameraLabel->setText(CameraText);

    pCameraLayout->addWidget(pCameraLabel);
    pCameraGroup->setLayout(pCameraLayout);

    // Sun
    QGroupBox* pSunGroup = new QGroupBox(pConfigParamsGroup);
    pSunGroup->setTitle("Sun Parameters");
    QVBoxLayout* pSunLayout = new QVBoxLayout(pSunGroup);

    QString SunText;
    QTextStream SunStream(&SunText);
    SunStream << "InitialTheta: " << pConfig->Scene.Sun.InitialTheta << "\n";
    SunStream << "InitialPhi: " << pConfig->Scene.Sun.InitialPhi << "\n";
    SunStream << "Shininess: " << pConfig->Scene.Sun.Shininess << "\n";
    SunStream << "Strength: " << pConfig->Scene.Sun.Strength << "\n";

    QLabel* pSunLabel = new QLabel(pSunGroup);
    pSunLabel->setText(SunText);

    pSunLayout->addWidget(pSunLabel);
    pSunGroup->setLayout(pSunLayout);


    // Ocean Patch
    QGroupBox* pOceanGroup = new QGroupBox(pConfigParamsGroup);
    pOceanGroup->setTitle("Ocean Patch Parameters");
    QVBoxLayout* pOceanLayout = new QVBoxLayout(pOceanGroup);

        // Grid
        QGroupBox* pOceanGridGroup = new QGroupBox(pOceanGroup);
        pOceanGridGroup->setTitle("Grid Parameters");
        QVBoxLayout* pOceanGridLayout = new QVBoxLayout(pOceanGridGroup);

        QString OceanGridText;
        QTextStream OceanGridStream(&OceanGridText);
        OceanGridStream << "Width " << pConfig->Scene.Ocean.Grid.Width << "\n";
        OceanGridStream << "Height " << pConfig->Scene.Ocean.Grid.Height << "\n";
        OceanGridStream << "Length " << pConfig->Scene.Ocean.Grid.Length << "\n";

        QLabel* pOceanGridLabel = new QLabel(pOceanGridGroup);
        pOceanGridLabel->setText(OceanGridText);

        pOceanGridLayout->addWidget(pOceanGridLabel);
        pOceanGridGroup->setLayout(pOceanGridLayout);

        //FFT Patch
        QGroupBox* pOceanFFTGroup = new QGroupBox(pOceanGroup);
        pOceanFFTGroup->setTitle("FFT Parameters");
        QVBoxLayout* pOceanFFTLayout = new QVBoxLayout(pOceanFFTGroup);

        QString OceanFFTText;
        QTextStream OceanFFTStream(&OceanFFTText);
        OceanFFTStream << "FFTSize: " << pConfig->Scene.Ocean.FFTPatch.FFTSize << "\n";
        OceanFFTStream << "PatchSize: " << pConfig->Scene.Ocean.FFTPatch.PatchSize << "\n";
        OceanFFTStream << "TileScale: " << pConfig->Scene.Ocean.FFTPatch.TileScale << "\n";
        OceanFFTStream << "Wave.Ampltitude: " << pConfig->Scene.Ocean.FFTPatch.Wave.Ampltitude << "\n";
        OceanFFTStream << "Wave.ChoppyScal: " << pConfig->Scene.Ocean.FFTPatch.Wave.ChoppyScale << "\n";
        OceanFFTStream << "Wave.Wind.Direction: " << pConfig->Scene.Ocean.FFTPatch.Wave.Wind.Direction[0] << " " << pConfig->Scene.Ocean.FFTPatch.Wave.Wind.Direction[1] << "\n";
        OceanFFTStream << "Wave.Wind.Speed: " << pConfig->Scene.Ocean.FFTPatch.Wave.Wind.Speed << "\n";
        OceanFFTStream << "Wave.Wind.SpeedMaxLimit: " << pConfig->Scene.Ocean.FFTPatch.Wave.Wind.SpeedMaxLimit << "\n";
        OceanFFTStream << "Wave.SpectrumPhillips.OpposingWavesFactor: " << pConfig->Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.OpposingWavesFactor << "\n";
        OceanFFTStream << "Wave.SpectrumPhillips.VerySmallWavesFactore: " << pConfig->Scene.Ocean.FFTPatch.Wave.SpectrumPhillips.VerySmallWavesFactor << "\n";
        OceanFFTStream << "Wave.DispersionFrequency.TimePeriod: " << pConfig->Scene.Ocean.FFTPatch.Wave.DispersionFrequency.TimePeriod << "\n";
        OceanFFTStream << "Foam.CoverageFactor: " << pConfig->Scene.Ocean.FFTPatch.Foam.CoverageFactor << "\n";
        OceanFFTStream << "Foam.ScaleFactor: " << pConfig->Scene.Ocean.FFTPatch.Foam.ScaleFactor << "\n";

        QLabel* pOceanFFTLabel = new QLabel(pOceanFFTGroup);
        pOceanFFTLabel->setText(OceanFFTText);

        pOceanFFTLayout->addWidget(pOceanFFTLabel);
        pOceanFFTGroup->setLayout(pOceanFFTLayout);

        //Surface
        QGroupBox* pOceanSurfaceGroup = new QGroupBox(pOceanGroup);
        pOceanSurfaceGroup->setTitle("Surface Parameters");
        QVBoxLayout* pOceanSurfaceLayout = new QVBoxLayout(pOceanSurfaceGroup);

        QString OceanSurfaceText;
        QTextStream OceanSurfaceStream(&OceanSurfaceText);
        OceanSurfaceStream << "WaterColour: " << pConfig->Scene.Ocean.Surface.WaterColour[0] << " " << pConfig->Scene.Ocean.Surface.WaterColour[1] << " " << pConfig->Scene.Ocean.Surface.WaterColour[2] << "\n";
        OceanSurfaceStream << "WaterRefrColour: " << pConfig->Scene.Ocean.Surface.WaterRefrColour[0] << "" << pConfig->Scene.Ocean.Surface.WaterRefrColour[1] << " " << pConfig->Scene.Ocean.Surface.WaterRefrColour[2] << "\n";
        OceanSurfaceStream << "SubSurfaceScattering.Colour: " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Colour[0] << " " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Colour[1] << " " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Colour[2] << "\n";
        OceanSurfaceStream << "SubSurfaceScattering.Scale: " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Scale << "\n";
        OceanSurfaceStream << "SubSurfaceScattering.Power: " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.Power << "\n";
        OceanSurfaceStream << "SubSurfaceScattering.WaveHeightScale: " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.WaveHeightScale << "\n";
        OceanSurfaceStream << "SubSurfaceScattering.MaxAllowedVale: " << pConfig->Scene.Ocean.Surface.SubSurfaceScattering.MaxAllowedValue << "\n";

        QLabel* pOceanSurfaceLabel = new QLabel(pOceanSurfaceGroup);
        pOceanSurfaceLabel->setText(OceanSurfaceText);

        pOceanSurfaceLayout->addWidget(pOceanSurfaceLabel);
        pOceanSurfaceGroup->setLayout(pOceanSurfaceLayout);

    //
    pOceanLayout->addWidget(pOceanGridGroup);
    pOceanLayout->addWidget(pOceanFFTGroup);
    pOceanLayout->addWidget(pOceanSurfaceGroup);
    pOceanGroup->setLayout(pOceanLayout);

    //
    pConfigParamsLayout->addWidget(pCameraGroup);
    pConfigParamsLayout->addWidget(pSunGroup);
    pConfigParamsLayout->addWidget(pOceanGroup);
    pConfigParamsLayout->addStretch(50);

    //
    pConfigParamsGroup->setLayout(pConfigParamsLayout);

    return pConfigParamsGroup;
}

void MainWidgetWindow::OnWindowTitleUpdate(const QString& Title)
{
    this->setWindowTitle(Title);
}

void MainWidgetWindow::resizeEvent(QResizeEvent *pEvent)
{
    QSize newSize = pEvent->size();

    m_pGLWindow->resize(newSize.width() * 0.8f, newSize.height());
    //m_pGlWinContainer->resize(pEvent->size());

    QWidget::resizeEvent(pEvent);
}
