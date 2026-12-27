#pragma once
#include <string>

extern bool g_dbgGeneral;
extern bool g_dbgSubProfiles;
extern bool g_dbgRules;
extern bool g_dbgItemsMoved;
extern bool g_dbgItemsBlocked;
extern bool g_dbgResolve;

void SetupLog();
void LoadPluginINI();

void LogG(const std::string& msg);
void LogSP(const std::string& msg);
void LogRules(const std::string& msg);
void LogMove(const std::string& msg);
void LogBlock(const std::string& msg);
void LogRes(const std::string& msg);