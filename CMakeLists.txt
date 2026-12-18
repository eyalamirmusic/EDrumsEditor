cmake_minimum_required(VERSION 3.31)
project(EDrumsEditor VERSION 0.1.0 LANGUAGES C CXX)

if (CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
            "EDrumsEditor requires a 64-bit toolchain (x64 or ARM64). On Windows, "
            "configure from an x64 or ARM64 Developer prompt.")
endif ()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# eacp builds runtime-loaded helpers as shared libraries that link its static
# dependencies, so every static library must be position-independent.
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Nothing here uses C++20 modules. Off before the dependencies are added, so
# their subtrees inherit it: a scanned source falls out of its unity chunk.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if (APPLE)
    enable_language(OBJCXX)
    set(CMAKE_XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME NO)
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake")

# The app has no web UI, and eacp's WebView needs Node (and on Windows a
# WebView2 SDK download) to build.
set(EACP_BUILD_WEBVIEW OFF CACHE BOOL "Build the WebView module")

option(EDRUMS_ENABLE_TESTS "Build the EDrumsEditor unit tests" ON)
option(EDRUMS_ENABLE_APP "Build the EDrumsEditor app" ON)

# EDrumsEditor is an app, never a dependency, so it always claims the defaults
# eacp and MakeASound apply to themselves as top-level projects, even when a
# workspace adds it as a subdirectory. eacp first: both fetch Miro through CPM,
# and whichever asks first owns the copy.
find_package(eacp REQUIRED)
find_package(MakeASound REQUIRED)

eacp_default_setup()
makeasound_default_setup()

include(EDrumsTargetSetup)

add_subdirectory(Lib)

if (EDRUMS_ENABLE_APP AND EACP_HAS_TEXT)
    add_subdirectory(App)
endif ()

if (EDRUMS_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif ()
