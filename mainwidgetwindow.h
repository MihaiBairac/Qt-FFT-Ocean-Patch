/* Author: BAIRAC MIHAI */

#ifndef MAINWIDGETWINDOW_H
#define MAINWIDGETWINDOW_H

#include <QWidget>
#include <QString>
#include <QSharedPointer>

struct Config;
class MainOpenGLWindow;
class QGroupBox;


class MainWidgetWindow : public QWidget
{
    Q_OBJECT
public:
    MainWidgetWindow(QWidget* pParent = nullptr, QSharedPointer<Config> pConfig = nullptr);

private:
    QGroupBox* InitConfigWidgets(QSharedPointer<Config> pConfig);

    Q_SLOT void OnWindowTitleUpdate(const QString& Title);

    void resizeEvent(QResizeEvent *pEvent) override;

    MainOpenGLWindow* m_pGLWindow = nullptr;;
    QWidget* m_pGlWinContainer = nullptr;
};

#endif // MAINWIDGETWINDOW_H
