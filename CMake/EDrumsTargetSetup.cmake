# Named EDrums* and every function prefixed edrums_ on purpose: this CMake dir
# goes on CMAKE_MODULE_PATH ahead of the dependencies', and CMake functions are
# global, so an unprefixed name could silently replace one of eacp's.

option(EDRUMS_UNITY_BUILD "Compile the EDrumsEditor libraries as unity builds" OFF)

# Applies eacp's defaults (warnings, LTO in Release, the Apple plist template),
# lists the headers for IDEs and, when asked, turns on the unity build.
function(edrums_set_default_target_setting target)
    set_default_target_setting(${target})
    add_ide_sources(${target})

    if (EDRUMS_UNITY_BUILD)
        set_target_properties(${target} PROPERTIES UNITY_BUILD ON)
    endif ()
endfunction()

# edrums_add_module(<Module> SOURCES <cpp...> [PUBLIC <targets...>] [PRIVATE <targets...>])
#
# One static library per Lib/EDrums/<Module> directory, named edrums-<module>
# (lowercase). The include root is Lib/, so consumers write
# #include <EDrums/<Module>/<Module>.h>.
function(edrums_add_module module)
    cmake_parse_arguments(ARG "" "" "SOURCES;PUBLIC;PRIVATE" ${ARGN})

    string(TOLOWER "edrums-${module}" target)

    add_library(${target} STATIC ${ARG_SOURCES})
    target_include_directories(${target} PUBLIC "${EDRUMS_LIB_ROOT}")
    target_link_libraries(${target} PUBLIC ${ARG_PUBLIC} PRIVATE ${ARG_PRIVATE})

    edrums_set_default_target_setting(${target})
endfunction()
