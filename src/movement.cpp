#include "pch.h"
#include "movement.h"

#include "config.h"
#include "logging.h"
#include "outfit.h"
#include "papyrus.h"
#include "RuleEngine.h"

#include <fstream>
#include <memory>
#include <vector>

using namespace RuleEngine;

namespace
{
    MoveCallbacks MakeCallbacks()
    {
        MoveCallbacks cb;
        if (g_dbgItemsBlocked)
            cb.blocked = [](const char* reason, RE::TESForm* f) {
                if (std::string_view(reason) != "NoMatch" || g_dbgRules)
                    LogBlock(std::string(reason) + ": " + NameOf(f));
            };
        if (g_dbgItemsMoved)
            cb.moved = [](RE::TESForm* f, std::int32_t n) { LogMove("Moved " + std::to_string(n) + "x " + NameOf(f)); };
        return cb;
    }

    // =====================================================
    // STEP MODE (outfit swaps)
    // =====================================================

    struct StepData
    {
        std::string   srcPlugin;
        std::uint32_t srcForm = 0;
        std::string   tgtPlugin;
        std::uint32_t tgtForm = 0;

        bool beforeEquip = false;
        bool beforeUnequip = false;
        bool afterEquip = false;
        bool afterUnequip = false;

        std::uint32_t bodyMask = 0;
    };

    struct StepChain
    {
        std::shared_ptr<const SubProfile> base;  // rules come from the first [Rules] section
        std::vector<StepData>             steps;
    };

    bool IsStepMode(const std::string& path)
    {
        std::ifstream file(path);
        std::string   line;
        while (std::getline(file, line)) {
            line = Trim(line);
            if (line.empty() || line[0] == ';' || line[0] == '#')
                continue;
            if (line[0] == '[')
                return ToLower(line).starts_with("[step");
        }
        return false;
    }

    bool IsTrue(const std::string& v)
    {
        const auto t = ToLower(v);
        return t == "true" || t == "1" || t == "yes";
    }

    void RunStep(std::shared_ptr<const StepChain> chain, std::size_t index)
    {
        if (index >= chain->steps.size())
            return;

        const auto& step = chain->steps[index];
        auto* sourceRef = ResolveREFR(step.srcPlugin, step.srcForm);
        auto* targetRef = ResolveREFR(step.tgtPlugin, step.tgtForm);
        if (!sourceRef || !targetRef) {
            LogRes("Step " + std::to_string(index + 1) + ": source or target not found (" + step.srcPlugin + " / " + step.tgtPlugin + "), chain stopped");
            return;
        }

        auto* actorSource = sourceRef->As<RE::Actor>();
        auto* actorTarget = targetRef->As<RE::Actor>();

        if (step.beforeUnequip && actorSource)
            UnequipByMask(actorSource, step.bodyMask);
        if (step.beforeEquip && actorSource)
            EquipMovedByMask(actorSource, sourceRef, step.bodyMask);

        const auto moved = MoveMatching(sourceRef, targetRef, chain->base->rules, MakeCallbacks());
        LogSP("Step " + std::to_string(index + 1) + ": moved " + std::to_string(moved));

        if (step.afterUnequip && actorTarget)
            UnequipByMask(actorTarget, step.bodyMask);
        if (step.afterEquip && actorTarget)
            EquipMovedByMask(actorTarget, targetRef, step.bodyMask);

        // next step on the next frame, on the main thread
        if (index + 1 < chain->steps.size()) {
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([chain, index]() {
                    std::scoped_lock guard(RunLock());
                    RunStep(chain, index + 1);
                });
            }
        }
    }

    bool ExecuteStepMode(const std::string& path)
    {
        auto base = Get(path);
        if (!base)
            return false;

        std::ifstream file(path);
        if (!file.is_open())
            return false;

        auto chain = std::make_shared<StepChain>();
        chain->base = base;

        StepData    current;
        bool        hasStep = false;
        std::string section;
        std::string line;

        while (std::getline(file, line)) {
            line = Trim(line);
            if (line.empty() || line[0] == ';' || line[0] == '#')
                continue;

            if (line[0] == '[') {
                const auto lower = ToLower(line);
                if (lower.starts_with("[step")) {
                    if (hasStep)
                        chain->steps.push_back(current);
                    current = StepData{};
                    hasStep = true;
                    section.clear();
                } else {
                    section = lower;
                }
                continue;
            }
            if (!hasStep)
                continue;

            const auto eq = line.find('=');
            const std::string key = eq == std::string::npos ? std::string() : ToLower(Trim(line.substr(0, eq)));
            const std::string val = eq == std::string::npos ? line : Trim(line.substr(eq + 1));

            if (section == "[source]") {
                if (key == "plugin") current.srcPlugin = val;
                else if (key == "formid") current.srcForm = std::strtoul(val.c_str(), nullptr, 0);
            } else if (section == "[target]") {
                if (key == "plugin") current.tgtPlugin = val;
                else if (key == "formid") current.tgtForm = std::strtoul(val.c_str(), nullptr, 0);
            } else if (section == "[before]") {
                if (key == "equip") current.beforeEquip = IsTrue(val);
                else if (key == "unequip") current.beforeUnequip = IsTrue(val);
            } else if (section == "[after]") {
                if (key == "equip") current.afterEquip = IsTrue(val);
                else if (key == "unequip") current.afterUnequip = IsTrue(val);
            } else if (section == "[bodyparts]") {
                current.bodyMask |= ParseBodyParts(val);
            }
        }
        if (hasStep)
            chain->steps.push_back(current);

        if (chain->steps.empty())
            return false;

        LogSP("Step mode: " + path + " (" + std::to_string(chain->steps.size()) + " steps)");
        RunStep(chain, 0);
        return true;
    }
}

// =====================================================
// PUBLIC ENTRY POINTS
// =====================================================

bool MoveOneSubProfile(const std::string& profile, const std::string& subProfile)
{
    const std::string path = SubConfigPath(profile, subProfile);

    if (IsStepMode(path))
        return ExecuteStepMode(path);

    auto sp = Get(path);
    if (!sp) {
        LogRes("Subprofile not found: " + path);
        return false;
    }
    if (!sp->hasSource || !sp->hasTarget) {
        LogRes("Subprofile missing [Source] or [Target] Plugin/FormID: " + path);
        return false;
    }

    auto* sourceRef = ResolveREFR(sp->sourcePlugin, sp->sourceFormID);
    auto* targetRef = ResolveREFR(sp->targetPlugin, sp->targetFormID);
    if (!sourceRef || !targetRef) {
        LogRes("Source or target reference not found: " + path);
        return false;
    }

    const auto moved = MoveMatching(sourceRef, targetRef, sp->rules, MakeCallbacks());
    LogSP(profile + " :: " + subProfile + " moved " + std::to_string(moved));
    return true;
}

bool MoveAllInternal(const std::string& profile)
{
    std::string subList;
    if (!ReadIniString(MainConfigPath(profile), "General", "SubProfiles", subList)) {
        LogRes("Main config missing [General] SubProfiles: " + MainConfigPath(profile));
        return false;
    }
    for (auto& sub : SplitCSV(subList))
        MoveOneSubProfile(profile, sub);
    return true;
}

bool MoveMultipleInternal(const std::string& profile, const std::vector<std::string>& subs)
{
    for (auto& sub : subs)
        MoveOneSubProfile(profile, sub);
    return true;
}
