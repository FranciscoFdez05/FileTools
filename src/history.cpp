#include "history.h"

namespace {
constexpr wchar_t kSettingName[] = L"RecentResults";
constexpr wchar_t kSeparator = L'|';  // not allowed in Windows paths

std::vector<fs::path> Load() {
    std::vector<fs::path> paths;
    std::wstring all = ReadSettingString(kSettingName);
    for (size_t at = 0; at < all.size();) {
        size_t end = std::min(all.find(kSeparator, at), all.size());
        if (end > at) paths.emplace_back(all.substr(at, end - at));
        at = end + 1;
    }
    return paths;
}
}  // namespace

void AddRecent(const std::vector<fs::path>& outputs) {
    if (outputs.empty()) return;
    std::vector<fs::path> list(outputs.begin(), outputs.begin() + std::min(outputs.size(), kMaxRecent));
    for (auto& p : Load())
        if (list.size() < kMaxRecent && std::find(list.begin(), list.end(), p) == list.end()) list.push_back(p);
    std::wstring all;
    for (const auto& p : list) all += (all.empty() ? L"" : std::wstring(1, kSeparator)) + p.wstring();
    WriteSettingString(kSettingName, all);
}

std::vector<fs::path> RecentResults() {
    std::vector<fs::path> list = Load();
    std::error_code ec;
    std::erase_if(list, [&](const fs::path& p) { return !fs::exists(p, ec); });
    return list;
}

void ClearRecent() { WriteSettingString(kSettingName, L""); }
