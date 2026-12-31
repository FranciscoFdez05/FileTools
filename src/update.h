#pragma once
#include "common.h"

constexpr wchar_t kReleasesUrl[] = L"https://github.com/FranciscoFdez05/FileTools/releases/latest";

// Asks GitHub for the latest release, at most once a day and only if the setting is on, and posts `message` to `hwnd`
// (lParam: std::wstring* to delete, the version) when it is newer than this one. Each version is announced once.
void CheckForUpdates(HWND hwnd, UINT message);
// True if version `a` ("1.10.0", "v1.2") is newer than `b`.
bool IsNewerVersion(const std::string& a, const std::string& b);
