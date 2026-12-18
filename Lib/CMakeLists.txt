set(CMAKE_FOLDER EDrums)

# The include root every module shares: #include <EDrums/<Module>/<Module>.h>.
set(EDRUMS_LIB_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

add_subdirectory(EDrums/Core)
add_subdirectory(EDrums/Edit)
add_subdirectory(EDrums/Audio)
add_subdirectory(EDrums/Peaks)
add_subdirectory(EDrums/Export)
add_subdirectory(EDrums/Project)
add_subdirectory(EDrums/Session)
add_subdirectory(EDrums/Timing)
add_subdirectory(EDrums/Spectral)
add_subdirectory(EDrums/Transients)
add_subdirectory(EDrums/Quantize)
add_subdirectory(EDrums/Document)
add_subdirectory(EDrums/Timeline)
add_subdirectory(EDrums/Groove)
