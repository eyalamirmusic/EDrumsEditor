nano_add_executable(EditTests
        SOURCES
        EditListTests.cpp
        EditRenderingTests.cpp
        FadesTests.cpp
        SegmentTests.cpp
        UndoHistoryTests.cpp
        TARGETS edrums-edit edrums-test-support)
