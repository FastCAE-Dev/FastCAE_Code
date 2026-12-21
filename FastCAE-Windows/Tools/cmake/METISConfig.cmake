# METISConfig.cmake – METIS 库的 CMake 导入配置文件

if(WIN32)
    set(METIS_BASE_DIR "${TOOLS_DIR}/Win64/metis")
elseif(UNIX)
    set(METIS_BASE_DIR "${TOOLS_DIR}/Linux64/metis")
else()
    message(FATAL_ERROR "METISConfig.cmake: Unsupported platform")
endif()

set(METIS_INCLUDE_DIR "${METIS_BASE_DIR}/include")

if(NOT TARGET METIS::METIS)
    add_library(METIS::METIS UNKNOWN IMPORTED)

    set_target_properties(METIS::METIS PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${METIS_INCLUDE_DIR}"
    )

    if(WIN32)
        set_target_properties(METIS::METIS PROPERTIES
            IMPORTED_LOCATION_DEBUG   "${METIS_BASE_DIR}/lib_d/metis.lib"
            IMPORTED_LOCATION_RELEASE "${METIS_BASE_DIR}/lib/metis.lib"
            IMPORTED_IMPLIB_DEBUG     "${METIS_BASE_DIR}/lib_d/metis.lib"
            IMPORTED_IMPLIB_RELEASE   "${METIS_BASE_DIR}/lib/metis.lib"
        )
    elseif(UNIX)
        set_target_properties(METIS::METIS PROPERTIES
            IMPORTED_LOCATION "${METIS_BASE_DIR}/lib/libmetis.so"
        )
    endif()
endif()
