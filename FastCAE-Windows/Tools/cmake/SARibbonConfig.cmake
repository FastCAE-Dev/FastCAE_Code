# SARibbonConfig.cmake

# 根据平台确定子目录
if(WIN32)
    set(SARIBBON_ROOT "${TOOLS_DIR}/Win64/SARibbon")
	
    set(SARIBBON_INCLUDE_DIR "${SARIBBON_ROOT}/include/SARibbon-2.0.1")
    set(SARIBBON_LIB_DIR_DEBUG "${SARIBBON_ROOT}/libd")
    set(SARIBBON_LIB_DIR_RELEASE "${SARIBBON_ROOT}/lib")
	
    set(SARIBBON_DEBUG_SUFFIX "d")          # Debug 库文件名后缀
    set(SARIBBON_RELEASE_SUFFIX "")          # Release 无后缀
	
elseif(UNIX)
    set(SARIBBON_ROOT "${TOOLS_DIR}/Linux64/SARibbon")
	
    set(SARIBBON_INCLUDE_DIR "${SARIBBON_ROOT}/include")
    set(SARIBBON_LIB_DIR "${SARIBBON_ROOT}/lib")
	
    set(SARIBBON_DEBUG_SUFFIX "")            # Linux 下通常不区分 Debug/Release
    set(SARIBBON_RELEASE_SUFFIX "")
else()
    message(FATAL_ERROR "SARibbonConfig.cmake: Unsupported platform")
endif()

# 检查头文件目录是否存在
if(NOT EXISTS "${SARIBBON_INCLUDE_DIR}")
    message(FATAL_ERROR "SARibbon include directory not found: ${SARIBBON_INCLUDE_DIR}")
endif()

# 创建导入目标
if(NOT TARGET SARibbon::SARibbon)
    add_library(SARibbon::SARibbon UNKNOWN IMPORTED)

    # 设置包含目录
    set_target_properties(SARibbon::SARibbon PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${SARIBBON_INCLUDE_DIR}"
    )

    # 根据平台设置库文件位置
    if(WIN32)
        # 检查 Debug 库是否存在
        set(_debug_lib "${SARIBBON_LIB_DIR_DEBUG}/SARibbonBar${SARIBBON_DEBUG_SUFFIX}.lib")

        set(_release_lib "${SARIBBON_LIB_DIR_RELEASE}/SARibbonBar${SARIBBON_RELEASE_SUFFIX}.lib")

        set_target_properties(SARibbon::SARibbon PROPERTIES
            IMPORTED_LOCATION_DEBUG   "${_debug_lib}"
            IMPORTED_LOCATION_RELEASE "${_release_lib}"
        )
    elseif(UNIX)
        # Linux 下使用 so 文件，假设名称为 libSARibbonBar.so
        set(_lib "${SARIBBON_LIB_DIR}/libSARibbonBar.so")
		
        set_target_properties(SARibbon::SARibbon PROPERTIES
            IMPORTED_LOCATION "${_lib}"
        )
    endif()
endif()

if(WIN32)
    # 确保链接器能找到库路径
    target_link_directories(SARibbon::SARibbon INTERFACE
        "$<CONFIG:Debug>:${SARIBBON_LIB_DIR_DEBUG}"
        "$<CONFIG:Release>:${SARIBBON_LIB_DIR_RELEASE}"
    )
elseif(UNIX)
    target_link_directories(SARibbon::SARibbon INTERFACE "${SARIBBON_LIB_DIR}")
endif()