# QtMips64 - port portable a Qt6 de WinMIPS64.

cmake_minimum_required(VERSION 3.21)

project(QtMips64 VERSION 1.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(QTMIPS64_SANITIZE
    "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(QTMIPS64_WCONVERSION
    "Enable -Wconversion on the core library (GCC/Clang only)" OFF)

if(QTMIPS64_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "QTMIPS64_SANITIZE requiere GCC o Clang")
    endif()
    add_compile_options(
        -fsanitize=address,undefined
        -fno-sanitize-recover=all
        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets LinguistTools)
find_package(Python3 COMPONENTS Interpreter REQUIRED)

add_library(qtmips64_core STATIC
    src/core/types.h
    src/core/instruction_set.h
    src/core/machine.h
    src/core/machine.cpp
    src/core/packing.h
    src/core/packing.cpp
    src/core/parser.h
    src/core/parser.cpp
    src/core/lexer.h
    src/core/lexer.cpp
    src/core/syntax.h
    src/core/syntax.cpp
    src/core/formatting.h
    src/core/formatting.cpp
    src/core/register_names.h
    src/core/register_names.cpp
    src/core/pipeline.cpp
    src/core/pipeline_internal.h
    src/core/pipeline_helpers.cpp
    src/core/pipeline_if.cpp
    src/core/pipeline_id.cpp
    src/core/pipeline_ex.cpp
    src/core/pipeline_mem.cpp
    src/core/pipeline_wb.cpp
    src/core/history.h
    src/core/history.cpp
    src/core/load_result.h
    src/core/simulation_stats.h
    src/core/simulation_stats.cpp
    src/core/step_outcome.h
    src/core/event_log.h
    src/core/event_log.cpp
    src/core/memory.h
    src/core/memory.cpp
    src/core/assembler.h
    src/core/assembler.cpp
    src/core/program_loader.h
    src/core/program_loader.cpp
    src/core/terminal.h
    src/core/terminal.cpp
    src/core/pipeline_engine.h
    src/core/pipeline_engine.cpp
    src/core/run_controller.h
    src/core/run_controller.cpp
    src/core/simulator.h
    src/core/simulator_snapshot.h
    src/core/simulator.cpp
    src/core/simulator_loader.cpp
    src/core/simulator_io.cpp
)

target_include_directories(qtmips64_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/core)

qt_add_executable(qtmips64
    src/ui/main.cpp
    src/ui/mainwindow.h
    src/ui/mainwindow.cpp
    src/ui/mainwindow_setup.cpp
    src/ui/mainwindow_run.cpp
    src/ui/views/views.h
    src/ui/views/views_common.h
    src/ui/views/code.cpp
    src/ui/views/editor.cpp
    src/ui/views/registers.cpp
    src/ui/views/data.cpp
    src/ui/views/stats.cpp
    src/ui/views/pipeline.cpp
    src/ui/views/cycles.cpp
    src/ui/views/instructions.cpp
    src/ui/views/io.cpp
    src/ui/views/eventlog.cpp
    src/ui/dialogs.h
    src/ui/dialogs.cpp
    resources/qtmips64.qrc
)

target_include_directories(qtmips64 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/ui)

target_link_libraries(qtmips64 PRIVATE qtmips64_core Qt6::Widgets)

set(QT_I18N_TRANSLATED_LANGUAGES es zh)
qt_add_translations(qtmips64
    SOURCE_TARGETS qtmips64
    TS_FILE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/translations
    RESOURCE_PREFIX "/i18n"
)

add_custom_target(check_translations
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_translations.py
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Checking for unfinished translations"
)

if (WIN32)
    file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/resources/qtmips64.ico"
         QTMIPS64_ICON_PATH)
    configure_file(resources/qtmips64.rc.in
                   "${CMAKE_CURRENT_BINARY_DIR}/qtmips64.rc" @ONLY)
    target_sources(qtmips64 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/qtmips64.rc")
endif()

if (APPLE)
    set_source_files_properties(resources/qtmips64.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources")
    target_sources(qtmips64 PRIVATE resources/qtmips64.icns)
    set_target_properties(qtmips64 PROPERTIES
        MACOSX_BUNDLE_ICON_FILE "qtmips64.icns")
endif()

set_target_properties(qtmips64 PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "QtMips64"
    MACOSX_BUNDLE_GUI_IDENTIFIER "org.qtmips64.app"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
)

if (MSVC)
    add_compile_options(/utf-8)
    target_compile_options(qtmips64_core PRIVATE /W3)
    target_compile_options(qtmips64 PRIVATE /W3)
else()
    target_compile_options(qtmips64_core PRIVATE -Wall -Wextra)
    target_compile_options(qtmips64 PRIVATE -Wall -Wextra)
    if(QTMIPS64_WCONVERSION)
        target_compile_options(qtmips64_core PRIVATE -Wconversion)
    endif()
endif()

enable_testing()

add_executable(qtmips64_tests
    tests/test_simulator.cpp
    tests/test_programs.cpp
    tests/test_pipeline.cpp
    tests/test_common.h)
target_link_libraries(qtmips64_tests PRIVATE qtmips64_core)
target_compile_definitions(qtmips64_tests PRIVATE
    QTMIPS64_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
add_test(NAME qtmips64_core COMMAND qtmips64_tests)

add_executable(qtmips64_components_tests tests/test_components.cpp)
target_link_libraries(qtmips64_components_tests PRIVATE qtmips64_core)
add_test(NAME qtmips64_components COMMAND qtmips64_components_tests)

add_executable(qtmips64_reference_tests tests/test_reference.cpp)
target_link_libraries(qtmips64_reference_tests PRIVATE qtmips64_core)
target_compile_definitions(qtmips64_reference_tests PRIVATE
    QTMIPS64_EXAMPLES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples")
add_test(NAME qtmips64_reference COMMAND qtmips64_reference_tests)

set_tests_properties(
    qtmips64_core
    qtmips64_components
    qtmips64_reference
    PROPERTIES TIMEOUT 120
)

install(TARGETS qtmips64
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/resources/qtmips64.png
    DESTINATION share/pixmaps)

set(QTMIPS64_RELEASE_DIR "${CMAKE_BINARY_DIR}/release" CACHE PATH
    "Release layout staging directory for the package-local target")
add_custom_target(package-local
    COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR}
            --config $<CONFIG> --prefix ${QTMIPS64_RELEASE_DIR}
    COMMENT "Staging release layout into ${QTMIPS64_RELEASE_DIR}"
    VERBATIM
)
add_dependencies(package-local qtmips64)
