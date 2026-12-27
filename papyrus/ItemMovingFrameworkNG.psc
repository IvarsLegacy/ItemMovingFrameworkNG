Scriptname ItemMovingFrameworkNG Hidden
{Native functions of ItemMovingFrameworkNG. Profiles: Data\SKSE\Plugins\ItemMovingFrameworkNG\Profiles\<profile>\}

; Runs every subprofile listed in <profile>\config.ini, [General] SubProfiles.
Bool Function MoveAll(String profile) native global

; Runs one subprofile (<profile>\<subProfile>.ini).
Bool Function MoveProfile(String profile, String subProfile) native global

; Runs several subprofiles, comma separated, in the given order.
Bool Function MoveSubProfiles(String profile, String csv) native global

; Folder call: "Profile", "Profile/Folder" or "Profile/Folder/SubProfile".
Bool Function SortPath(String path) native global
