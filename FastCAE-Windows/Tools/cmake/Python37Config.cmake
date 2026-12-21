if(WIN32)
    set(Python37_ROOT "${TOOLS_DIR}/Win64/Python37")
    set(Python37_INCLUDE_DIR ${Python37_ROOT}/include)
    set(Python37_LIBRARY_DIR ${Python37_ROOT}/libs)

    # ========== Release 库列表==========
    set(Python37_LIBS_RELEASE
        python37
    )

    # ========== Debug 库列表==========
    set(Python37_LIBS_DEBUG
        python37
    )
else()
    # Linux 配置
    set(Python37_ROOT "${TOOLS_DIR}/Linux64/Python37")
    set(Python37_INCLUDE_DIR ${Python37_ROOT}/include)
    set(Python37_LIBRARY_DIR ${Python37_ROOT}/lib)
    set(Python37_LIBS_RELEASE python3.7)
    set(Python37_LIBS_DEBUG python3.7)
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(Python37::Python37_Debug INTERFACE IMPORTED)
        target_include_directories(Python37::Python37_Debug INTERFACE "${Python37_INCLUDE_DIR}")
        target_link_directories(Python37::Python37_Debug INTERFACE "${Python37_LIBRARY_DIR}")
        target_link_libraries(Python37::Python37_Debug INTERFACE ${Python37_LIBS_DEBUG})

        # 创建 Release 目标
        add_library(Python37::Python37_Release INTERFACE IMPORTED)
        target_include_directories(Python37::Python37_Release INTERFACE "${Python37_INCLUDE_DIR}")
        target_link_directories(Python37::Python37_Release INTERFACE "${Python37_LIBRARY_DIR}")
        target_link_libraries(Python37::Python37_Release INTERFACE ${Python37_LIBS_RELEASE})

    else()
        # Linux多配置生成器支持
        add_library(Python37::Python37_Debug INTERFACE IMPORTED)
        target_include_directories(Python37::Python37_Debug INTERFACE "${Python37_INCLUDE_DIR}")
        target_link_directories(Python37::Python37_Debug INTERFACE "${Python37_LIBRARY_DIR}")
        target_link_libraries(Python37::Python37_Debug INTERFACE ${Python37_LIBS_DEBUG})

        add_library(Python37::Python37_Release INTERFACE IMPORTED)
        target_include_directories(Python37::Python37_Release INTERFACE "${Python37_INCLUDE_DIR}")
        target_link_directories(Python37::Python37_Release INTERFACE "${Python37_LIBRARY_DIR}")
        target_link_libraries(Python37::Python37_Release INTERFACE ${Python37_LIBS_RELEASE})
    endif()

    # 统一接口
    add_library(Python37::Python37 INTERFACE IMPORTED)
    target_link_libraries(Python37::Python37 INTERFACE
        $<$<CONFIG:Debug>:Python37::Python37_Debug>
        $<$<CONFIG:Release>:Python37::Python37_Release>
        $<$<CONFIG:MinSizeRel>:Python37::Python37_Release>
        $<$<CONFIG:RelWithDebInfo>:Python37::Python37_Release>
    )

# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Python37_LIB_DIR "${Python37_LIBRARY_DIR}")
            set(Python37_LIBS ${Python37_LIBS_DEBUG})
        else()
            set(Python37_LIB_DIR "${Python37_LIBRARY_DIR}")
            set(Python37_LIBS ${Python37_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
        set(Python37_LIB_DIR "${Python37_LIBRARY_DIR}")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Python37_LIBS ${Python37_LIBS_DEBUG})
        else()
            set(Python37_LIBS ${Python37_LIBS_RELEASE})
        endif()
    endif()

    add_library(Python37::Python37 INTERFACE IMPORTED)
    target_include_directories(Python37::Python37 INTERFACE ${Python37_INCLUDE_DIR})
    target_link_directories(Python37::Python37 INTERFACE ${Python37_LIB_DIR})
    target_link_libraries(Python37::Python37 INTERFACE ${Python37_LIBS})
endif()

message(STATUS "Python37: Configuration complete")
message(STATUS "Python37: Include: ${Python37_INCLUDE_DIR}")
message(STATUS "Python37: Library dir: ${Python37_LIB_DIR}")
message(STATUS "Python37: Libraries: ${Python37_LIBS}")
