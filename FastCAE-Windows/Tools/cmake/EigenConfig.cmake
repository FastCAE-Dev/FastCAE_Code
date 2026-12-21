

if(WIN32)
    set(Eigen_ROOT "${TOOLS_DIR}/Win64/Eigen")
    set(Eigen_INCLUDE_DIR ${Eigen_ROOT}/include)
    
    # ========== Release 库列表==========
    set(Eigen_LIBS_RELEASE )
    
    # ========== Debug 库列表==========
    set(Eigen_LIBS_DEBUG )
    
else()
    # Linux 配置
endif()

# ========== 多配置生成器（Visual Studio, Ninja Multi-Config）==========
if(CMAKE_CONFIGURATION_TYPES)
    if(WIN32)
        # 创建 Debug 目标
        add_library(Eigen::Eigen_Debug INTERFACE IMPORTED)
        target_include_directories(Eigen::Eigen_Debug INTERFACE "${Eigen_INCLUDE_DIR}")
        target_link_directories(Eigen::Eigen_Debug INTERFACE "${Eigen_ROOT}/lib")
        target_link_libraries(Eigen::Eigen_Debug INTERFACE ${Eigen_LIBS_DEBUG})
        # ========== 添加编译定义 ==========
        target_compile_definitions(Eigen::Eigen_Debug INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
        
        # 创建 Release 目标
        add_library(Eigen::Eigen_Release INTERFACE IMPORTED)
        target_include_directories(Eigen::Eigen_Release INTERFACE "${Eigen_INCLUDE_DIR}")
        target_link_directories(Eigen::Eigen_Release INTERFACE "${Eigen_ROOT}/lib")
        target_link_libraries(Eigen::Eigen_Release INTERFACE ${Eigen_LIBS_RELEASE})
                # ========== 添加编译定义 ==========
        target_compile_definitions(Eigen::Eigen_Release INTERFACE 
            H5_BUILT_AS_DYNAMIC_LIB
            _USE_MATH_DEFINES
            NOMINMAX
        )
        
    else()
        # Linux多配置生成器支持（Ninja Multi-Config等）
    endif()
    
    # 统一接口
    add_library(Eigen::Eigen INTERFACE IMPORTED)
    target_link_libraries(Eigen::Eigen INTERFACE
        $<$<CONFIG:Debug>:Eigen::Eigen_Debug>
        $<$<CONFIG:Release>:Eigen::Eigen_Release>
        $<$<CONFIG:MinSizeRel>:Eigen::Eigen_Release>
        $<$<CONFIG:RelWithDebInfo>:Eigen::Eigen_Release>
    )
    
# ========== 单配置生成器（Ninja, Make）==========
else()
    if(WIN32)
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            set(Eigen_LIB_DIR "${Eigen_ROOT}/lib")
            set(Eigen_LIBS ${Eigen_LIBS_DEBUG})
        else()
            set(Eigen_LIB_DIR "${Eigen_ROOT}/lib")
            set(Eigen_LIBS ${Eigen_LIBS_RELEASE})
        endif()
    else()
        # Linux单配置生成器
    endif()
    
    add_library(Eigen::Eigen INTERFACE IMPORTED)
    target_include_directories(Eigen::Eigen INTERFACE ${Eigen_INCLUDE_DIR})
    target_link_directories(Eigen::Eigen INTERFACE ${Eigen_LIB_DIR})
    target_link_libraries(Eigen::Eigen INTERFACE ${Eigen_LIBS})
endif()

message(STATUS "Eigen: Configuration complete")
message(STATUS "Eigen: Include: ${Eigen_INCLUDE_DIR}")
message(STATUS "Eigen: Library dir: ${Eigen_LIB_DIR}")
message(STATUS "Eigen: Libraries: ${Eigen_LIBS}")