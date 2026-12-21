# QCefViewConfig.cmake

# 根据平台确定子目录
if(WIN32)
    set(QCEFVIEW_ROOT "${TOOLS_DIR}/Win64/QCefView")

    set(QCEFVIEW_INCLUDE_DIR "${QCEFVIEW_ROOT}/include")
    set(QCEFVIEW_BIN_DIR_DEBUG "${QCEFVIEW_ROOT}/bind")
    set(QCEFVIEW_BIN_DIR_RELEASE "${QCEFVIEW_ROOT}/bin")
    set(QCEFVIEW_LIB_DIR_DEBUG "${QCEFVIEW_ROOT}/libd")
    set(QCEFVIEW_LIB_DIR_RELEASE "${QCEFVIEW_ROOT}/lib")

elseif(UNIX)
    set(QCEFVIEW_ROOT "${TOOLS_DIR}/Linux64/QCefView")

    set(QCEFVIEW_INCLUDE_DIR "${QCEFVIEW_ROOT}/include")
    set(QCEFVIEW_BIN_DIR "${QCEFVIEW_ROOT}/bin")
    set(QCEFVIEW_LIB_DIR "${QCEFVIEW_ROOT}/lib")

else()
    message(FATAL_ERROR "QCefViewConfig.cmake: Unsupported platform")
endif()

# 检查头文件目录是否存在
if(NOT EXISTS "${QCEFVIEW_INCLUDE_DIR}")
    message(FATAL_ERROR "QCefView include directory not found: ${QCEFVIEW_INCLUDE_DIR}")
endif()

# 创建导入目标
if(NOT TARGET QCefView::QCefView)
    add_library(QCefView::QCefView UNKNOWN IMPORTED)

    # 设置包含目录
    set_target_properties(QCefView::QCefView PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${QCEFVIEW_INCLUDE_DIR}"
    )

    # 根据平台设置库文件位置
    if(WIN32)
        set_target_properties(QCefView::QCefView PROPERTIES
            IMPORTED_LOCATION_DEBUG   "${QCEFVIEW_LIB_DIR_DEBUG}/QCefView.lib"
            IMPORTED_LOCATION_RELEASE "${QCEFVIEW_LIB_DIR_RELEASE}/QCefView.lib"
        )

        # 确保链接器能找到库路径
        target_link_directories(QCefView::QCefView INTERFACE
            "$<CONFIG:Debug>:${QCEFVIEW_LIB_DIR_DEBUG}"
            "$<CONFIG:Release>:${QCEFVIEW_LIB_DIR_RELEASE}"
        )
    elseif(UNIX)
        set_target_properties(QCefView::QCefView PROPERTIES
            IMPORTED_LOCATION "${QCEFVIEW_LIB_DIR}/libQCefView.so"
        )

        target_link_directories(QCefView::QCefView INTERFACE "${QCEFVIEW_LIB_DIR}")
    endif()
endif()
