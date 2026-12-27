#include "pch.h"
#include "config.h"

#include <algorithm>

std::string ProfileDir(const std::string& profile)
{
    std::string fixed = profile;
    std::replace(fixed.begin(), fixed.end(), '/', '\\');
    return "Data\\SKSE\\Plugins\\ItemMovingFrameworkNG\\Profiles\\" + fixed + "\\";
}

std::string MainConfigPath(const std::string& profile)
{
    return ProfileDir(profile) + "config.ini";
}

std::string SubConfigPath(const std::string& profile, const std::string& subProfile)
{
    return ProfileDir(profile) + subProfile + ".ini";
}
