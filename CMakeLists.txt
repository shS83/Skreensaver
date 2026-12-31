cmake_minimum_required(VERSION 3.21)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" SK_VERSION LIMIT_COUNT 1)
if(DEFINED SKREENSAVER_PACKAGE_VERSION)
    set(SK_VERSION "${SKREENSAVER_PACKAGE_VERSION}")
endif()
project(Skreensaver VERSION ${SK_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets OpenGLWidgets OpenGL DBus Concurrent)
include(GNUInstallDirs)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING)
    include(cmake/LinuxDependencies.cmake)
    sk_find_sdl()
else()
    find_package(SDL3 CONFIG REQUIRED)
endif()

set(SKREENSAVER_SOURCES
    src/main.cpp
    src/playback_audio.cpp
    src/attractor_pack_renderer.cpp
    src/attractor_pack_scene.cpp
    src/circler_scene.cpp
    src/fog_scene.cpp
    src/crawler_scene.cpp
    src/golden_torus_scene.cpp
    src/kaleido_scene.cpp
    src/kaleido2_scene.cpp
    src/valot_scene.cpp
    src/mindfields_scene.cpp
    src/idle_monitor.h
    src/gamepad_monitor.h
    src/gamepad_monitor.cpp
)
if(WIN32)
    list(APPEND SKREENSAVER_SOURCES src/idle_monitor_windows.cpp)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(Wayland REQUIRED IMPORTED_TARGET wayland-client)
    pkg_check_modules(Xcb REQUIRED IMPORTED_TARGET xcb)
    pkg_check_modules(XcbIdle QUIET IMPORTED_TARGET xcb-screensaver)
    pkg_get_variable(protocols_directory wayland-protocols pkgdatadir)
    find_program(wayland_scanner wayland-scanner REQUIRED)
    set(idle_protocol "${protocols_directory}/staging/ext-idle-notify/ext-idle-notify-v1.xml")
    if(NOT EXISTS "${idle_protocol}")
        message(FATAL_ERROR "Install wayland-protocols with ext-idle-notify-v1 support.")
    endif()
    set(idle_header "${CMAKE_CURRENT_BINARY_DIR}/idle-notify-client.h")
    set(idle_code "${CMAKE_CURRENT_BINARY_DIR}/idle-notify-protocol.c")
    add_custom_command(
        OUTPUT "${idle_header}" "${idle_code}"
        COMMAND "${wayland_scanner}" client-header "${idle_protocol}" "${idle_header}"
        COMMAND "${wayland_scanner}" private-code "${idle_protocol}" "${idle_code}"
        DEPENDS "${idle_protocol}"
        VERBATIM
    )
    list(APPEND SKREENSAVER_SOURCES src/idle_monitor.cpp "${idle_header}" "${idle_code}")
endif()
qt_add_executable(skreensaver ${SKREENSAVER_SOURCES})
target_compile_definitions(skreensaver PRIVATE SKREENSAVER_VERSION="${PROJECT_VERSION}")
if(WIN32)
	set_target_properties(skreensaver PROPERTIES
		WIN32_EXECUTABLE TRUE
	)
endif()
target_include_directories(skreensaver PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(skreensaver PRIVATE Qt6::Widgets Qt6::OpenGLWidgets Qt6::OpenGL Qt6::DBus Qt6::Concurrent SDL3::SDL3)
if(WIN32)
    target_link_libraries(skreensaver PRIVATE ole32 uuid shell32)
else()
    target_link_libraries(skreensaver PRIVATE PkgConfig::Wayland PkgConfig::Xcb)
    if(XcbIdle_FOUND)
        target_link_libraries(skreensaver PRIVATE PkgConfig::XcbIdle)
        target_compile_definitions(skreensaver PRIVATE SK_X11_IDLE=1)
    else()
        message(WARNING "X11 idle detection disabled. Install libxcb-screensaver0-dev or Arch libxcb.")
    endif()
endif()
file(GLOB_RECURSE shaders CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*")
if(NOT shaders)
    message(FATAL_ERROR "No shader resources found")
endif()
qt_add_resources(skreensaver saver_shaders PREFIX / BASE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${shaders})
qt_add_resources(skreensaver branding PREFIX / FILES assets/skreensaver.png)
if(WIN32)
    install(FILES presets/Skreensaver-Aurora.milk DESTINATION "${CMAKE_INSTALL_BINDIR}/MilkDrop")
else()
    include(cmake/ProjectMContent.cmake)
    install(FILES presets/Skreensaver-Aurora.milk DESTINATION "${CMAKE_INSTALL_DATADIR}/skreensaver/MilkDrop")
endif()
install(TARGETS skreensaver RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
if(NOT WIN32)
    configure_file(skreensaver.desktop.in skreensaver.desktop @ONLY)
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/skreensaver.desktop" DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
endif()

option(SKREENSAVER_MILKDROP "Enable MilkDrop when projectM 4 is available" ON)
target_sources(skreensaver PRIVATE src/milkdrop.h)
option(SKREENSAVER_REQUIRE_PROJECTM "Fail if a distribution would omit projectM" OFF)
if(SKREENSAVER_MILKDROP OR SKREENSAVER_REQUIRE_PROJECTM)
    if(COMMAND sk_find_projectm)
        sk_find_projectm()
    else()
        find_path(PROJECTM_INCLUDE_DIR NAMES projectM-4/projectM.h)
        find_library(PROJECTM_LIBRARY NAMES projectM-4)
    endif()
    if(PROJECTM_INCLUDE_DIR AND PROJECTM_LIBRARY)
        target_compile_definitions(skreensaver PRIVATE SKREENSAVER_PROJECTM=1)
        target_include_directories(skreensaver PRIVATE "${PROJECTM_INCLUDE_DIR}")
        target_link_libraries(skreensaver PRIVATE "${PROJECTM_LIBRARY}")
        if(WIN32 AND MINGW)
            # MSYS2 projectM uses the shared GLEW dispatch table.
            find_library(SK_GLEW_IMPORT NAMES libglew32.dll.a REQUIRED)
            target_link_libraries(skreensaver PRIVATE "${SK_GLEW_IMPORT}")
            target_sources(skreensaver PRIVATE src/milkdrop_glew.cpp)
            target_compile_definitions(skreensaver PRIVATE SKREENSAVER_MILK_GLEW=1)
        endif()
        message(STATUS "MilkDrop enabled with ${PROJECTM_LIBRARY}")
    elseif(SKREENSAVER_REQUIRE_PROJECTM)
        message(FATAL_ERROR "Install libprojectm (MSYS2 UCRT64: mingw-w64-ucrt-x86_64-libprojectm) before packaging.")
    else()
        message(STATUS "MilkDrop unavailable: install projectM 4 and reconfigure")
    endif()
endif()

if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
    option(SKREENSAVER_PHOSPHENE "Build the Phosphene visualizer" ON)
    if(SKREENSAVER_PHOSPHENE)
        add_subdirectory(phosphene)
    endif()
endif()
