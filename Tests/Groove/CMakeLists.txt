nano_add_executable(GrooveTests
        SOURCES
        AsyncTransientAnalyserTests.cpp
        GrooveEndToEndTests.cpp
        HitMapTests.cpp
        QuantizeAnchorsTests.cpp
        QuantizePreviewTests.cpp
        TARGETS edrums-groove edrums-test-support)
