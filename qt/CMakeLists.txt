cmake_minimum_required(VERSION 3.21)

project(WinMIPS64Qt VERSION 1.60 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)

add_library(winmips64_core STATIC
    core/types.h
    core/utils.h
    core/utils.cpp
    core/pipeline.cpp
    core/simulator.h
    core/simulator.cpp
)

target_include_directories(winmips64_core PUBLIC core)

qt_add_executable(winmips64qt
    ui/main.cpp
    ui/mainwindow.h
    ui/mainwindow.cpp
    ui/views.h
    ui/views.cpp
    ui/dialogs.h
    ui/dialogs.cpp
    resources/resources.qrc
)

target_link_libraries(winmips64qt PRIVATE winmips64_core Qt6::Widgets)

if (WIN32)
    file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/winmips64.ico"
         WINMIPS64_ICON_PATH)
    configure_file(resources/winmips64.rc.in
                   "${CMAKE_CURRENT_BINARY_DIR}/winmips64.rc" @ONLY)
    target_sources(winmips64qt PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/winmips64.rc")
endif()

set_target_properties(winmips64qt PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "WinMIPS64"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.winmips64.qt"
)

if (MSVC)
    add_compile_options(/utf-8)
    target_compile_options(winmips64_core PRIVATE /W3)
    target_compile_options(winmips64qt PRIVATE /W3)
else()
    target_compile_options(winmips64_core PRIVATE -Wall -Wextra)
    target_compile_options(winmips64qt PRIVATE -Wall -Wextra)
endif()

enable_testing()

add_executable(test_simulator tests/test_simulator.cpp)
target_link_libraries(test_simulator PRIVATE winmips64_core)
target_compile_definitions(test_simulator PRIVATE
    WINMIPS64_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
add_test(NAME simulador COMMAND test_simulator)

install(TARGETS winmips64qt
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)
