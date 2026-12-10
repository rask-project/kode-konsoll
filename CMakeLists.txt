cmake_minimum_required(VERSION 3.21)

project(kode-plugin-konsoll VERSION 0.1.0 LANGUAGES CXX OBJCXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.12 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2 Test)
qt_standard_project_setup(REQUIRES 6.12)

# Kode's SDK: KodeSdk_DIR its release's lib/cmake/KodeSdk (tools/fetch-sdk.sh),
# or a Kode build's sdk/.
find_package(KodeSdk 1.17 REQUIRED)

# Konsoll's terminal (external/konsoll, a submodule at a release tag): a static,
# position-independent library with its QML module Konsoll.Terminal, linked
# into the plugin's library. Its find bar imports Rask.Controls, which Kode
# provides (the SDK's QML folders, for qmlcachegen and qmllint).
set(KONSOLL_RASK_QML_DIR "${KodeSdk_QML_DIRS}" CACHE PATH "" FORCE)
add_subdirectory(external/konsoll/terminal konsoll-terminal EXCLUDE_FROM_ALL)
# Its headers as a system library's: Konsoll's own rules, not this project's warnings and clang-tidy.
set_target_properties(konsoll_terminal PROPERTIES SYSTEM ON)
list(APPEND KodeSdk_QML_DIRS "${KONSOLL_TERMINAL_QML_DIR}")

# What the tests reach without Kode: where a terminal starts, the keys it takes.
add_library(konsoll_core STATIC src/ShellStart.h src/ShellStart.cpp)
target_include_directories(konsoll_core PUBLIC src)
target_link_libraries(konsoll_core PUBLIC Qt6::Core Qt6::Gui)
set_target_properties(konsoll_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

# Laid out in build/plugin as Kode loads it (kode --plugin-folder build/plugin);
# package-plugin makes its zip.
kode_add_plugin(kodeplugin_konsoll
    MANIFEST kode-plugin.json
    QML_FILES
        qml/Service.qml
        qml/TerminalPage.qml
    SOURCES
        src/TerminalKeys.h
        src/TerminalKeys.cpp
        src/TerminalTabs.h
        src/TerminalTabs.cpp
        src/Terminals.h
        src/Terminals.cpp
)
target_link_libraries(kodeplugin_konsoll PRIVATE konsoll_core Konsoll::Terminal Konsoll::TerminalPlugin)

foreach(target konsoll_core kodeplugin_konsoll)
    target_compile_options(${target} PRIVATE -fno-exceptions -Wall -Wextra)
endforeach()

enable_testing()
add_subdirectory(tests)
