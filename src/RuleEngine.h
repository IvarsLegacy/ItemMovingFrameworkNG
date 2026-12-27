#pragma once

// Shared rule engine for ItemMovingFrameworkNG and AutoSortingFrameworkNG.
// Copyright (C) 2026 lencevioX. Licensed under the GNU General Public License v3.0.
//
// Rules are read from the subprofile INI once and "compiled": form strings become
// FormIDs, keyword EditorIDs become keyword pointers, names are lower-cased.
// The compiled result is cached per file and rebuilt only when the file changes,
// so a trigger costs one file-time check instead of dozens of INI reads and
// thousands of form lookups.

#include <RE/Skyrim.h>

#ifndef NOMINMAX
#    define NOMINMAX
#endif
#include <Windows.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace RuleEngine
{
    // =====================================================
    // STRINGS / INI
    // =====================================================

    inline std::string Trim(std::string s)
    {
        auto notSpace = [](unsigned char c) { return !std::isspace(c); };
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
        s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
        return s;
    }

    inline std::string ToLower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    inline std::vector<std::string> Split(const std::string& input, char sep)
    {
        std::vector<std::string> out;
        std::stringstream ss(input);
        std::string item;
        while (std::getline(ss, item, sep)) {
            item = Trim(item);
            if (!item.empty())
                out.push_back(std::move(item));
        }
        return out;
    }

    inline std::vector<std::string> SplitCSV(const std::string& input) { return Split(input, ','); }

    inline bool ReadIniString(const std::string& path, const char* section, const char* key, std::string& out)
    {
        // Long rule lists are allowed (the old 2 KB buffer could cut them off).
        std::string buf(32767, '\0');
        const DWORD n = GetPrivateProfileStringA(section, key, "", buf.data(), static_cast<DWORD>(buf.size()), path.c_str());
        buf.resize(n);
        out = Trim(std::move(buf));
        return !out.empty();
    }

    inline int ReadIniInt(const std::string& path, const char* section, const char* key, int defVal)
    {
        return static_cast<int>(GetPrivateProfileIntA(section, key, defVal, path.c_str()));
    }

    // =====================================================
    // FORM LOOKUP
    // =====================================================

    // Local FormID inside a plugin. Works for ESM/ESP/ESL and ignores a load-order
    // byte if someone wrote the full runtime ID.
    inline RE::TESForm* LookupLocalForm(std::uint32_t localID, const std::string& plugin)
    {
        auto* handler = RE::TESDataHandler::GetSingleton();
        if (!handler || plugin.empty())
            return nullptr;
        return handler->LookupForm(localID, plugin);
    }

    inline RE::TESObjectREFR* ResolveREFR(const std::string& plugin, std::uint32_t localID)
    {
        auto* form = LookupLocalForm(localID, plugin);
        return form ? form->As<RE::TESObjectREFR>() : nullptr;
    }

    // "0x123456~SomeMod.esp" or "123456~SomeMod.esp"
    inline RE::TESForm* ResolveFormString(const std::string& entry)
    {
        const auto pos = entry.find('~');
        if (pos == std::string::npos)
            return nullptr;
        const std::uint32_t localID = std::strtoul(Trim(entry.substr(0, pos)).c_str(), nullptr, 0);
        return LookupLocalForm(localID, Trim(entry.substr(pos + 1)));
    }

    inline RE::BGSKeyword* LookupKeyword(const std::string& edid)
    {
        auto* form = RE::TESForm::LookupByEditorID(edid);
        return form ? form->As<RE::BGSKeyword>() : nullptr;
    }

    inline bool ParseFormType(const std::string& type, RE::FormType& out)
    {
        static const std::unordered_map<std::string, RE::FormType> map = {
            { "armor", RE::FormType::Armor },
            { "weapon", RE::FormType::Weapon },
            { "ammo", RE::FormType::Ammo },
            { "ingredient", RE::FormType::Ingredient },
            { "alchemyitem", RE::FormType::AlchemyItem },
            { "potion", RE::FormType::AlchemyItem },
            { "ingestible", RE::FormType::AlchemyItem },
            { "scroll", RE::FormType::Scroll },
            { "book", RE::FormType::Book },
            { "note", RE::FormType::Book },
            { "key", RE::FormType::KeyMaster },
            { "soulgem", RE::FormType::SoulGem },
            { "misc", RE::FormType::Misc },
            { "light", RE::FormType::Light },
            { "activator", RE::FormType::Activator },
            { "container", RE::FormType::Container },
            { "npc", RE::FormType::NPC },
            { "flora", RE::FormType::Flora },
        };
        const auto it = map.find(ToLower(type));
        if (it == map.end())
            return false;
        out = it->second;
        return true;
    }

    // =====================================================
    // INVENTORY HELPERS
    // =====================================================

    inline bool ExtraListIsEquipped(RE::ExtraDataList* x)
    {
        return x && (x->HasType(RE::ExtraDataType::kWorn) || x->HasType(RE::ExtraDataType::kWornLeft));
    }

    inline bool ExtraListIsHotkeyed(RE::ExtraDataList* x)
    {
        return x && x->HasType(RE::ExtraDataType::kHotkey);
    }

    inline std::int32_t ExtraListCount(RE::ExtraDataList* x)
    {
        if (!x)
            return 1;
        auto* c = x->GetByType<RE::ExtraCount>();
        return c ? c->count : 1;
    }

    inline bool IsEnchanted(RE::TESForm* form, RE::InventoryEntryData* entry)
    {
        if (entry && entry->extraLists) {
            for (auto* x : *entry->extraLists) {
                if (x && x->HasType(RE::ExtraDataType::kEnchantment))
                    return true;
            }
        }
        if (auto* armo = form->As<RE::TESObjectARMO>())
            return armo->formEnchanting != nullptr;
        if (auto* weap = form->As<RE::TESObjectWEAP>())
            return weap->formEnchanting != nullptr;
        return false;
    }

    // =====================================================
    // COMPILED SUBPROFILE
    // =====================================================

    struct Rules
    {
        int  maxItems = -1;   // -1 = unlimited
        int  enchanted = -1;  // -1 ignore, 0 non-enchanted only, 1 enchanted only
        bool skipEquipped = true;
        bool skipHotkey = true;

        // forms
        bool                              hasIncludeForms = false;
        std::unordered_set<RE::FormID>    includeForms;
        std::unordered_set<RE::FormID>    excludeForms;
        std::unordered_set<RE::FormID>    addForms;

        // keywords (include: ALL must match; an unknown keyword can never match)
        bool                              includeKeywordMissing = false;
        std::vector<RE::BGSKeyword*>      includeKeywords;
        std::vector<RE::BGSKeyword*>      excludeKeywords;
        std::vector<RE::BGSKeyword*>      addKeywords;

        // names, lower-case (include: ALL must match)
        std::vector<std::string>          includeNames;  // without the soul gem tokens
        std::vector<std::string>          excludeNames;  // incl. tokens, as before
        std::vector<std::string>          addNames;
        bool                              gemWantEmpty = false;
        bool                              gemWantFilled = false;
        bool                              gemExcludeEmpty = false;
        bool                              gemExcludeFilled = false;

        // form types (include: ALL must match; an unknown type can never match)
        bool                              includeTypeMissing = false;
        std::vector<RE::FormType>         includeTypes;

        bool HasInclude() const
        {
            return hasIncludeForms || includeKeywordMissing || !includeKeywords.empty() ||
                   !includeNames.empty() || gemWantEmpty || gemWantFilled ||
                   includeTypeMissing || !includeTypes.empty();
        }

        // lowerName: lower-cased display name of the form (computed once per item)
        bool Matches(RE::TESForm* form, RE::InventoryEntryData* entry, const std::string& lowerName) const
        {
            if (!form)
                return false;

            if (enchanted != -1) {
                const bool ench = IsEnchanted(form, entry);
                if (enchanted == 1 && !ench) return false;
                if (enchanted == 0 && ench) return false;
            }

            const auto id = form->GetFormID();
            auto* kwForm = form->As<RE::BGSKeywordForm>();
            auto hasKw = [&](RE::BGSKeyword* kw) { return kwForm && kw && kwForm->HasKeyword(kw); };
            auto hasName = [&](const std::string& part) { return !lowerName.empty() && lowerName.find(part) != std::string::npos; };

            // EXCLUDE: any match blocks
            if (excludeForms.contains(id))
                return false;
            for (auto* kw : excludeKeywords)
                if (hasKw(kw)) return false;
            for (auto& n : excludeNames)
                if (hasName(n)) return false;

            auto* gem = form->Is(RE::FormType::SoulGem) ? form->As<RE::TESSoulGem>() : nullptr;
            const bool gemEmpty = gem && gem->GetContainedSoul() == RE::SOUL_LEVEL::kNone;
            if (gem && ((gemExcludeEmpty && gemEmpty) || (gemExcludeFilled && !gemEmpty)))
                return false;

            if (!HasInclude())
                return true;

            // INCLUDE: all conditions must pass
            bool includePass = true;
            if (hasIncludeForms && !includeForms.contains(id))
                includePass = false;
            if (includePass && includeKeywordMissing)
                includePass = false;
            for (auto* kw : includeKeywords)
                if (includePass && !hasKw(kw)) includePass = false;
            if (includePass && includeTypeMissing)
                includePass = false;
            for (auto t : includeTypes)
                if (includePass && !form->Is(t)) includePass = false;
            if (includePass && gem) {
                if (gemWantEmpty && gemWantFilled) includePass = false;
                else if (gemWantEmpty && !gemEmpty) includePass = false;
                else if (gemWantFilled && gemEmpty) includePass = false;
            }
            for (auto& n : includeNames)
                if (includePass && !hasName(n)) includePass = false;

            if (includePass)
                return true;

            // ADD: any match lets the item through even if INCLUDE failed
            if (addForms.contains(id))
                return true;
            for (auto* kw : addKeywords)
                if (hasKw(kw)) return true;
            for (auto& n : addNames)
                if (hasName(n)) return true;
            return false;
        }
    };

    struct SubProfile
    {
        bool          valid = false;
        std::string   path;

        std::string   sourcePlugin;
        std::uint32_t sourceFormID = 0;
        bool          hasSource = false;

        std::string   targetPlugin;
        std::uint32_t targetFormID = 0;  // [Target] FormID (IMF) or ChestFormID (ASF)
        bool          hasTarget = false;

        Rules         rules;
    };

    inline void FillForms(const std::string& csv, std::unordered_set<RE::FormID>& out)
    {
        for (auto& s : SplitCSV(csv))
            if (auto* f = ResolveFormString(s))
                out.insert(f->GetFormID());
    }

    inline void FillKeywords(const std::string& csv, std::vector<RE::BGSKeyword*>& out, bool* missing = nullptr)
    {
        for (auto& s : SplitCSV(csv)) {
            if (auto* kw = LookupKeyword(s))
                out.push_back(kw);
            else if (missing)
                *missing = true;
        }
    }

    inline SubProfile Compile(const std::string& path)
    {
        SubProfile sp;
        sp.path = path;

        std::string tmp;
        if (ReadIniString(path, "Source", "Plugin", sp.sourcePlugin) && ReadIniString(path, "Source", "FormID", tmp)) {
            sp.sourceFormID = std::strtoul(tmp.c_str(), nullptr, 0);
            sp.hasSource = true;
        }
        if (ReadIniString(path, "Target", "Plugin", sp.targetPlugin) &&
            (ReadIniString(path, "Target", "FormID", tmp) || ReadIniString(path, "Target", "ChestFormID", tmp))) {
            sp.targetFormID = std::strtoul(tmp.c_str(), nullptr, 0);
            sp.hasTarget = true;
        }

        auto& r = sp.rules;
        r.maxItems = ReadIniInt(path, "Rules", "MaxItems", -1);
        r.enchanted = ReadIniInt(path, "Rules", "Enchanted", -1);
        r.skipEquipped = ReadIniInt(path, "Rules", "SkipEquipped", 1) != 0;
        r.skipHotkey = ReadIniInt(path, "Rules", "SkipHotkey", 1) != 0;

        if (ReadIniString(path, "Rules", "IncludeForms", tmp)) {
            r.hasIncludeForms = !SplitCSV(tmp).empty();
            FillForms(tmp, r.includeForms);
        }
        if (ReadIniString(path, "Rules", "ExcludeForms", tmp)) FillForms(tmp, r.excludeForms);
        if (ReadIniString(path, "Rules", "AddForms", tmp)) FillForms(tmp, r.addForms);

        if (ReadIniString(path, "Rules", "IncludeKeywords", tmp)) FillKeywords(tmp, r.includeKeywords, &r.includeKeywordMissing);
        if (ReadIniString(path, "Rules", "ExcludeKeywords", tmp)) FillKeywords(tmp, r.excludeKeywords);
        if (ReadIniString(path, "Rules", "AddKeywords", tmp)) FillKeywords(tmp, r.addKeywords);

        if (ReadIniString(path, "Rules", "IncludeNameContains", tmp)) {
            for (auto& s : SplitCSV(tmp)) {
                auto t = ToLower(s);
                if (t == "empty") r.gemWantEmpty = true;
                else if (t == "filled") r.gemWantFilled = true;
                else r.includeNames.push_back(std::move(t));
            }
        }
        if (ReadIniString(path, "Rules", "ExcludeNameContains", tmp)) {
            for (auto& s : SplitCSV(tmp)) {
                auto t = ToLower(s);
                if (t == "empty") r.gemExcludeEmpty = true;
                if (t == "filled") r.gemExcludeFilled = true;
                r.excludeNames.push_back(std::move(t));
            }
        }
        if (ReadIniString(path, "Rules", "AddNameContains", tmp))
            for (auto& s : SplitCSV(tmp)) r.addNames.push_back(ToLower(s));

        if (ReadIniString(path, "Rules", "IncludeFormTypes", tmp)) {
            for (auto& s : SplitCSV(tmp)) {
                RE::FormType t{};
                if (ParseFormType(s, t)) r.includeTypes.push_back(t);
                else r.includeTypeMissing = true;
            }
        }

        sp.valid = true;
        return sp;
    }

    // Cached access. Returns nullptr if the file does not exist.
    inline std::shared_ptr<const SubProfile> Get(const std::string& path)
    {
        struct Entry
        {
            std::filesystem::file_time_type    time;
            std::shared_ptr<const SubProfile>  sp;
        };
        static std::mutex                             lock;
        static std::unordered_map<std::string, Entry> cache;

        std::error_code ec;
        const auto time = std::filesystem::last_write_time(path, ec);
        if (ec)
            return nullptr;

        std::scoped_lock guard(lock);
        if (auto it = cache.find(path); it != cache.end() && it->second.time == time)
            return it->second.sp;

        auto sp = std::make_shared<const SubProfile>(Compile(path));
        cache[path] = { time, sp };
        return sp;
    }

    // =====================================================
    // MOVE
    // =====================================================

    struct MoveCallbacks
    {
        std::function<void(const char* reason, RE::TESForm* form)> blocked;
        std::function<void(RE::TESForm* form, std::int32_t count)> moved;
    };

    // Moves every matching stack from src to dst. Quest items never move;
    // equipped / hotkeyed instances stay if the rules say so.
    // Returns the number of items moved.
    inline std::int32_t MoveMatching(RE::TESObjectREFR* src, RE::TESObjectREFR* dst, const Rules& rules, const MoveCallbacks& cb = {})
    {
        if (!src || !dst)
            return 0;

        struct Pending
        {
            RE::TESBoundObject* bound;
            RE::TESForm*        form;
            std::int32_t        count;
        };
        std::vector<Pending> pending;

        auto inv = src->GetInventory();
        pending.reserve(inv.size());

        for (auto& [bound, data] : inv) {
            if (!bound)
                continue;
            auto* entry = data.second.get();
            if (!entry)
                continue;

            const char* nm = bound->GetName();
            const std::string lowerName = nm ? ToLower(nm) : std::string();

            if (!rules.Matches(bound, entry, lowerName)) {
                if (cb.blocked) cb.blocked("NoMatch", bound);
                continue;
            }
            if (entry->IsQuestObject()) {
                if (cb.blocked) cb.blocked("QuestItem", bound);
                continue;
            }

            const std::int32_t total = data.first;
            if (total <= 0)
                continue;

            std::int32_t protectedCount = 0;
            if (entry->extraLists && (rules.skipEquipped || rules.skipHotkey)) {
                for (auto* x : *entry->extraLists) {
                    const bool eq = rules.skipEquipped && ExtraListIsEquipped(x);
                    const bool hk = rules.skipHotkey && ExtraListIsHotkeyed(x);
                    if (eq || hk) {
                        protectedCount += ExtraListCount(x);
                        if (cb.blocked) cb.blocked(eq ? "EquippedProtected" : "HotkeyProtected", bound);
                    }
                }
            }

            const std::int32_t count = total - (std::min)(protectedCount, total);
            if (count <= 0) {
                if (cb.blocked) cb.blocked("AllProtected", bound);
                continue;
            }
            pending.push_back({ bound, bound, count });
        }

        std::int32_t movedTotal = 0;
        for (auto& p : pending) {
            std::int32_t count = p.count;
            if (rules.maxItems >= 0) {
                const std::int32_t remaining = rules.maxItems - movedTotal;
                if (remaining <= 0)
                    break;
                count = (std::min)(count, remaining);
            }
            src->RemoveItem(p.bound, count, RE::ITEM_REMOVE_REASON::kRemove, nullptr, dst);
            movedTotal += count;
            if (cb.moved) cb.moved(p.form, count);
        }
        return movedTotal;
    }

    inline std::string NameOf(RE::TESForm* form)
    {
        const char* nm = form ? form->GetName() : nullptr;
        return (nm && *nm) ? std::string(nm) : std::string("<noname>");
    }
}
