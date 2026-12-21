HEADERS += \ 
    $$PWD/FITKCoreAPI.h \
    $$PWD/FITKCoreMacros.h \
    $$PWD/FITKType.h \
    $$PWD/FITKAbstractObject.hpp \
    $$PWD/FITKColorMap.hpp \
    $$PWD/FITKAbstractObjectContainer.hpp \
    $$PWD/FITKAbstractGUIObject.h \
    $$PWD/FITKAbstractGUIDialog.h \
    $$PWD/FITKAbstractDataManagerPrivate.h \
    $$PWD/FITKAbstractDataManager.hpp \
    $$PWD/FITKAbstractDataManagerHelper.h \
    $$PWD/FITKAbstractDataObject.h \
    $$PWD/FITKAbstractNDataObject.h \
    $$PWD/FITKDataRepo.h \
    $$PWD/FITKGUIRepo.h \
    $$PWD/FITKVec3D.h \
    $$PWD/FITKVec3DAlg.h \
    $$PWD/FITKDirFileTools.h \
    $$PWD/FITKAbstractFactory.h \
    $$PWD/FITKDataFactory.h \
    $$PWD/FITKAbstractGUI.h \
    $$PWD/FITKThreadPool.h \
    $$PWD/FITKThreadPoolPrivate.h \
    $$PWD/FITKThreadTask.h \
    $$PWD/FITKThreadTaskGroup.h \
    $$PWD/FITKAbstractOperator.h \
    $$PWD/FITKOperatorRepo.h \
    $$PWD/FITKOperatorRepoPrivate.h \
    $$PWD/FITKEnumTransformer.hpp \
    $$PWD/FITKActionOperator.h \
    $$PWD/FITKAbstractParam.hpp \
    $$PWD/FITKAbstractParamList.h \
    $$PWD/FITKAbstractGraphWidget.h \
    $$PWD/FITKAbstractGraphObject.h \
    $$PWD/FITKGraphObjRepo.h \
    $$PWD/FITKVarientParams.h \
    $$PWD/FITKCircleAlg.h \
    $$PWD/FITKTreeWidgetOperator.h \
    $$PWD/FITKNumberComplex.h \
    $$PWD/FITKTriangleAlg.h \
    $$PWD/FITKScriptTextRepo.h \
    $$PWD/FITKLibInfo.h \
    $$PWD/FITKContainerAlg.h \
    $$PWD/FITKSystemInfo.h \

SOURCES += \
    $$PWD/FITKAbstractObject.cpp \
    $$PWD/FITKAbstractObjectContainer.cpp \
    $$PWD/FITKAbstractGUIObject.cpp \
    $$PWD/FITKAbstractGUIDialog.cpp \
    $$PWD/FITKAbstractDataObject.cpp \
    $$PWD/FITKAbstractNDataObject.cpp \
    $$PWD/FITKAbstractDataManagerPrivate.cpp \
    $$PWD/FITKAbstractDataManagerHelper.cpp \
    $$PWD/FITKDataRepo.cpp \
    $$PWD/FITKGUIRepo.cpp \
    $$PWD/FITKVec3D.cpp \
    $$PWD/FITKVec3DAlg.cpp \
    $$PWD/FITKDirFileTools.cpp \
    $$PWD/FITKAbstractFactory.cpp \
    $$PWD/FITKDataFactory.cpp \
    $$PWD/FITKAbstractGUI.cpp \
    $$PWD/FITKThreadPool.cpp  \
    $$PWD/FITKThreadPoolPrivate.cpp \
    $$PWD/FITKThreadTask.cpp \
    $$PWD/FITKThreadTaskGroup.cpp \
    $$PWD/FITKAbstractOperator.cpp \
    $$PWD/FITKOperatorRepo.cpp \
    $$PWD/FITKOperatorRepoPrivate.cpp \
    $$PWD/FITKActionOperator.cpp \
    $$PWD/FITKAbstractParamList.cpp \
    $$PWD/FITKAbstractGraphWidget.cpp \
    $$PWD/FITKAbstractGraphObject.cpp \
    $$PWD/FITKGraphObjRepo.cpp \
    $$PWD/FITKVarientParams.cpp \
    $$PWD/FITKCircleAlg.cpp \
    $$PWD/FITKTreeWidgetOperator.cpp \
    $$PWD/FITKNumberComplex.cpp \
    $$PWD/FITKTriangleAlg.cpp \
    $$PWD/FITKScriptTextRepo.cpp \
    $$PWD/FITKLibInfo.cpp \
    $$PWD/FITKContainerAlg.cpp \
    $$PWD/FITKSystemInfo.cpp \
    
    
FORMS += \
#    $$PWD/PluginManageDialog.ui \
 
 
RESOURCES += $$PWD/OpenGL.qrc

#RC_FILE += ../qrc/qianfan.rc

DISTFILES += \
    $$PWD/License.txt \
