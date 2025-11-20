QT       += core gui serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS
TARGET = Sensory
# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    application.cpp \
    communication/adc_communication.cpp \
    communication/messageparser.cpp \
    communication/rs422_interface.cpp \
    communication/simulatorrulemanager.cpp \
    config/settings.cpp \
    config/structure.cpp \
    main.cpp \
    ui/mainwindow.cpp \
    ui/qfonticon.cpp

HEADERS += \
    application.h \
    communication/adc_communication.h \
    communication/messageparser.h \
    communication/rs422_interface.h \
    communication/simulatorrulemanager.h \
    config/functions.h \
    config/settings.h \
    config/structure.h \
    ui/mainwindow.h \
    ui/qfonticon.h


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

FORMS += \
    ui/mainwindow.ui

RESOURCES += \
    resource.qrc
