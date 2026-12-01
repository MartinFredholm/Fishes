cmake_minimum_required(VERSION 3.24...4.5)
project(RaylibSaver C)

if(NOT RAYLIB_SOURCE_DIR)
    message(FATAL_ERROR "Set RAYLIB_SOURCE_DIR to the pinned raylib source")
endif()

set(pinned ${RAYLIB_SOURCE_DIR}/src)
set(patched ${CMAKE_BINARY_DIR}/src)

file(REMOVE_RECURSE ${patched})
file(COPY ${pinned}/ DESTINATION ${patched})
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/rcore_saver.c
     DESTINATION ${patched}/platforms)

set(platform_anchor "#elif defined(PLATFORM_MEMORY)\n    #include \"platforms/rcore_memory.c\"")
file(READ ${patched}/rcore.c rcore)
string(FIND "${rcore}" "${platform_anchor}" first_anchor)
string(FIND "${rcore}" "${platform_anchor}" last_anchor REVERSE)
if(first_anchor EQUAL -1 OR NOT first_anchor EQUAL last_anchor)
    message(FATAL_ERROR "rcore.c must hold exactly one '${platform_anchor}' to add the saver platform before")
endif()
string(REPLACE "${platform_anchor}"
    "#elif defined(PLATFORM_SAVER)\n    #include \"platforms/rcore_saver.c\"\n${platform_anchor}"
    rcore "${rcore}")
file(WRITE ${patched}/rcore.c "${rcore}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${pinned}/rcore.c ${CMAKE_CURRENT_SOURCE_DIR}/rcore_saver.c)

add_library(raylib STATIC
    ${patched}/rcore.c ${patched}/rshapes.c ${patched}/rtext.c
    ${patched}/rtextures.c)
target_compile_definitions(raylib PRIVATE
    PLATFORM_SAVER GRAPHICS_API_OPENGL_33
    SUPPORT_MODULE_RAUDIO=0 SUPPORT_MODULE_RMODELS=0
    GL_SILENCE_DEPRECATION)
target_include_directories(raylib PRIVATE ${patched})
target_compile_options(raylib PRIVATE -w)

install(TARGETS raylib ARCHIVE DESTINATION lib)
install(FILES ${patched}/raylib.h ${patched}/raymath.h ${patched}/rlgl.h
        DESTINATION include)
