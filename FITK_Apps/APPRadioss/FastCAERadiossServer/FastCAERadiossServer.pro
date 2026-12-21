TEMPLATE    =  app
CONFIG     +=  c++11
CONFIG     +=  qt
TARGET      =  FastCAERadiossServer
QT         +=  core widgets gui
DEFINES    +=  FastCAERadiossServer_API

unix:!mac{ QMAKE_LFLAGS += "-Wl,-rpath,\'\$$ORIGIN/\'" }

include(./FastCAERadiossServer.pri)
include(./SogouWorkflow.pri)

win32{

    INCLUDEPATH    +=  ./   \
                       ../  \ 

    Release:DESTDIR         = ../output/bin
    Release:MOC_DIR         = ../generate/FastCAERadiossServer/release/moc
    Release:RCC_DIR         = ../generate/FastCAERadiossServer/release/rcc
    Release:UI_DIR          = ../generate/FastCAERadiossServer/release/qui
    Release:OBJECTS_DIR     = ../generate/FastCAERadiossServer/release/obj
    Release:LIBS +=  \
        -L../output/bin  \
        -lFITKServerFramework \
        -lFITKCore \
   


    Debug:CONFIG            +=  console
    Debug:DESTDIR         = ../output/bin_d
    Debug:MOC_DIR         = ../generate/FastCAERadiossServer/debug/moc
    Debug:RCC_DIR         = ../generate/FastCAERadiossServer/debug/rcc
    Debug:UI_DIR          = ../generate/FastCAERadiossServer/debug/qui
    Debug:OBJECTS_DIR     = ../generate/FastCAERadiossServer/debug/obj
    Debug:LIBS +=  \
        -L../output/bin_d \
        -lFITKServerFramework \
        -lFITKCore \
     


    message("Windows FastCAERadiossServer generated")
}

unix{

    INCLUDEPATH    +=   ./  \
                        ../ \
                        ../../ \

    CONFIG          += console
    CONFIG          += plugin
    DESTDIR         = ../../output/bin
    MOC_DIR         = ../../generate/FastCAERadiossServer/release/moc
    UI_DIR          = ../../generate/FastCAERadiossServer/release/qui
    RCC_DIR         = ../../generate/FastCAERadiossServer/release/rcc
    OBJECTS_DIR     = ../../generate/FastCAERadiossServer/release/obj
    LIBS += \
        -L../../output/bin \
        -lFITKServerFramework \
        -lFITKCore \
       

    message("Linux FastCAERadiossServer generated")
}

