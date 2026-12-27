#pragma once

#include <string>
#include <vector>

bool MoveOneSubProfile(const std::string& profile,
                       const std::string& subProfile);

bool MoveAllInternal(const std::string& profile);

bool MoveMultipleInternal(const std::string& profile,
                          const std::vector<std::string>& subs);