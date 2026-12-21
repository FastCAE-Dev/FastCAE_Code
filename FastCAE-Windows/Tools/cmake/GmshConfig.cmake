

if(WIN32)
    set(Gmsh_ROOT "${TOOLS_DIR}/Win64/gmsh")
    set(Gmsh_INCLUDE_DIR ${Gmsh_ROOT}/include)
    
    # ========== Release 库列表==========
    set(Gmsh_LIBS_RELEASE 
        gmsh
    )
    
    # ========== Debug 库列表==========
    set(Gmsh_LIBS_DEBUG 
        gmsh
    )

else()
    # Linux 配置
    set(Gmsh_ROOT "${TOOLS_DIR}/Linux64/gmsh")
    set(Gmsh_INCLUDE_DIR ${Gmsh_ROOT}/include)
    
    set(Gmsh_LIBS_RELEASE 
        gmsh
    )
    set(Gmsh_LIBS_DEBUG 
        gmsh
    )
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(Gmsh::Gmsh_Debug INTERFACE IMPORTED)
        target_include_directories(Gmsh::Gmsh_Debug INTERFACE "${Gmsh_INCLUDE_DIR}")
        target_link_directories(Gmsh::Gmsh_Debug INTERFACE "${Gmsh_ROOT}/lib")
        target_link_libraries(Gmsh::Gmsh_Debug INTERFACE ${Gmsh_LIBS_DEBUG})
        
        # 创建 Release 目标
        add_library(Gmsh::Gmsh_Release INTERFACE IMPORTED)
        target_include_directories(Gmsh::Gmsh_Release INTERFACE "${Gmsh_INCLUDE_DIR}")
        target_link_directories(Gmsh::Gmsh_Release INTERFACE "${Gmsh_ROOT}/lib")
        target_link_libraries(Gmsh::Gmsh_Release INTERFACE ${Gmsh_LIBS_RELEASE})
        
    else()
        # Linux多配置生成器支持（Ninja Multi-Config等）
        add_library(Gmsh::Gmsh_Debug INTERFACE IMPORTED)
        target_include_directories(Gmsh::Gmsh_Debug INTERFACE "${Gmsh_INCLUDE_DIR}")
        target_link_directories(Gmsh::Gmsh_Debug INTERFACE "${Gmsh_ROOT}/lib")
        target_link_libraries(Gmsh::Gmsh_Debug INTERFACE ${Gmsh_LIBS_DEBUG})
        
        add_library(Gmsh::Gmsh_Release INTERFACE IMPORTED)
        target_include_directories(Gmsh::Gmsh_Release INTERFACE "${Gmsh_INCLUDE_DIR}")
        target_link_directories(Gmsh::Gmsh_Release INTERFACE "${Gmsh_ROOT}/lib")
        target_link_libraries(Gmsh::Gmsh_Release INTERFACE ${Gmsh_LIBS_RELEASE})
    endif()
    
    # 统一接口
    add_library(Gmsh::Gmsh INTERFACE IMPORTED)
    target_link_libraries(Gmsh::Gmsh INTERFACE
        $<$<CONFIG:Debug>:Gmsh::Gmsh_Debug>
        $<$<CONFIG:Release>:Gmsh::Gmsh_Release>
        $<$<CONFIG:MinSizeRel>:Gmsh::Gmsh_Release>
        $<$<CONFIG:RelWithDebInfo>:Gmsh::Gmsh_Release>
    )
    
# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Gmsh_LIB_DIR "${Gmsh_ROOT}/lib")
            set(Gmsh_LIBS ${Gmsh_LIBS_DEBUG})
        else()
            set(Gmsh_LIB_DIR "${Gmsh_ROOT}/lib")
            set(Gmsh_LIBS ${Gmsh_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
        set(Gmsh_LIB_DIR "${Gmsh_ROOT}/lib")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Gmsh_LIBS ${Gmsh_LIBS_DEBUG})
        else()
            set(Gmsh_LIBS ${Gmsh_LIBS_RELEASE})
        endif()
    endif()
    
    add_library(Gmsh::Gmsh INTERFACE IMPORTED)
    target_include_directories(Gmsh::Gmsh INTERFACE ${Gmsh_INCLUDE_DIR})
    target_link_directories(Gmsh::Gmsh INTERFACE ${Gmsh_LIB_DIR})
    target_link_libraries(Gmsh::Gmsh INTERFACE ${Gmsh_LIBS})
endif()

message(STATUS "Gmsh: Configuration complete")
message(STATUS "Gmsh: Include: ${Gmsh_INCLUDE_DIR}")
message(STATUS "Gmsh: Library dir: ${Gmsh_LIB_DIR}")
message(STATUS "Gmsh: Libraries: ${Gmsh_LIBS}")