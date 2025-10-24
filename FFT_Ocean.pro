QT       += core widgets opengl

CONFIG += c++17

SOURCES += \
    config.cpp \
    main.cpp \
    mainwidgetwindow.cpp \
    mainopenglwindow.cpp \
    ocean.cpp \
    oceantile2difft.cpp \
    camera.cpp \
    renderer.cpp \
    renderthread.cpp

HEADERS += \
    config.h \
    mainwidgetwindow.h \
    mainopenglwindow.h \
    mathhelper.h \
    ocean.h \
    oceantile2difft.h \
    camera.h \
    renderer.h \
    renderthread.h

RESOURCES += \
    resources.qrc
