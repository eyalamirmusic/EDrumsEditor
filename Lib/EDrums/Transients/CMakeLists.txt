edrums_add_module(Transients
        SOURCES
        Analysis/TransientAnalysis.cpp
        Delay/AmbientDelay.cpp
        Hits/HitEditing.cpp
        Hits/HitGrouping.cpp
        Onsets/OnsetDetection.cpp
        Roles/DrumRole.cpp
        PUBLIC edrums-audio edrums-spectral)
