

if(WIN32)
    set(OpenMesh_ROOT "${TOOLS_DIR}/Win64/OpenMesh")
    set(OpenMesh_INCLUDE_DIR ${OpenMesh_ROOT}/include)
    
    # ========== Release 库列表==========
    set(OpenMesh_LIBS_RELEASE 
        OpenMeshCore 
        OpenMeshTools
    )
    
    # ========== Debug 库列表==========
    set(OpenMesh_LIBS_DEBUG 
        OpenMeshCored
        OpenMeshToolsd
    )
else()
    # Linux 配置
    set(OpenMesh_ROOT "${TOOLS_DIR}/Linux64/OpenMesh")
    set(OpenMesh_INCLUDE_DIR ${OpenMesh_ROOT}/include)
    set(OpenMesh_LIBS_RELEASE OpenMeshCore OpenMeshTools)
    set(OpenMesh_LIBS_DEBUG OpenMeshCore OpenMeshTools)  # Linux通常无d后缀
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(OpenMesh::OpenMesh_Debug INTERFACE IMPORTED)
        target_include_directories(OpenMesh::OpenMesh_Debug INTERFACE "${OpenMesh_INCLUDE_DIR}")
        target_link_directories(OpenMesh::OpenMesh_Debug INTERFACE "${OpenMesh_ROOT}/lib")
        target_link_libraries(OpenMesh::OpenMesh_Debug INTERFACE ${OpenMesh_LIBS_DEBUG})
        # ========== 添加编译定义 ==========
        target_compile_definitions(OpenMesh::OpenMesh_Debug INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
        
        # 创建 Release 目标
        add_library(OpenMesh::OpenMesh_Release INTERFACE IMPORTED)
        target_include_directories(OpenMesh::OpenMesh_Release INTERFACE "${OpenMesh_INCLUDE_DIR}")
        target_link_directories(OpenMesh::OpenMesh_Release INTERFACE "${OpenMesh_ROOT}/lib")
        target_link_libraries(OpenMesh::OpenMesh_Release INTERFACE ${OpenMesh_LIBS_RELEASE})
        # ========== 添加编译定义 ==========
        target_compile_definitions(OpenMesh::OpenMesh_Release INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
        
    else()
        # Linux多配置生成器支持
        add_library(OpenMesh::OpenMesh_Debug INTERFACE IMPORTED)
        target_include_directories(OpenMesh::OpenMesh_Debug INTERFACE "${OpenMesh_INCLUDE_DIR}")
        target_link_directories(OpenMesh::OpenMesh_Debug INTERFACE "${OpenMesh_ROOT}/lib")
        target_link_libraries(OpenMesh::OpenMesh_Debug INTERFACE ${OpenMesh_LIBS_DEBUG})
        
        add_library(OpenMesh::OpenMesh_Release INTERFACE IMPORTED)
        target_include_directories(OpenMesh::OpenMesh_Release INTERFACE "${OpenMesh_INCLUDE_DIR}")
        target_link_directories(OpenMesh::OpenMesh_Release INTERFACE "${OpenMesh_ROOT}/lib")
        target_link_libraries(OpenMesh::OpenMesh_Release INTERFACE ${OpenMesh_LIBS_RELEASE})
    endif()
    
    # 统一接口
    add_library(OpenMesh::OpenMesh INTERFACE IMPORTED)
    target_link_libraries(OpenMesh::OpenMesh INTERFACE
        $<$<CONFIG:Debug>:OpenMesh::OpenMesh_Debug>
        $<$<CONFIG:Release>:OpenMesh::OpenMesh_Release>
        $<$<CONFIG:MinSizeRel>:OpenMesh::OpenMesh_Release>
        $<$<CONFIG:RelWithDebInfo>:OpenMesh::OpenMesh_Release>
    )
    
# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(OpenMesh_LIB_DIR "${OpenMesh_ROOT}/lib")
            set(OpenMesh_LIBS ${OpenMesh_LIBS_DEBUG})
        else()
            set(OpenMesh_LIB_DIR "${OpenMesh_ROOT}/lib")
            set(OpenMesh_LIBS ${OpenMesh_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
        set(OpenMesh_LIB_DIR "${OpenMesh_ROOT}/lib")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(OpenMesh_LIBS ${OpenMesh_LIBS_DEBUG})
        else()
            set(OpenMesh_LIBS ${OpenMesh_LIBS_RELEASE})
        endif()
    endif()
    
    add_library(OpenMesh::OpenMesh INTERFACE IMPORTED)
    target_include_directories(OpenMesh::OpenMesh INTERFACE ${OpenMesh_INCLUDE_DIR})
    target_link_directories(OpenMesh::OpenMesh INTERFACE ${OpenMesh_LIB_DIR})
    target_link_libraries(OpenMesh::OpenMesh INTERFACE ${OpenMesh_LIBS})
    
    if(WIN32)
        target_compile_definitions(OpenMesh::OpenMesh INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
    endif()
endif()

message(STATUS "OpenMesh: Configuration complete")
message(STATUS "OpenMesh: Include: ${OpenMesh_INCLUDE_DIR}")
message(STATUS "OpenMesh: Library dir: ${OpenMesh_LIB_DIR}")
message(STATUS "OpenMesh: Libraries: ${OpenMesh_LIBS}")