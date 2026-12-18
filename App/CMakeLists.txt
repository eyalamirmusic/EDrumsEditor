set(CMAKE_FOLDER App)

eacp_add_app(EDrumsEditor
        Main.cpp
        AppDialogs.cpp
        AppMenu.cpp
        DropZone.cpp
        LaunchFiles.cpp
        MainView.cpp
        ProgressPanel.cpp
        QuantizePanel.cpp
        TempoBar.cpp
        TimelineRuler.cpp
        TimelineView.cpp
        TrackLanes.cpp
        TrackLanesHits.cpp
        TrackList.cpp
        TrackRow.cpp
        TransportBar.cpp
        BUNDLE_ID com.eyalamir.edrumseditor
        DISPLAY_NAME "EDrums Editor"
        DESCRIPTION "Edit and quantize multitrack drum recordings.")

target_link_libraries(EDrumsEditor PRIVATE edrums-session edrums-timeline eacp-ui)
set_target_properties(EDrumsEditor PROPERTIES MACOSX_BUNDLE TRUE)

eacp_set_gui_subsystem(EDrumsEditor)
edrums_set_default_target_setting(EDrumsEditor)
