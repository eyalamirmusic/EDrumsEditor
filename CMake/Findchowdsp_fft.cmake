include(CPM)

# Fetching chowdsp_fft, a compiled C-ABI FFT, for transient detection (spectral
# flux). Pinned to the commit ESeq uses; upstream warns its API may still change
# in breaking ways. SYSTEM keeps its headers out of the warning set.
CPMAddPackage(
        NAME chowdsp_fft
        GITHUB_REPOSITORY Chowdhury-DSP/chowdsp_fft
        GIT_TAG d951429994ef1095fc2bfe9d2573ed6dcfcff44d
        SYSTEM YES)
