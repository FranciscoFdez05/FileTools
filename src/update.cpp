#include "update.h"

#include <winhttp.h>

#include <memory>
#include <thread>

namespace {

struct HandleCloser {
    void operator()(void* h) const { WinHttpCloseHandle(h); }
};
using Handle = std::unique_ptr<void, HandleCloser>;

// Sends nothing about the user or the computer. Empty on any failure.
std::string DownloadLatest() {
    Handle session(WinHttpOpen(L"FileTools", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    if (!session) return {};
    WinHttpSetTimeouts(session.get(), 10000, 10000, 10000, 10000);
    Handle connection(WinHttpConnect(session.get(), L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection) return {};
    Handle request(WinHttpOpenRequest(connection.get(), L"GET", L"/repos/FranciscoFdez05/FileTools/releases/latest", nullptr,
                                      nullptr, nullptr, WINHTTP_FLAG_SECURE));
    if (!request || !WinHttpSendRequest(request.get(), L"Accept: application/vnd.github+json\r\n", DWORD(-1), nullptr, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.get(), nullptr))
        return {};
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size,
                             nullptr) ||
        status != 200)
        return {};
    std::string body;
    char buf[8192];
    for (DWORD n = 0; body.size() < (1 << 20) && WinHttpReadData(request.get(), buf, sizeof(buf), &n) && n;) body.append(buf, n);
    return body;
}

// Value of "tag_name" if it looks like a version, else empty.
std::string TagName(const std::string& json) {
    size_t at = json.find("\"tag_name\"");
    if (at == std::string::npos || (at = json.find(':', at)) == std::string::npos) return {};
    size_t a = json.find('"', at), b = a == std::string::npos ? a : json.find('"', a + 1);
    if (b == std::string::npos) return {};
    std::string tag = json.substr(a + 1, b - a - 1);
    if (!tag.empty() && (tag[0] == 'v' || tag[0] == 'V')) tag.erase(0, 1);
    return tag.empty() || tag.size() > 20 || tag.find_first_not_of("0123456789.") != std::string::npos ? "" : tag;
}

}  // namespace

bool IsNewerVersion(const std::string& a, const std::string& b) {
    int va[4] = {}, vb[4] = {};
    auto parse = [](const std::string& s, int* v) {
        sscanf_s(s.c_str() + (!s.empty() && (s[0] == 'v' || s[0] == 'V')), "%d.%d.%d.%d", &v[0], &v[1], &v[2], &v[3]);
    };
    parse(a, va);
    parse(b, vb);
    return std::lexicographical_compare(vb, vb + 4, va, va + 4);
}

void CheckForUpdates(HWND hwnd, UINT message) {
    if (!AppSettings().checkUpdates) return;
    constexpr ULONGLONG kDay = 24ull * 3600 * 10'000'000;  // FILETIME units
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULONGLONG now = ULONGLONG(ft.dwHighDateTime) << 32 | ft.dwLowDateTime;
    ULONGLONG last = _wcstoui64(ReadSettingString(L"UpdateCheckedAt").c_str(), nullptr, 10);
    if (last <= now && now - last < kDay) return;
    std::thread([hwnd, message, now] {
        std::string tag = TagName(DownloadLatest());
        if (tag.empty()) return;  // offline: try again next time
        WriteSettingString(L"UpdateCheckedAt", std::to_wstring(now));
        std::wstring version = Utf8ToWide(tag);
        if (!IsNewerVersion(tag, FT_APP_VERSION) || ReadSettingString(L"UpdateAnnounced") == version) return;
        WriteSettingString(L"UpdateAnnounced", version);
        auto* text = new std::wstring(version);
        if (!PostMessageW(hwnd, message, 0, (LPARAM)text)) delete text;
    }).detach();
}
