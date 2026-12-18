include(CPM)

# Fetching MakeASound from git. Setting CPM_MakeASound_SOURCE points this at a
# local checkout instead.
#
# As a dependency MakeASound builds its libraries alone: MAKEASOUND_BUILD_ALL
# (apps, plug-ins, tools, tests) defaults to whether it is the top-level
# project. The device library and MSampler are on by default and are what
# EDrumsEditor uses.
set(MAKEASOUND_INSTALL_PLUGINS OFF CACHE BOOL "" FORCE)

CPMAddPackage(
        NAME MakeASound
        GITHUB_REPOSITORY eyalamirmusic/makeasound
        GIT_TAG develop
        EXCLUDE_FROM_ALL YES)
