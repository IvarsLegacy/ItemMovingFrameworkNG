#pragma once
#include <RE/Skyrim.h>
#include <cstdint>
#include <string>

// [BodyParts] names: Head, Body, Hands, Feet, AllArmor, Shield, WeaponRight, WeaponLeft
namespace OutfitSlots
{
    constexpr std::uint32_t Head = 0x00000001;
    constexpr std::uint32_t Body = 0x00000004;
    constexpr std::uint32_t Hands = 0x00000008;
    constexpr std::uint32_t Feet = 0x00000080;
    constexpr std::uint32_t Shield = 0x00000200;
    constexpr std::uint32_t AllArmor = Head | Body | Hands | Feet;

    constexpr std::uint32_t WeaponRight = 0x10000000;  // internal flag
    constexpr std::uint32_t WeaponLeft = 0x20000000;   // internal flag
}

std::uint32_t ParseBodyParts(const std::string& csv);

void UnequipByMask(RE::Actor* actor, std::uint32_t mask);
void EquipMovedByMask(RE::Actor* actor, RE::TESObjectREFR* sourceRef, std::uint32_t mask);
