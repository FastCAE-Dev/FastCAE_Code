# BoostConfig.cmake – Boost 库的 CMake 导入配置文件
# 检查 TOOLS_DIR 是否定义
if(NOT TOOLS_DIR)
    message(FATAL_ERROR "BoostConfig.cmake: TOOLS_DIR is not defined. Please set it in top-level CMakeLists.txt")
endif()

if(WIN32)
    set(Boost_ROOT "${TOOLS_DIR}/Win64/boost_1_79_0")
    set(Boost_INCLUDE_DIR "${Boost_ROOT}")

    # Boost 在 Windows 下为 header-only 自动链接，lib 目录用于自动链接
    # ========== Release 库列表 ==========
    set(Boost_LIBS_RELEASE)

    # ========== Debug 库列表 ==========
    set(Boost_LIBS_DEBUG)

else()
    # Linux 配置
    set(Boost_ROOT "${TOOLS_DIR}/Linux64/boost_1_79_0")
    set(Boost_INCLUDE_DIR "${Boost_ROOT}/include")

    set(Boost_LIBS_RELEASE)
    set(Boost_LIBS_DEBUG)
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(Boost::Boost_Debug INTERFACE IMPORTED)
        target_include_directories(Boost::Boost_Debug INTERFACE "${Boost_INCLUDE_DIR}")
        target_link_directories(Boost::Boost_Debug INTERFACE "${Boost_ROOT}/lib")
        if(Boost_LIBS_DEBUG)
            target_link_libraries(Boost::Boost_Debug INTERFACE ${Boost_LIBS_DEBUG})
        endif()

        # 创建 Release 目标
        add_library(Boost::Boost_Release INTERFACE IMPORTED)
        target_include_directories(Boost::Boost_Release INTERFACE "${Boost_INCLUDE_DIR}")
        target_link_directories(Boost::Boost_Release INTERFACE "${Boost_ROOT}/lib")
        if(Boost_LIBS_RELEASE)
            target_link_libraries(Boost::Boost_Release INTERFACE ${Boost_LIBS_RELEASE})
        endif()

    else()
        # Linux多配置生成器支持（Ninja Multi-Config等）
        add_library(Boost::Boost_Debug INTERFACE IMPORTED)
        target_include_directories(Boost::Boost_Debug INTERFACE "${Boost_INCLUDE_DIR}")
        target_link_directories(Boost::Boost_Debug INTERFACE "${Boost_ROOT}/lib")
        if(Boost_LIBS_DEBUG)
            target_link_libraries(Boost::Boost_Debug INTERFACE ${Boost_LIBS_DEBUG})
        endif()

        add_library(Boost::Boost_Release INTERFACE IMPORTED)
        target_include_directories(Boost::Boost_Release INTERFACE "${Boost_INCLUDE_DIR}")
        target_link_directories(Boost::Boost_Release INTERFACE "${Boost_ROOT}/lib")
        if(Boost_LIBS_RELEASE)
            target_link_libraries(Boost::Boost_Release INTERFACE ${Boost_LIBS_RELEASE})
        endif()
    endif()

    # 统一接口
    add_library(Boost::Boost INTERFACE IMPORTED)
    target_link_libraries(Boost::Boost INTERFACE
        $<$<CONFIG:Debug>:Boost::Boost_Debug>
        $<$<CONFIG:Release>:Boost::Boost_Release>
        $<$<CONFIG:MinSizeRel>:Boost::Boost_Release>
        $<$<CONFIG:RelWithDebInfo>:Boost::Boost_Release>
    )

# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        set(Boost_LIB_DIR "${Boost_ROOT}/lib")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Boost_LIBS ${Boost_LIBS_DEBUG})
        else()
            set(Boost_LIBS ${Boost_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
        set(Boost_LIB_DIR "${Boost_ROOT}/lib")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Boost_LIBS ${Boost_LIBS_DEBUG})
        else()
            set(Boost_LIBS ${Boost_LIBS_RELEASE})
        endif()
    endif()

    add_library(Boost::Boost INTERFACE IMPORTED)
    target_include_directories(Boost::Boost INTERFACE ${Boost_INCLUDE_DIR})
    target_link_directories(Boost::Boost INTERFACE ${Boost_LIB_DIR})
    if(Boost_LIBS)
        target_link_libraries(Boost::Boost INTERFACE ${Boost_LIBS})
    endif()
endif()

message(STATUS "Boost: Configuration complete")
message(STATUS "Boost: Include: ${Boost_INCLUDE_DIR}")
message(STATUS "Boost: Library dir: ${Boost_LIB_DIR}")
message(STATUS "Boost: Libraries: ${Boost_LIBS}")
