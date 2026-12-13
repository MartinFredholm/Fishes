cmake_minimum_required(VERSION 3.20)
project(Fishes VERSION 0.2.1 LANGUAGES CXX)
if(APPLE)
    enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(FISHES_CPU_FLAGS -mcpu=native CACHE STRING
    "CPU flags for the targets compiled with -ffast-math")

find_package(raylib REQUIRED)

# Apple Clang has no bundled OpenMP runtime; point CMake at Homebrew's libomp.
if(APPLE AND NOT OpenMP_ROOT)
    execute_process(COMMAND brew --prefix libomp
                    OUTPUT_VARIABLE OpenMP_ROOT
                    OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
find_package(OpenMP REQUIRED)

add_library(shark_body STATIC src/shark_body.cpp)
target_include_directories(shark_body PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
# Headers only (Vector2, inline raymath): not linking raylib keeps the tests
# free of the window library and fails the link if the body module calls it.
target_include_directories(shark_body SYSTEM PUBLIC
    $<TARGET_PROPERTY:raylib,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_options(shark_body PRIVATE -Wall -Wextra)

add_library(icon_geometry STATIC src/icon_geometry.cpp)
target_link_libraries(icon_geometry PUBLIC shark_body)
target_compile_options(icon_geometry PRIVATE -Wall -Wextra)

add_library(motion STATIC src/motion.cpp)
target_include_directories(motion PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(motion SYSTEM PUBLIC
    $<TARGET_PROPERTY:raylib,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_options(motion PRIVATE -Wall -Wextra)

add_library(shark_avoidance STATIC src/shark_avoidance.cpp)
target_include_directories(shark_avoidance PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(shark_avoidance PUBLIC shark_body motion)
target_compile_options(shark_avoidance PRIVATE -Wall -Wextra)

add_library(simulation STATIC src/simulation.cpp)
target_include_directories(simulation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(simulation PUBLIC shark_body motion)
target_compile_options(simulation PRIVATE -Wall -Wextra -ffast-math ${FISHES_CPU_FLAGS})

add_library(screen_layout STATIC src/screen_layout.cpp)
target_include_directories(screen_layout PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(screen_layout PRIVATE -Wall -Wextra)

add_library(frame_pacer STATIC src/frame_pacer.cpp)
target_include_directories(frame_pacer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(frame_pacer PRIVATE -Wall -Wextra)

add_library(saver_starts STATIC src/saver_starts.cpp)
target_include_directories(saver_starts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(saver_starts PRIVATE -Wall -Wextra)

add_library(user_settings STATIC src/user_settings.cpp)
target_include_directories(user_settings PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(user_settings SYSTEM PUBLIC
    $<TARGET_PROPERTY:raylib,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_options(user_settings PRIVATE -Wall -Wextra)

add_library(settings_file STATIC src/settings_file.cpp)
target_link_libraries(settings_file PUBLIC user_settings)
target_compile_options(settings_file PRIVATE -Wall -Wextra)

add_library(drawing STATIC src/drawing.cpp)
target_include_directories(drawing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(drawing PUBLIC shark_body raylib)
target_compile_options(drawing PRIVATE -Wall -Wextra -ffast-math ${FISHES_CPU_FLAGS})

if(APPLE)
    add_library(native_fullscreen STATIC src/native_fullscreen_macos.mm)
    target_include_directories(native_fullscreen PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_options(native_fullscreen PRIVATE -Wall -Wextra)
    target_link_options(native_fullscreen INTERFACE "SHELL:-framework AppKit")
endif()

add_library(app STATIC src/frame.cpp src/app_window.cpp)
if(APPLE)
    target_link_libraries(app PRIVATE native_fullscreen)
endif()
target_include_directories(app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(app PRIVATE -Wall -Wextra -ffast-math ${FISHES_CPU_FLAGS})
target_link_libraries(
    app
    PUBLIC
    simulation
    drawing
    shark_avoidance
    shark_body
    motion
    screen_layout
    user_settings
    settings_file
    raylib
    OpenMP::OpenMP_CXX
)

add_executable(fishes src/main.cpp)
target_compile_options(fishes PRIVATE -Wall -Wextra -ffast-math ${FISHES_CPU_FLAGS})
target_link_libraries(fishes app)

add_executable(frame_probe src/frame_probe.cpp)
target_compile_options(frame_probe PRIVATE -Wall -Wextra -ffast-math ${FISHES_CPU_FLAGS})
target_link_libraries(frame_probe app)

set(FISHES_SAVER_RAYLIB "" CACHE PATH
    "Install prefix of the raylib built with the saver platform backend")

if(APPLE AND FISHES_SAVER_RAYLIB)
    add_library(raylib_saver STATIC IMPORTED)
    set_target_properties(raylib_saver PROPERTIES
        IMPORTED_LOCATION ${FISHES_SAVER_RAYLIB}/lib/libraylib.a)
    target_include_directories(raylib_saver INTERFACE
        ${FISHES_SAVER_RAYLIB}/include)
    target_link_options(raylib_saver INTERFACE
        "SHELL:-framework OpenGL")

    # drawing.cpp and frame.cpp are compiled again here: the drawing and app
    # libraries link the GLFW raylib, which the saver must not load.
    add_library(saver_view OBJECT
        src/saver_view_macos.mm src/drawing.cpp src/frame.cpp)
    target_include_directories(saver_view BEFORE PUBLIC
        ${FISHES_SAVER_RAYLIB}/include)
    target_include_directories(saver_view PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_options(saver_view PRIVATE -Wall -Wextra
        $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    target_compile_definitions(saver_view PRIVATE GL_SILENCE_DEPRECATION)
    set_source_files_properties(src/drawing.cpp src/frame.cpp
        TARGET_DIRECTORY saver_view
        PROPERTIES COMPILE_OPTIONS "-ffast-math;${FISHES_CPU_FLAGS}")
    target_link_libraries(saver_view PUBLIC
        simulation shark_avoidance shark_body motion screen_layout
        user_settings settings_file frame_pacer saver_starts raylib_saver
        OpenMP::OpenMP_CXX)
    target_link_options(saver_view INTERFACE
        "SHELL:-framework ScreenSaver" "SHELL:-framework AppKit")

    add_library(fishes_saver MODULE)
    set_target_properties(fishes_saver PROPERTIES PREFIX "" SUFFIX "")
    target_link_libraries(fishes_saver PRIVATE saver_view)

    add_executable(saver_probe src/saver_probe.mm)
    target_compile_options(saver_probe PRIVATE -Wall -Wextra -fobjc-arc)
    target_link_libraries(saver_probe PRIVATE saver_view)
endif()

add_executable(icon_tool src/icon_tool.cpp)
target_compile_options(icon_tool PRIVATE -Wall -Wextra)
target_link_libraries(icon_tool drawing icon_geometry)

enable_testing()

add_executable(
    shark_body_tests tests/body_update_tests.cpp tests/body_wave_tests.cpp
    tests/body_outline_tests.cpp tests/rigid_parts_tests.cpp
    tests/body_line_tests.cpp tests/motion_tests.cpp
    tests/shark_avoidance_tests.cpp tests/system_tests.cpp
    tests/turn_glide_tests.cpp tests/dorsal_fin_tests.cpp
    tests/grid_tests.cpp tests/hunting_tests.cpp tests/control_tests.cpp
    tests/fish_steering_tests.cpp tests/shark_steering_tests.cpp
    tests/screen_layout_tests.cpp tests/keep_inside_tests.cpp
    tests/user_settings_tests.cpp tests/screen_and_settings_system_tests.cpp
    tests/icon_tests.cpp tests/settings_file_tests.cpp
    tests/frame_pacer_tests.cpp tests/saver_starts_tests.cpp
)
target_include_directories(shark_body_tests PRIVATE third_party)
target_compile_options(shark_body_tests PRIVATE -Wall -Wextra)
target_link_libraries(shark_body_tests simulation shark_avoidance shark_body motion
                      screen_layout user_settings settings_file icon_geometry
                      frame_pacer saver_starts)
add_test(NAME shark_body_tests COMMAND shark_body_tests)
