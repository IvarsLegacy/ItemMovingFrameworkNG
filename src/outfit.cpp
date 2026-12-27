#include "pch.h"
#include "outfit.h"
#include "RuleEngine.h"

#ifdef GetObject
#    undef GetObject
#endif

using namespace RuleEngine;

namespace
{
    constexpr std::uint32_t kArmorBits = 0x0FFFFFFF;  // biped slots, without the weapon flags

    const RE::BGSEquipSlot* LeftHandSlot()
    {
        auto* dom = RE::BGSDefaultObjectManager::GetSingleton();
        return dom ? dom->GetObject<RE::BGSEquipSlot>(RE::DEFAULT_OBJECTS::kLeftHandEquip) : nullptr;
    }

    const RE::BGSEquipSlot* RightHandSlot()
    {
        auto* dom = RE::BGSDefaultObjectManager::GetSingleton();
        return dom ? dom->GetObject<RE::BGSEquipSlot>(RE::DEFAULT_OBJECTS::kRightHandEquip) : nullptr;
    }

    bool IsOneHanded(RE::TESObjectWEAP* w)
    {
        return w && (w->IsOneHandedSword() || w->IsOneHandedDagger() || w->IsOneHandedAxe() ||
                        w->IsOneHandedMace() || w->IsStaff());
    }
}

std::uint32_t ParseBodyParts(const std::string& input)
{
    std::uint32_t mask = 0;
    for (auto& p : SplitCSV(input)) {
        const auto t = ToLower(p);
        if (t == "head") mask |= OutfitSlots::Head;
        else if (t == "body") mask |= OutfitSlots::Body;
        else if (t == "hands") mask |= OutfitSlots::Hands;
        else if (t == "feet") mask |= OutfitSlots::Feet;
        else if (t == "allarmor") mask |= OutfitSlots::AllArmor;
        else if (t == "shield") mask |= OutfitSlots::Shield;
        else if (t == "weaponright") mask |= OutfitSlots::WeaponRight;
        else if (t == "weaponleft") mask |= OutfitSlots::WeaponLeft;
    }
    return mask;
}

void UnequipByMask(RE::Actor* actor, std::uint32_t mask)
{
    auto* equipMgr = RE::ActorEquipManager::GetSingleton();
    if (!actor || !equipMgr || mask == 0)
        return;

    auto inv = actor->GetInventory();
    for (auto& [bound, data] : inv) {
        auto* entry = data.second.get();
        if (!bound || !entry || !entry->extraLists)
            continue;

        auto* armor = bound->As<RE::TESObjectARMO>();
        auto* weap = bound->As<RE::TESObjectWEAP>();
        if (!armor && !weap)
            continue;

        for (auto* x : *entry->extraLists) {
            if (!x)
                continue;
            const bool right = x->HasType(RE::ExtraDataType::kWorn);
            const bool left = x->HasType(RE::ExtraDataType::kWornLeft);
            if (!right && !left)
                continue;

            bool hit = false;
            const RE::BGSEquipSlot* slot = nullptr;
            if (armor) {
                hit = (static_cast<std::uint32_t>(armor->GetSlotMask()) & mask & kArmorBits) != 0;
            } else if (right && (mask & OutfitSlots::WeaponRight)) {
                hit = true;
                slot = RightHandSlot();
            } else if (left && (mask & OutfitSlots::WeaponLeft)) {
                hit = true;
                slot = LeftHandSlot();
            }

            if (hit)
                equipMgr->UnequipObject(actor, bound, x, 1, slot, true, false, false, true, nullptr);
        }
    }
}

void EquipMovedByMask(RE::Actor* actor, RE::TESObjectREFR* sourceRef, std::uint32_t mask)
{
    auto* equipMgr = RE::ActorEquipManager::GetSingleton();
    if (!actor || !sourceRef || !equipMgr || mask == 0)
        return;

    std::uint32_t usedArmorSlots = 0;  // one piece per slot, the first one wins
    bool          rightDone = false;
    bool          leftDone = false;

    auto inv = sourceRef->GetInventory();
    for (auto& [bound, data] : inv) {
        if (!bound || data.first <= 0)
            continue;

        if (auto* armor = bound->As<RE::TESObjectARMO>()) {
            const auto slots = static_cast<std::uint32_t>(armor->GetSlotMask()) & kArmorBits;
            if ((slots & mask) == 0 || (slots & usedArmorSlots) != 0)
                continue;
            usedArmorSlots |= slots;
            equipMgr->EquipObject(actor, armor, nullptr, 1, nullptr, true, true, false, true);
            continue;
        }

        if (auto* weap = bound->As<RE::TESObjectWEAP>()) {
            if ((mask & OutfitSlots::WeaponRight) && !rightDone) {
                rightDone = true;
                // a two-handed weapon also fills the left hand
                if (!IsOneHanded(weap))
                    leftDone = true;
                equipMgr->EquipObject(actor, weap, nullptr, 1, RightHandSlot(), true, true, false, true);
                continue;
            }
            if ((mask & OutfitSlots::WeaponLeft) && !leftDone && IsOneHanded(weap)) {
                leftDone = true;
                equipMgr->EquipObject(actor, weap, nullptr, 1, LeftHandSlot(), true, true, false, true);
            }
        }
    }
}
