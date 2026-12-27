#include "pch.h"
#include "papyrus.h"
#include "movement.h"
#include "routing.h"
#include "logging.h"
#include "RuleEngine.h"

#include <mutex>

namespace
{
    // Two triggers at the same moment (e.g. leaving one station and entering the
    // next) must not move items from the same inventory at the same time.
    std::mutex g_runLock;

    bool Papyrus_MoveAll(RE::StaticFunctionTag*, RE::BSFixedString profile)
    {
        LogG("Papyrus MoveAll: " + std::string(profile.c_str()));
        std::scoped_lock guard(g_runLock);
        return MoveAllInternal(profile.c_str());
    }

    bool Papyrus_MoveProfile(RE::StaticFunctionTag*, RE::BSFixedString profile, RE::BSFixedString subProfile)
    {
        LogG("Papyrus MoveProfile: " + std::string(profile.c_str()) + " :: " + subProfile.c_str());
        std::scoped_lock guard(g_runLock);
        return MoveMultipleInternal(profile.c_str(), { std::string(subProfile.c_str()) });
    }

    bool Papyrus_MoveSubProfiles(RE::StaticFunctionTag*, RE::BSFixedString profile, RE::BSFixedString csv)
    {
        LogG("Papyrus MoveSubProfiles: " + std::string(profile.c_str()) + " :: " + csv.c_str());
        std::scoped_lock guard(g_runLock);
        return MoveMultipleInternal(profile.c_str(), RuleEngine::SplitCSV(csv.c_str()));
    }

    bool Papyrus_SortPath(RE::StaticFunctionTag*, RE::BSFixedString path)
    {
        LogG("Papyrus SortPath: " + std::string(path.c_str()));
        std::scoped_lock guard(g_runLock);
        return ExecuteProfilePath(path.c_str());
    }
}

std::mutex& RunLock()
{
    return g_runLock;
}

bool RegisterPapyrus(RE::BSScript::IVirtualMachine* vm)
{
    vm->RegisterFunction("MoveAll", "ItemMovingFrameworkNG", Papyrus_MoveAll);
    vm->RegisterFunction("MoveProfile", "ItemMovingFrameworkNG", Papyrus_MoveProfile);
    vm->RegisterFunction("MoveSubProfiles", "ItemMovingFrameworkNG", Papyrus_MoveSubProfiles);
    vm->RegisterFunction("SortPath", "ItemMovingFrameworkNG", Papyrus_SortPath);
    return true;
}
