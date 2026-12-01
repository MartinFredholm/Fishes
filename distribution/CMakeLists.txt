cmake_minimum_required(VERSION 3.24...4.5)
project(FishesDistribution NONE)

include(ExternalProject)

get_filename_component(FISHES_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/.. REALPATH)
file(STRINGS ${FISHES_SOURCE_DIR}/CMakeLists.txt project_command
     REGEX "^project\\(Fishes VERSION ")
string(REGEX MATCH "VERSION ([^ )]+)" version_match "${project_command}")
set(FISHES_VERSION ${CMAKE_MATCH_1})
if(NOT FISHES_VERSION)
    message(FATAL_ERROR "No project(Fishes VERSION ...) in ${FISHES_SOURCE_DIR}/CMakeLists.txt")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             ${FISHES_SOURCE_DIR}/CMakeLists.txt)

set(FISHES_MINIMUM_MACOS 11.0)
set(FISHES_BUNDLE_IDENTIFIER io.github.martinfredholm.fishes)
set(FISHES_EXECUTABLE Fishes)
set(FISHES_ICON Fishes.icns)
set(FISHES_SAVER_BUNDLE_IDENTIFIER io.github.martinfredholm.fishes.saver)
set(FISHES_SAVER_PRINCIPAL_CLASS FishesSaverView)

set(RAYLIB_URL https://github.com/raysan5/raylib/archive/refs/tags/6.2.tar.gz)
set(RAYLIB_SHA256 df7a13129b1bec9e73a6962efff170beba310ee6eab8f94cd000b7316b4db5ee)
set(LLVM_URL https://github.com/llvm/llvm-project/releases/download/llvmorg-23.1.6/llvm-project-23.1.6.src.tar.xz)
set(LLVM_SHA256 d3b86ab29cfb4445a6652e5c2642ccc75e04e38084dde3701d323320f35a31da)

set(RAYLIB_SOURCE_DIR ${CMAKE_BINARY_DIR}/sources/raylib)
set(LLVM_SOURCE_DIR ${CMAKE_BINARY_DIR}/sources/llvm-project)
set(DEPENDENCY_DOWNLOAD_DIR ${CMAKE_BINARY_DIR}/downloads)

ExternalProject_Add(raylib_source
    URL ${RAYLIB_URL}
    URL_HASH SHA256=${RAYLIB_SHA256}
    DOWNLOAD_DIR ${DEPENDENCY_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_DIR ${RAYLIB_SOURCE_DIR}
    CONFIGURE_COMMAND ""
    BUILD_COMMAND ""
    INSTALL_COMMAND "")

ExternalProject_Add(llvm_source
    URL ${LLVM_URL}
    URL_HASH SHA256=${LLVM_SHA256}
    DOWNLOAD_DIR ${DEPENDENCY_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_DIR ${LLVM_SOURCE_DIR}
    CONFIGURE_COMMAND ""
    BUILD_COMMAND ""
    INSTALL_COMMAND "")

set(fishes_architectures)
set(fishes_executables)
set(fishes_saver_executables)

function(fishes_add_architecture arch cpu_flags)
    set(prefix ${CMAKE_BINARY_DIR}/deps/${arch})
    set(saver_raylib_prefix ${CMAKE_BINARY_DIR}/deps-saver/${arch})
    set(common_args
        -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_OSX_ARCHITECTURES=${arch}
        -DCMAKE_OSX_DEPLOYMENT_TARGET=${FISHES_MINIMUM_MACOS}
        -DCMAKE_IGNORE_PREFIX_PATH=/opt/homebrew|/usr/local)

    ExternalProject_Add(raylib_${arch}
        DOWNLOAD_COMMAND ""
        SOURCE_DIR ${RAYLIB_SOURCE_DIR}
        BINARY_DIR ${CMAKE_BINARY_DIR}/deps-build/raylib-${arch}
        LIST_SEPARATOR |
        CMAKE_ARGS ${common_args}
            -DCMAKE_INSTALL_PREFIX=${prefix}
            -DPLATFORM=Desktop
            -DBUILD_SHARED_LIBS=OFF
            -DBUILD_EXAMPLES=OFF
            -DUSE_EXTERNAL_GLFW=OFF
        DEPENDS raylib_source)

    ExternalProject_Add(raylib_saver_${arch}
        DOWNLOAD_COMMAND ""
        SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/saver_raylib
        BINARY_DIR ${CMAKE_BINARY_DIR}/deps-build/raylib-saver-${arch}
        LIST_SEPARATOR |
        CMAKE_ARGS ${common_args}
            -DCMAKE_INSTALL_PREFIX=${saver_raylib_prefix}
            -DRAYLIB_SOURCE_DIR=${RAYLIB_SOURCE_DIR}
        DEPENDS raylib_source)

    ExternalProject_Add(libomp_${arch}
        DOWNLOAD_COMMAND ""
        SOURCE_DIR ${LLVM_SOURCE_DIR}/runtimes
        BINARY_DIR ${CMAKE_BINARY_DIR}/deps-build/libomp-${arch}
        LIST_SEPARATOR |
        CMAKE_ARGS ${common_args}
            -DCMAKE_INSTALL_PREFIX=${prefix}
            -DLLVM_ENABLE_RUNTIMES=openmp
            -DLIBOMP_ENABLE_SHARED=OFF
            -DLIBOMP_INSTALL_ALIASES=OFF
            -DOPENMP_ENABLE_OMPT_TOOLS=OFF
            -DOPENMP_ENABLE_LIBOMPTARGET=OFF
        DEPENDS llvm_source)

    ExternalProject_Add(fishes_${arch}
        DOWNLOAD_COMMAND ""
        SOURCE_DIR ${FISHES_SOURCE_DIR}
        BINARY_DIR ${CMAKE_BINARY_DIR}/${arch}
        LIST_SEPARATOR |
        CMAKE_ARGS ${common_args}
            -DCMAKE_PREFIX_PATH=${prefix}
            -DOpenMP_ROOT=${prefix}
            -DFISHES_CPU_FLAGS=${cpu_flags}
            -DFISHES_SAVER_RAYLIB=${saver_raylib_prefix}
        INSTALL_COMMAND ""
        BUILD_ALWAYS ON
        DEPENDS raylib_${arch} raylib_saver_${arch} libomp_${arch})

    set(fishes_architectures ${fishes_architectures} ${arch} PARENT_SCOPE)
    set(fishes_executables ${fishes_executables}
        ${CMAKE_BINARY_DIR}/${arch}/fishes PARENT_SCOPE)
    set(fishes_saver_executables ${fishes_saver_executables}
        ${CMAKE_BINARY_DIR}/${arch}/fishes_saver PARENT_SCOPE)
endfunction()

fishes_add_architecture(arm64 -mcpu=apple-m1)
fishes_add_architecture(x86_64 -march=ivybridge)

set(app ${CMAKE_BINARY_DIR}/Fishes.app)
set(zip ${CMAKE_BINARY_DIR}/Fishes-${FISHES_VERSION}.zip)
configure_file(Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist @ONLY)

add_custom_target(fishes_app ALL
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${app}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${app}/Contents/MacOS
    COMMAND lipo -create ${fishes_executables}
            -output ${app}/Contents/MacOS/${FISHES_EXECUTABLE}
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/Info.plist
            ${app}/Contents/Info.plist
    COMMAND ${CMAKE_COMMAND} -E make_directory ${app}/Contents/Resources
    COMMAND ${CMAKE_COMMAND} -E copy ${FISHES_SOURCE_DIR}/resources/${FISHES_ICON}
            ${app}/Contents/Resources/${FISHES_ICON}
    COMMAND codesign --force --sign - ${app}
    VERBATIM)
foreach(arch IN LISTS fishes_architectures)
    add_dependencies(fishes_app fishes_${arch})
endforeach()

set(saver ${CMAKE_BINARY_DIR}/Fishes.saver)
configure_file(Saver-Info.plist.in ${CMAKE_BINARY_DIR}/Saver-Info.plist @ONLY)

add_custom_target(fishes_saver ALL
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${saver}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${saver}/Contents/MacOS
    COMMAND lipo -create ${fishes_saver_executables}
            -output ${saver}/Contents/MacOS/${FISHES_EXECUTABLE}
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_BINARY_DIR}/Saver-Info.plist
            ${saver}/Contents/Info.plist
    COMMAND codesign --force --sign - ${saver}
    VERBATIM)
foreach(arch IN LISTS fishes_architectures)
    add_dependencies(fishes_saver fishes_${arch})
endforeach()

set(zip_staging ${CMAKE_BINARY_DIR}/zip-staging)
add_custom_target(fishes_zip ALL
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${zip} ${zip_staging}
    COMMAND ditto ${app} ${zip_staging}/Fishes.app
    COMMAND ditto ${saver} ${zip_staging}/Fishes.saver
    COMMAND ditto -c -k --norsrc --noextattr ${zip_staging} ${zip}
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${zip_staging}
    VERBATIM)
add_dependencies(fishes_zip fishes_app fishes_saver)

set(test_commands)
foreach(arch IN LISTS fishes_architectures)
    list(APPEND test_commands
        COMMAND ${CMAKE_COMMAND} -E echo "Tests for ${arch}"
        COMMAND arch -${arch} ${CMAKE_BINARY_DIR}/${arch}/shark_body_tests)
endforeach()
add_custom_target(distribution_tests
    ${test_commands}
    USES_TERMINAL
    VERBATIM)
foreach(arch IN LISTS fishes_architectures)
    add_dependencies(distribution_tests fishes_${arch})
endforeach()

add_custom_target(distribution_check
    COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/check.sh ${CMAKE_BINARY_DIR}
            ${FISHES_VERSION} ${FISHES_SOURCE_DIR} ${fishes_architectures}
    USES_TERMINAL
    VERBATIM)
add_dependencies(distribution_check fishes_zip)
