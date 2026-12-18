nano_add_executable(PeaksTests
        SOURCES
        AsyncPeakBuilderTests.cpp
        PeakCacheTests.cpp
        PeakSegmentTests.cpp
        PixelColumnsTests.cpp
        TARGETS edrums-peaks edrums-test-support)
