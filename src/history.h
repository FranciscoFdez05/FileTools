#pragma once
#include "common.h"

// The latest results, newest first, remembered across sessions.
constexpr size_t kMaxRecent = 10;
void AddRecent(const std::vector<fs::path>& outputs);
std::vector<fs::path> RecentResults();  // only those that still exist
void ClearRecent();
