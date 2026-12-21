
if(WIN32)
    set(OpenVolumeMesh_ROOT "${TOOLS_DIR}/Win64/OpenVolumeMesh")
    set(OpenVolumeMesh_INCLUDE_DIR ${OpenVolumeMesh_ROOT}/include)
    
    # ========== Release 库列表==========
    set(OpenVolumeMesh_LIBS_RELEASE 
        OpenVolumeMesh
    )
    
    # ========== Debug 库列表==========
    set(OpenVolumeMesh_LIBS_DEBUG 
        OpenVolumeMeshd
    )
    
else()
    # Linux 配置
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(OpenVolumeMesh::OpenVolumeMesh_Debug INTERFACE IMPORTED)
        target_include_directories(OpenVolumeMesh::OpenVolumeMesh_Debug INTERFACE "${OpenVolumeMesh_INCLUDE_DIR}")
        target_link_directories(OpenVolumeMesh::OpenVolumeMesh_Debug INTERFACE "${OpenVolumeMesh_ROOT}/libd")
        target_link_libraries(OpenVolumeMesh::OpenVolumeMesh_Debug INTERFACE ${OpenVolumeMesh_LIBS_DEBUG})
        # ========== 添加编译定义 ==========
        target_compile_definitions(OpenVolumeMesh::OpenVolumeMesh_Debug INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
        
        # 创建 Release 目标
        add_library(OpenVolumeMesh::OpenVolumeMesh_Release INTERFACE IMPORTED)
        target_include_directories(OpenVolumeMesh::OpenVolumeMesh_Release INTERFACE "${OpenVolumeMesh_INCLUDE_DIR}")
        target_link_directories(OpenVolumeMesh::OpenVolumeMesh_Release INTERFACE "${OpenVolumeMesh_ROOT}/lib")
        target_link_libraries(OpenVolumeMesh::OpenVolumeMesh_Release INTERFACE ${OpenVolumeMesh_LIBS_RELEASE})
        # ========== 添加编译定义 ==========
        target_compile_definitions(OpenVolumeMesh::OpenVolumeMesh_Release INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
    else()
        # Linux多配置生成器支持（Ninja Multi-Config等）
    endif()
    
    # 统一接口
    add_library(OpenVolumeMesh::OpenVolumeMesh INTERFACE IMPORTED)
    target_link_libraries(OpenVolumeMesh::OpenVolumeMesh INTERFACE
        $<$<CONFIG:Debug>:OpenVolumeMesh::OpenVolumeMesh_Debug>
        $<$<CONFIG:Release>:OpenVolumeMesh::OpenVolumeMesh_Release>
        $<$<CONFIG:MinSizeRel>:OpenVolumeMesh::OpenVolumeMesh_Release>
        $<$<CONFIG:RelWithDebInfo>:OpenVolumeMesh::OpenVolumeMesh_Release>
    )
    
# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(OpenVolumeMesh_LIB_DIR "${OpenVolumeMesh_ROOT}/lib")
            set(OpenVolumeMesh_LIBS ${OpenVolumeMesh_LIBS_DEBUG})
        else()
            set(OpenVolumeMesh_LIB_DIR "${OpenVolumeMesh_ROOT}/lib")
            set(OpenVolumeMesh_LIBS ${OpenVolumeMesh_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
    endif()
    
    add_library(OpenVolumeMesh::OpenVolumeMesh INTERFACE IMPORTED)
    target_include_directories(OpenVolumeMesh::OpenVolumeMesh INTERFACE ${OpenVolumeMesh_INCLUDE_DIR})
    target_link_directories(OpenVolumeMesh::OpenVolumeMesh INTERFACE ${OpenVolumeMesh_LIB_DIR})
    target_link_libraries(OpenVolumeMesh::OpenVolumeMesh INTERFACE ${OpenVolumeMesh_LIBS})
endif()

message(STATUS "OpenVolumeMesh: Configuration complete")
message(STATUS "OpenVolumeMesh: Include: ${OpenVolumeMesh_INCLUDE_DIR}")
message(STATUS "OpenVolumeMesh: Library dir: ${OpenVolumeMesh_LIB_DIR}")
message(STATUS "OpenVolumeMesh: Libraries: ${OpenVolumeMesh_LIBS}")