set(CMAKE_FOLDER Tests)

find_package(NanoTest REQUIRED)

# Helpers the suites share: writing test WAV files and making test buffers.
add_library(edrums-test-support INTERFACE)
target_include_directories(edrums-test-support INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(edrums-test-support INTERFACE edrums-core)

add_subdirectory(Core)
add_subdirectory(Edit)
add_subdirectory(Audio)
add_subdirectory(Peaks)
add_subdirectory(Export)
add_subdirectory(Project)
add_subdirectory(Session)
add_subdirectory(Timing)
add_subdirectory(Spectral)
add_subdirectory(Transients)
add_subdirectory(Quantize)
add_subdirectory(Document)
add_subdirectory(Timeline)
add_subdirectory(Groove)
