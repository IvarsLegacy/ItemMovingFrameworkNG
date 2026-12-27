#include "pch.h"
#include "routing.h"
#include "movement.h"
#include "config.h"
#include "logging.h"
#include "RuleEngine.h"

// "Profile"               -> all SubProfileFolders of the profile, else all SubProfiles
// "Profile/Folder"        -> all SubProfiles listed in Folder\config.ini
// "Profile/Folder/Sub"    -> one subprofile
bool ExecuteProfilePath(const std::string& path)
{
    using namespace RuleEngine;

    const auto parts = Split(path, '/');
    if (parts.empty()) {
        LogG("SortPath: empty path");
        return false;
    }

    if (parts.size() == 1) {
        const auto& profile = parts[0];
        std::string folders;
        if (ReadIniString(MainConfigPath(profile), "General", "SubProfileFolders", folders)) {
            for (auto& folder : SplitCSV(folders))
                ExecuteProfilePath(profile + "/" + folder);
            return true;
        }
        return MoveAllInternal(profile);
    }

    if (parts.size() == 2) {
        const std::string folderProfile = parts[0] + "/" + parts[1];
        std::string subList;
        if (!ReadIniString(MainConfigPath(folderProfile), "General", "SubProfiles", subList)) {
            LogRes("Folder config missing [General] SubProfiles: " + MainConfigPath(folderProfile));
            return false;
        }
        for (auto& sub : SplitCSV(subList))
            MoveOneSubProfile(folderProfile, sub);
        return true;
    }

    if (parts.size() == 3)
        return MoveOneSubProfile(parts[0] + "/" + parts[1], parts[2]);

    LogG("SortPath: too many levels: " + path);
    return false;
}
