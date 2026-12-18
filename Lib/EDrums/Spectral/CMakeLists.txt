find_package(chowdsp_fft REQUIRED)

edrums_add_module(Spectral
        SOURCES
        CrossCorrelation.cpp
        FFT.cpp
        Window.cpp
        PUBLIC edrums-core
        PRIVATE chowdsp_fft)
