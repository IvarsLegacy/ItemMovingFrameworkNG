// ItemMovingFrameworkNG - rule-based item transfers between references.
// Copyright (C) 2026 lencevioX
//
// This program is free software: you can redistribute it and/or modify it under
// the terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later version.
// This program is distributed WITHOUT ANY WARRANTY. See LICENSE for details.

#include "pch.h"

#include "logging.h"
#include "papyrus.h"

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);
    SetupLog();
    LoadPluginINI();

    if (auto* papyrus = SKSE::GetPapyrusInterface(); papyrus && papyrus->Register(RegisterPapyrus))
        spdlog::info("Papyrus functions registered.");
    else
        spdlog::error("Papyrus interface not available, functions NOT registered.");

    spdlog::info("ItemMovingFrameworkNG {} loaded.", Plugin::VERSION.string());
    return true;
}
