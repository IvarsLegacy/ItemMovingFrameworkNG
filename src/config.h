#pragma once
#include <string>

// Profile folders: Data\SKSE\Plugins\ItemMovingFrameworkNG\Profiles\<profile>\
// <profile> may contain sub folders ("Profile/Folder").
std::string ProfileDir(const std::string& profile);
std::string MainConfigPath(const std::string& profile);
std::string SubConfigPath(const std::string& profile, const std::string& subProfile);
