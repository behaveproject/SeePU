QT += core gui charts axcontainer

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += qt6 config c++17

#Fail to compile if deprecated APIs.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

# Copy assets to build output directory automatically after each build
win32 {
    QMAKE_POST_LINK += \
        (robocopy \"$$PWD/images\" \"$$OUT_PWD/release/images\" /E /NJH /NJS /NFL /NDL) & \
        (robocopy \"$$PWD/images/metaphor\" \"$$OUT_PWD/release/images/metaphor\" /E /NJH /NJS /NFL /NDL) & \
        (robocopy \"$$PWD/configs\" \"$$OUT_PWD/release/configs\" /E /NJH /NJS /NFL /NDL) & \
        \"$$[QT_INSTALL_BINS]/windeployqt.exe\" \"$$OUT_PWD/release/SeePU.exe\" & exit 0
}

images.path = $$DESTDIR/images
images.files += images/*
images.files += images/metaphor/*  # Include metaphor directory

configs.path = $$DESTDIR/configs
configs.files += configs/*  # Include all files in the configs directory

INSTALLS += images configs  # Add configs to the install list

LIBS += -lAdvapi32 -lPdh

SOURCES += \
    applicationpaths.cpp \
    barchartfactory.cpp \
    chartfactory.cpp \
    chartfactorymanager.cpp \
    configuration.cpp \
    linechartfactory.cpp \
    main.cpp \
    mainwindow.cpp \
    monitoring/EnergyGatherer.cpp \
    monitoring/ProcessInfoGatherer.cpp \
    monitoring/SystemInfoGatherer.cpp \
    monitoring/datalogger.cpp \
    notificationmanager.cpp \
    piechartfactory.cpp \
    titlebarwidget.cpp

HEADERS += \
    applicationpaths.h \
    barchartfactory.h \
    chartfactory.h \
    chartfactorymanager.h \
    configuration.h \
    linechartfactory.h \
    mainwindow.h \
    monitoring/EnergyGatherer.h \
    monitoring/ProcessInfoGatherer.h \
    monitoring/SystemInfoGatherer.h \
    monitoring/datalogger.h \
    notificationmanager.h \
    piechartfactory.h \
    titlebarwidget.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    configs/*  # Include all files in the configs directorys
