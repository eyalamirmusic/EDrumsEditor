nano_add_executable(AudioTests
        SOURCES
        AudioFileTests.cpp
        ChannelSettingsTests.cpp
        CrossfadeTests.cpp
        MultitrackPlayerTests.cpp
        SourceRenderingTests.cpp
        TransportFadeTests.cpp
        TARGETS edrums-audio edrums-test-support)
