# DimeConfig.cmake – Dime 库的 CMake 导入配置文件

# 根据平台设置 Dime 根目录
if(WIN32)
    set(DIME_BASE_DIR "${TOOLS_DIR}/Win64/dime")
elseif(UNIX)
    set(DIME_BASE_DIR "${TOOLS_DIR}/Linux64/dime")
else()
    message(FATAL_ERROR "DimeConfig.cmake: Unsupported platform")
endif()

# 头文件目录
set(DIME_INCLUDE_DIR "${DIME_BASE_DIR}/include")

# 创建 Dime 库的导入目标
if(NOT TARGET DIME::dime)
    add_library(DIME::dime UNKNOWN IMPORTED)

    set_target_properties(DIME::dime PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${DIME_INCLUDE_DIR}"
        INTERFACE_COMPILE_DEFINITIONS "DIME_DLL"
    )

    if(WIN32)
        set_target_properties(DIME::dime PROPERTIES
            IMPORTED_LOCATION_DEBUG   "${DIME_BASE_DIR}/libd/dime0d.lib"
            IMPORTED_LOCATION_RELEASE "${DIME_BASE_DIR}/lib/dime0.lib"
        )
    elseif(UNIX)
        set_target_properties(DIME::dime PROPERTIES
            IMPORTED_LOCATION "${DIME_BASE_DIR}/lib/libdime.so"
        )
    endif()
endif()

# 创建聚合接口目标 DIME::DIME
add_library(DIME::DIME INTERFACE IMPORTED)
target_link_libraries(DIME::DIME INTERFACE DIME::dime)
target_include_directories(DIME::DIME INTERFACE "${DIME_INCLUDE_DIR}")
