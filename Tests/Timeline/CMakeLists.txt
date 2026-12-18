nano_add_executable(TimelineTests
        SOURCES
        LaneLayoutTests.cpp
        LanePeaksTests.cpp
        RulerMarksTests.cpp
        SegmentDragTests.cpp
        SegmentHitTestTests.cpp
        TimeAxisTests.cpp
        TimingLabelsTests.cpp
        TARGETS edrums-timeline edrums-test-support)
