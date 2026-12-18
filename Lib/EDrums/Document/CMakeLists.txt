# The project file: a versioned JSON document (Miro reflection, through
# eacp-core) that names the source WAV files and saves every edit and setting.
edrums_add_module(Document
        SOURCES
        Files/FileReference.cpp
        Files/ProjectFile.cpp
        Loading/ProjectLoading.cpp
        Loading/TrackLoading.cpp
        Model/EditDocument.cpp
        Model/HitEditsDocument.cpp
        Model/ProjectConversion.cpp
        Model/QuantizeDocument.cpp
        Model/TimingDocument.cpp
        Model/TrackDocument.cpp
        Model/TransientDocument.cpp
        PUBLIC edrums-project edrums-edit edrums-timing edrums-transients
        edrums-quantize edrums-groove)
