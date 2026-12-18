nano_add_executable(TransientsTests
        SOURCES
        AmbientDelayTests.cpp
        DrumRoleTests.cpp
        HitEditingTests.cpp
        HitGroupingTests.cpp
        OnsetDetectionTests.cpp
        TransientAnalysisTests.cpp
        TARGETS edrums-transients edrums-test-support)
