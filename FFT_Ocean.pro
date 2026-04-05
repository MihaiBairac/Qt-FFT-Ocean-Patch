TARGET = FFT_Ocean
TEMPLATE = app

QT       += core widgets opengl

CONFIG += c++17

SOURCES += \
    config.cpp \
    fireParticles.cpp \
    fireRaymarch.cpp \
    gltfmodelrenderer.cpp \
    main.cpp \
    mainwidgetwindow.cpp \
    mainopenglwindow.cpp \
    ocean.cpp \
    oceantile2difft.cpp \
    camera.cpp \
    renderer.cpp \
    renderthread.cpp \
    textrenderer.cpp

HEADERS += \
    config.h \
    fireParticles.h \
    fireRaymarch.h \
    gltfmodelrenderer.h \
    mainwidgetwindow.h \
    mainopenglwindow.h \
    mathhelper.h \
    ocean.h \
    oceantile2difft.h \
    camera.h \
    renderer.h \
    renderthread.h \
    textrenderer.h

INCLUDEPATH += tinygltf

RESOURCES += \
    resources.qrc

target.path += $$(PWD)/install
INSTALLS += target
