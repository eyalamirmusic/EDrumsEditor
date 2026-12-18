# The two frameworks EDrumsEditor is built on, PUBLIC so every module uses them
# directly: eacp-core for the app backend, containers and threads; MakeASound
# for the audio device (MakeASound), WAV I/O (MakeASoundFiles) and immutable,
# audio-thread-safe sample buffers (MSampler).
edrums_add_module(Core
        SOURCES Utils/TimeFormat.cpp
        PUBLIC eacp-core MakeASound MakeASoundFiles MSampler)
