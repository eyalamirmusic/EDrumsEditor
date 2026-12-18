nano_add_executable(DocumentTests
        SOURCES
        DocumentConversionTests.cpp
        FileReferenceTests.cpp
        ProjectFileTests.cpp
        TrackLoadingTests.cpp
        TARGETS edrums-document edrums-test-support)
