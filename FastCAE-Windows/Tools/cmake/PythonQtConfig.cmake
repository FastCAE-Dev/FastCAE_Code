if(WIN32)
    set(PythonQt_ROOT "${TOOLS_DIR}/Win64/PythonQt")
    set(PythonQt_INCLUDE_DIR ${PythonQt_ROOT}/include)
    set(PythonQt_LIBRARY_DIR ${PythonQt_ROOT}/lib)

    # ========== Release 库列表==========
    set(PythonQt_LIBS_RELEASE
        PythonQt-Qt5-Python3.7
        PythonQt_QtAll-Qt5-Python3.7
    )

    # ========== Debug 库列表==========
    set(PythonQt_LIBS_DEBUG
        PythonQt-Qt5-Python3.7_d
        PythonQt_QtAll-Qt5-Python3.7_d
    )
else()
    # Linux 配置
    set(PythonQt_ROOT "${TOOLS_DIR}/Linux64/PythonQt")
    set(PythonQt_INCLUDE_DIR ${PythonQt_ROOT}/include)
    set(PythonQt_LIBRARY_DIR ${PythonQt_ROOT}/lib)
    set(PythonQt_LIBS_RELEASE PythonQt-Qt5-Python3.7 PythonQt_QtAll-Qt5-Python3.7)
    set(PythonQt_LIBS_DEBUG PythonQt-Qt5-Python3.7 PythonQt_QtAll-Qt5-Python3.7)
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(PythonQt::PythonQt_Debug INTERFACE IMPORTED)
        target_include_directories(PythonQt::PythonQt_Debug INTERFACE "${PythonQt_INCLUDE_DIR}")
        target_link_directories(PythonQt::PythonQt_Debug INTERFACE "${PythonQt_ROOT}/libd")
        target_link_libraries(PythonQt::PythonQt_Debug INTERFACE ${PythonQt_LIBS_DEBUG})

        # 创建 Release 目标
        add_library(PythonQt::PythonQt_Release INTERFACE IMPORTED)
        target_include_directories(PythonQt::PythonQt_Release INTERFACE "${PythonQt_INCLUDE_DIR}")
        target_link_directories(PythonQt::PythonQt_Release INTERFACE "${PythonQt_ROOT}/lib")
        target_link_libraries(PythonQt::PythonQt_Release INTERFACE ${PythonQt_LIBS_RELEASE})

    else()
        # Linux多配置生成器支持
        add_library(PythonQt::PythonQt_Debug INTERFACE IMPORTED)
        target_include_directories(PythonQt::PythonQt_Debug INTERFACE "${PythonQt_INCLUDE_DIR}")
        target_link_directories(PythonQt::PythonQt_Debug INTERFACE "${PythonQt_LIBRARY_DIR}")
        target_link_libraries(PythonQt::PythonQt_Debug INTERFACE ${PythonQt_LIBS_DEBUG})

        add_library(PythonQt::PythonQt_Release INTERFACE IMPORTED)
        target_include_directories(PythonQt::PythonQt_Release INTERFACE "${PythonQt_INCLUDE_DIR}")
        target_link_directories(PythonQt::PythonQt_Release INTERFACE "${PythonQt_LIBRARY_DIR}")
        target_link_libraries(PythonQt::PythonQt_Release INTERFACE ${PythonQt_LIBS_RELEASE})
    endif()

    # 统一接口
    add_library(PythonQt::PythonQt INTERFACE IMPORTED)
    target_link_libraries(PythonQt::PythonQt INTERFACE
        $<$<CONFIG:Debug>:PythonQt::PythonQt_Debug>
        $<$<CONFIG:Release>:PythonQt::PythonQt_Release>
        $<$<CONFIG:MinSizeRel>:PythonQt::PythonQt_Release>
        $<$<CONFIG:RelWithDebInfo>:PythonQt::PythonQt_Release>
    )

# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(PythonQt_LIB_DIR "${PythonQt_ROOT}/libd")
            set(PythonQt_LIBS ${PythonQt_LIBS_DEBUG})
        else()
            set(PythonQt_LIB_DIR "${PythonQt_ROOT}/lib")
            set(PythonQt_LIBS ${PythonQt_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
        set(PythonQt_LIB_DIR "${PythonQt_LIBRARY_DIR}")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(PythonQt_LIBS ${PythonQt_LIBS_DEBUG})
        else()
            set(PythonQt_LIBS ${PythonQt_LIBS_RELEASE})
        endif()
    endif()

    add_library(PythonQt::PythonQt INTERFACE IMPORTED)
    target_include_directories(PythonQt::PythonQt INTERFACE ${PythonQt_INCLUDE_DIR})
    target_link_directories(PythonQt::PythonQt INTERFACE ${PythonQt_LIB_DIR})
    target_link_libraries(PythonQt::PythonQt INTERFACE ${PythonQt_LIBS})
endif()

message(STATUS "PythonQt: Configuration complete")
message(STATUS "PythonQt: Include: ${PythonQt_INCLUDE_DIR}")
message(STATUS "PythonQt: Library dir: ${PythonQt_LIB_DIR}")
message(STATUS "PythonQt: Libraries: ${PythonQt_LIBS}")
