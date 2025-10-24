/* Author: BAIRAC MIHAI */

#include "mainwidgetwindow.h"
#include "config.h"
#include <QApplication>
#include <QSharedPointer>

int main(int argc, char *argv[])
{
    QSharedPointer<Config> pGlobalConfig(new Config);

    QApplication App(argc, argv);
    App.setApplicationVersion(pGlobalConfig->App.Version);

    MainWidgetWindow Win(nullptr, pGlobalConfig);
    Win.showMaximized();

    return App.exec();
}
