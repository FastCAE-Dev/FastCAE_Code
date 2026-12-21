# MPIConfig.cmake – MPI 库的 CMake 导入配置文件
# 检查 TOOLS_DIR 是否定义
if(NOT TOOLS_DIR)
    message(FATAL_ERROR "MPIConfig.cmake: TOOLS_DIR is not defined. Please set it in top-level CMakeLists.txt")
endif()

if(WIN32)
    set(MPI_ROOT "${TOOLS_DIR}/Win64/MPI")
    set(MPI_INCLUDE_DIR "${MPI_ROOT}/Include")

    # ========== Release 库列表 ==========
    set(MPI_LIBS_RELEASE
        msmpi
    )

    # ========== Debug 库列表 ==========
    set(MPI_LIBS_DEBUG
        msmpi
    )

else()
    # Linux 配置
    set(MPI_ROOT "${TOOLS_DIR}/Linux64/MPI")
    set(MPI_INCLUDE_DIR "${MPI_ROOT}/include")

    set(MPI_LIBS_RELEASE
        mpi
    )
    set(MPI_LIBS_DEBUG
        mpi
    )
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(MPI::MPI_Debug INTERFACE IMPORTED)
        target_include_directories(MPI::MPI_Debug INTERFACE "${MPI_INCLUDE_DIR}")
        target_link_directories(MPI::MPI_Debug INTERFACE "${MPI_ROOT}/Lib/x64")
        target_link_libraries(MPI::MPI_Debug INTERFACE ${MPI_LIBS_DEBUG})

        # 创建 Release 目标
        add_library(MPI::MPI_Release INTERFACE IMPORTED)
        target_include_directories(MPI::MPI_Release INTERFACE "${MPI_INCLUDE_DIR}")
        target_link_directories(MPI::MPI_Release INTERFACE "${MPI_ROOT}/Lib/x64")
        target_link_libraries(MPI::MPI_Release INTERFACE ${MPI_LIBS_RELEASE})

    else()
        # Linux多配置生成器支持（Ninja Multi-Config等）
        add_library(MPI::MPI_Debug INTERFACE IMPORTED)
        target_include_directories(MPI::MPI_Debug INTERFACE "${MPI_INCLUDE_DIR}")
        target_link_directories(MPI::MPI_Debug INTERFACE "${MPI_ROOT}/lib")
        target_link_libraries(MPI::MPI_Debug INTERFACE ${MPI_LIBS_DEBUG})

        add_library(MPI::MPI_Release INTERFACE IMPORTED)
        target_include_directories(MPI::MPI_Release INTERFACE "${MPI_INCLUDE_DIR}")
        target_link_directories(MPI::MPI_Release INTERFACE "${MPI_ROOT}/lib")
        target_link_libraries(MPI::MPI_Release INTERFACE ${MPI_LIBS_RELEASE})
    endif()

    # 统一接口
    add_library(MPI::MPI INTERFACE IMPORTED)
    target_link_libraries(MPI::MPI INTERFACE
        $<$<CONFIG:Debug>:MPI::MPI_Debug>
        $<$<CONFIG:Release>:MPI::MPI_Release>
        $<$<CONFIG:MinSizeRel>:MPI::MPI_Release>
        $<$<CONFIG:RelWithDebInfo>:MPI::MPI_Release>
    )

# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(MPI_LIB_DIR "${MPI_ROOT}/Lib/x64")
            set(MPI_LIBS ${MPI_LIBS_DEBUG})
        else()
            set(MPI_LIB_DIR "${MPI_ROOT}/Lib/x64")
            set(MPI_LIBS ${MPI_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
        set(MPI_LIB_DIR "${MPI_ROOT}/lib")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(MPI_LIBS ${MPI_LIBS_DEBUG})
        else()
            set(MPI_LIBS ${MPI_LIBS_RELEASE})
        endif()
    endif()

    add_library(MPI::MPI INTERFACE IMPORTED)
    target_include_directories(MPI::MPI INTERFACE ${MPI_INCLUDE_DIR})
    target_link_directories(MPI::MPI INTERFACE ${MPI_LIB_DIR})
    target_link_libraries(MPI::MPI INTERFACE ${MPI_LIBS})
endif()

message(STATUS "MPI: Configuration complete")
message(STATUS "MPI: Include: ${MPI_INCLUDE_DIR}")
message(STATUS "MPI: Library dir: ${MPI_LIB_DIR}")
message(STATUS "MPI: Libraries: ${MPI_LIBS}")
