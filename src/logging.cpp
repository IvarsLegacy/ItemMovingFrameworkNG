#include "pch.h"
#include "logging.h"
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <Windows.h>
#include <spdlog/spdlog.h>

constexpr auto PLUGIN_NAME = "ItemMovingFrameworkNG";

bool g_dbgGeneral = false;
bool g_dbgSubProfiles = false;
bool g_dbgRules = false;
bool g_dbgItemsMoved = false;
bool g_dbgItemsBlocked = false;
bool g_dbgResolve = false;

void SetupLog()
{
    auto logsPath = SKSE::log::log_directory();
    if (!logsPath) {
        SKSE::stl::report_and_fail("Failed to find log directory");
    }

    *logsPath /= "ItemMovingFrameworkNG.log";

    auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(logsPath->string(), true);
    auto logger = std::make_shared<spdlog::logger>(PLUGIN_NAME, sink);

    logger->set_pattern("[%H:%M:%S] [%l] %v");
    logger->set_level(spdlog::level::info);
    logger->flush_on(spdlog::level::info);

    spdlog::register_logger(logger);
    spdlog::set_default_logger(logger);

    spdlog::info("=== ItemMovingFrameworkNG Logger Initialized ===");
}

void LoadPluginINI()
{
    const char* ini = "Data\\SKSE\\Plugins\\ItemMovingFrameworkNG.ini";

    g_dbgGeneral      = GetPrivateProfileIntA("Debug", "General",      0, ini) != 0;
    g_dbgSubProfiles  = GetPrivateProfileIntA("Debug", "SubProfiles",  0, ini) != 0;
    g_dbgRules        = GetPrivateProfileIntA("Debug", "Rules",        0, ini) != 0;
    g_dbgItemsMoved   = GetPrivateProfileIntA("Debug", "ItemsMoved",   0, ini) != 0;
    g_dbgItemsBlocked = GetPrivateProfileIntA("Debug", "ItemsBlocked", 0, ini) != 0;
    g_dbgResolve      = GetPrivateProfileIntA("Debug", "Resolve",      0, ini) != 0;

    LogG(std::string("INI loaded. General=") + (g_dbgGeneral ? "1" : "0") +
        " SubProfiles=" + (g_dbgSubProfiles ? "1" : "0") +
        " Rules=" + (g_dbgRules ? "1" : "0") +
        " ItemsMoved=" + (g_dbgItemsMoved ? "1" : "0") +
        " ItemsBlocked=" + (g_dbgItemsBlocked ? "1" : "0") +
        " Resolve=" + (g_dbgResolve ? "1" : "0"));
}

void LogG(const std::string& msg)
{
    if (g_dbgGeneral) {
        spdlog::info(std::string("[GEN] ") + msg);
    }
}

void LogSP(const std::string& msg)
{
    if (g_dbgSubProfiles) {
        spdlog::info(std::string("[SUB] ") + msg);
    }
}

void LogRules(const std::string& msg)
{
    if (g_dbgRules) {
        spdlog::info(std::string("[RULES] ") + msg);
    }
}

void LogMove(const std::string& msg)
{
    if (g_dbgItemsMoved) {
        spdlog::info(std::string("[MOVE] ") + msg);
    }
}

void LogBlock(const std::string& msg)
{
    if (g_dbgItemsBlocked) {
        spdlog::info(std::string("[BLOCK] ") + msg);
    }
}

void LogRes(const std::string& msg)
{
    if (g_dbgResolve) {
        spdlog::info(std::string("[RESOLVE] ") + msg);
    }
}