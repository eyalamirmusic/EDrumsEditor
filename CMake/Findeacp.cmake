include(CPM)

# Fetching eacp from git. Setting CPM_eacp_SOURCE points this at a local
# checkout instead. EXCLUDE_FROM_ALL builds only the eacp targets EDrumsEditor
# links.
CPMAddPackage(
        NAME eacp
        GITHUB_REPOSITORY eyalamirmusic/eacp
        GIT_TAG develop
        EXCLUDE_FROM_ALL YES)
