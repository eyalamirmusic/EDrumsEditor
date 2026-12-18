include(CPM)

# Fetching eacp from git. In the development workspace CPM_eacp_SOURCE points
# this at the sibling checkout instead. EXCLUDE_FROM_ALL builds only the eacp
# targets EDrumsEditor links.
CPMAddPackage(
        NAME eacp
        GITHUB_REPOSITORY eyalamirmusic/eacp
        GIT_TAG develop
        EXCLUDE_FROM_ALL YES)
