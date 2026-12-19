function(myerp_add_module TARGET_NAME EXPORT_MACRO)
    cmake_parse_arguments(ARG "" "" "SOURCES;HEADERS;DEPS;SYSLIBS" ${ARGN})
    add_library(${TARGET_NAME} SHARED ${ARG_SOURCES} ${ARG_HEADERS})
    target_include_directories(${TARGET_NAME}
        PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    target_compile_definitions(${TARGET_NAME} PRIVATE ${EXPORT_MACRO}_EXPORTS)
    if(ARG_DEPS)
        target_link_libraries(${TARGET_NAME} PUBLIC ${ARG_DEPS})
    endif()
    if(ARG_SYSLIBS)
        target_link_libraries(${TARGET_NAME} PUBLIC ${ARG_SYSLIBS})
    endif()
    set_target_properties(${TARGET_NAME} PROPERTIES
        OUTPUT_NAME "${TARGET_NAME}"
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
    )
endfunction()
