# SogouWorkflowConfig.cmake – SogouWorkflow 库的 CMake 导入配置文件

# 检查 TOOLS_DIR 是否定义
if(NOT TOOLS_DIR)
    message(FATAL_ERROR "SogouWorkflowConfig.cmake: TOOLS_DIR is not defined. Please set it in top-level CMakeLists.txt")
endif()

# 平台判断
if(WIN32)
    set(SOGOUWORKFLOW_BASE_DIR "${TOOLS_DIR}/Win64/SogouWorkflow")
    set(OPENSSL_BASE_DIR "${TOOLS_DIR}/Win64/OpenSSL-Win64")
    set(SOGOUWORKFLOW_INCLUDE_DIR "${SOGOUWORKFLOW_BASE_DIR}/include")
    set(OPENSSL_INCLUDE_DIR "${OPENSSL_BASE_DIR}/include")

    # Windows 下的 OpenSSL 导入目标
    if(NOT TARGET OpenSSL::OpenSSL)
        add_library(OpenSSL::OpenSSL UNKNOWN IMPORTED)
        set_target_properties(OpenSSL::OpenSSL PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${OPENSSL_INCLUDE_DIR}"
            IMPORTED_LOCATION_DEBUG   "${OPENSSL_BASE_DIR}/lib/VC/x64/MTd/libssl_static.lib"
            IMPORTED_LOCATION_RELEASE "${OPENSSL_BASE_DIR}/lib/VC/x64/MTd/libssl_static.lib"
        )
    endif()
    if(NOT TARGET OpenSSL::Crypto)
        add_library(OpenSSL::Crypto UNKNOWN IMPORTED)
        set_target_properties(OpenSSL::Crypto PROPERTIES
            IMPORTED_LOCATION_DEBUG   "${OPENSSL_BASE_DIR}/lib/VC/x64/MTd/libcrypto_static.lib"
            IMPORTED_LOCATION_RELEASE "${OPENSSL_BASE_DIR}/lib/VC/x64/MTd/libcrypto_static.lib"
        )
    endif()

    # SogouWorkflow 导入目标 (Windows)
    if(NOT TARGET SogouWorkflow::SogouWorkflow)
        add_library(SogouWorkflow::SogouWorkflow UNKNOWN IMPORTED)
        set_target_properties(SogouWorkflow::SogouWorkflow PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${SOGOUWORKFLOW_INCLUDE_DIR};${OPENSSL_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES "OpenSSL::OpenSSL;OpenSSL::Crypto;Ws2_32;Crypt32;Mswsock"
            IMPORTED_LOCATION_DEBUG   "${SOGOUWORKFLOW_BASE_DIR}/libd/workflow.lib"
            IMPORTED_LOCATION_RELEASE "${SOGOUWORKFLOW_BASE_DIR}/lib/workflow.lib"
        )
    endif()

elseif(UNIX)
    # ========== Linux 部分 ==========
    # 设置 workflow 库路径
    set(SOGOUWORKFLOW_BASE_DIR "${TOOLS_DIR}/Linux64/SogouWorkflow")
    set(SOGOUWORKFLOW_INCLUDE_DIR "${SOGOUWORKFLOW_BASE_DIR}/include")
    set(SOGOUWORKFLOW_LIBRARY "${SOGOUWORKFLOW_BASE_DIR}/lib/libworkflow.so")

    # qwt 库路径
    set(QWT_BASE_DIR "${TOOLS_DIR}/Linux64/qwt")
    set(QWT_INCLUDE_DIR "${QWT_BASE_DIR}/include")
    set(QWT_LIBRARY "${QWT_BASE_DIR}/lib/libqwt.so")

    # 使用 find_package 获取系统 OpenSSL（提供 OpenSSL::SSL 和 OpenSSL::Crypto）
    find_package(OpenSSL REQUIRED)

    # 创建 qwt::qwt 目标（如果不存在）
    if(NOT TARGET qwt::qwt)
        add_library(qwt::qwt UNKNOWN IMPORTED)
        set_target_properties(qwt::qwt PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${QWT_INCLUDE_DIR}"
            IMPORTED_LOCATION "${QWT_LIBRARY}"
        )
    endif()

    # 创建 SogouWorkflow::SogouWorkflow 目标
    if(NOT TARGET SogouWorkflow::SogouWorkflow)
        add_library(SogouWorkflow::SogouWorkflow UNKNOWN IMPORTED)
        set_target_properties(SogouWorkflow::SogouWorkflow PROPERTIES
            INTERFACE_INCLUDE_DIRECTORIES "${SOGOUWORKFLOW_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES "pthread;OpenSSL::SSL;OpenSSL::Crypto"
            IMPORTED_LOCATION "${SOGOUWORKFLOW_LIBRARY}"
        )
    endif()
else()
    message(FATAL_ERROR "SogouWorkflowConfig.cmake: Unsupported platform")
endif()
