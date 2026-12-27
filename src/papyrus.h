#pragma once

#include <RE/Skyrim.h>
#include <mutex>

bool RegisterPapyrus(RE::BSScript::IVirtualMachine* vm);

// Serialises every move (Papyrus calls and queued outfit steps).
std::mutex& RunLock();
