#include "media.h"

#include <algorithm>

namespace {
bool In(const std::wstring& ext, std::initializer_list<const wchar_t*> list) {
    return std::any_of(list.begin(), list.end(), [&](const wchar_t* e) { return ext == e; });
}

std::wstring LastLines(const std::string& output, size_t lines) {
    std::wstring w = Utf8ToWide(output);
    while (!w.empty() && (w.back() == L'\n' || w.back() == L'\r')) w.pop_back();
    size_t pos = w.size();
    for (size_t i = 0; i < lines && pos != std::wstring::npos && pos > 0; ++i) pos = w.rfind(L'\n', pos - 1);
    return pos == std::wstring::npos ? w : w.substr(pos + 1);
}

// Follows ffmpeg's input summary ("  Duration: 00:01:02.50, ...") and its -progress output ("key=value" lines).
// Returns true for the latter, which would only bury the error messages.
bool OnFfmpegLine(std::string_view line, double& duration) {
    std::string s(line);
    int h = 0, m = 0;
    double sec = 0;
    if (size_t at = s.find("Duration: "); at != std::string::npos && duration <= 0) {
        if (sscanf_s(s.c_str() + at, "Duration: %d:%d:%lf", &h, &m, &sec) == 3) duration = h * 3600 + m * 60 + sec;
        return false;
    }
    if (s.starts_with("out_time_us=")) {
        double us = atof(s.c_str() + 12);  // "N/A" at the start: 0
        if (duration > 0 && us > 0) ReportFraction(us / 1e6 / duration);
        return true;
    }
    static const char* const keys[] = {"frame=",    "fps=",         "stream_",     "bitrate=",     "total_size=",
                                       "out_time=", "out_time_ms=", "dup_frames=", "drop_frames=", "speed=",
                                       "progress="};
    return std::any_of(std::begin(keys), std::end(keys), [&](const char* k) { return s.starts_with(k); });
}

// tar.exe takes a leading '-' for an option and a leading '@' for an archive to include.
std::wstring TarOperand(const std::wstring& name) {
    return Quote(!name.empty() && (name[0] == L'-' || name[0] == L'@') ? L"./" + name : name);
}

fs::path TarPath() {
    wchar_t sys[MAX_PATH];
    GetSystemDirectoryW(sys, MAX_PATH);
    fs::path p = fs::path(sys) / L"tar.exe";
    std::error_code ec;
    if (!fs::exists(p, ec)) Fail(T(L"No se encontró tar.exe (requiere Windows 10 1803 o superior)"));
    return p;
}
}  // namespace

bool IsAudioExt(const std::wstring& ext) {
    return In(ext, {L"mp3", L"m4a", L"aac", L"wav", L"flac", L"ogg", L"oga", L"opus", L"aif", L"aiff", L"wma"});
}

bool IsVideoExt(const std::wstring& ext) {
    return In(ext, {L"mp4", L"m4v", L"mov", L"mkv", L"webm", L"avi", L"wmv", L"flv", L"mpg", L"mpeg", L"3gp",
                    L"ts", L"mts"});
}

bool IsArchiveExt(const std::wstring& ext) {
    return In(ext, {L"zip", L"tar", L"tgz", L"gz", L"7z", L"rar", L"bz2", L"xz"});
}

fs::path FfmpegPath() {
    // Looked up every time so installing it while FileTools runs just works.
    return FindProgram(L"ffmpeg.exe");
}

fs::path Ffmpeg(const fs::path& in, const std::wstring& args, const fs::path& out) {
    fs::path exe = FfmpegPath();
    if (exe.empty())
        Fail(T(L"Audio y vídeo necesitan ffmpeg. Instálalo con: winget install Gyan.FFmpeg (o copia ffmpeg.exe junto a "
             L"FileTools.exe)"));
    PartialFile partial(out);
    double duration = 0;
    auto r = RunProcess(exe,
                        L"-hide_banner -nostdin -nostats -progress pipe:1 -y -i " + Quote(in) + L" " + args + L" " +
                            Quote(partial.Path()),
                        {}, 65536, [&](std::string_view line) { return OnFfmpegLine(line, duration); });
    if (r.exitCode != 0) Fail(T(L"ffmpeg falló: ") + LastLines(r.output, 1));
    return partial.Commit();
}

std::wstring FfmpegArgsFor(const std::wstring& ext, bool video) {
    if (ext == L"mp3") return L"-vn -c:a libmp3lame -q:a 2";
    if (ext == L"m4a") return L"-vn -c:a aac -b:a 192k";
    if (ext == L"wav") return L"-vn -c:a pcm_s16le";
    if (ext == L"flac") return L"-vn -c:a flac";
    if (ext == L"ogg") return L"-vn -c:a libvorbis -q:a 5";
    if (ext == L"opus") return L"-vn -c:a libopus -b:a 128k";
    if (ext == L"aiff") return L"-vn -c:a pcm_s16be";
    if (ext == L"wma") return L"-vn -c:a wmav2 -b:a 192k";
    if (ext == L"mp4" || ext == L"mov")
        return L"-c:v libx264 -preset medium -crf 21 -pix_fmt yuv420p -c:a aac -b:a 160k -movflags +faststart";
    if (ext == L"mkv") return L"-c:v libx264 -preset medium -crf 21 -c:a aac -b:a 160k";
    if (ext == L"webm") return L"-c:v libvpx-vp9 -crf 32 -b:v 0 -row-mt 1 -c:a libopus -b:a 128k";
    if (ext == L"avi") return L"-c:v mpeg4 -q:v 3 -c:a libmp3lame -q:a 3";
    if (ext == L"wmv") return L"-c:v wmv2 -q:v 3 -c:a wmav2 -b:a 160k";
    if (ext == L"gif")
        return L"-vf \"fps=12,scale='min(640,iw)':-2:flags=lanczos,split[a][b];[a]palettegen=stats_mode=diff[p];[b]["
               L"p]paletteuse=dither=sierra2_4a\" -loop 0";
    (void)video;
    return L"";
}

// tar.exe cannot open paths that the system's ANSI code page cannot write, and crashes if it finds them in a folder.
[[noreturn]] void FailTarNames() {
    Fail(T(L"El tar de Windows no admite alguno de los nombres (por ejemplo, en otro alfabeto). Cámbialo y prueba otra vez"));
}

void RequireAnsi(const std::wstring& path) {
    if (GetACP() == CP_UTF8 || path.empty()) return;
    BOOL lost = FALSE;
    WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, path.data(), int(path.size()), nullptr, 0, nullptr, &lost);
    if (lost) FailTarNames();
}

void CheckTar(const ProcessResult& r, const wchar_t* failed) {
    if (r.exitCode == 0) return;
    if (DWORD(r.exitCode) == STATUS_ACCESS_VIOLATION) FailTarNames();
    Fail(failed + LastLines(r.output, 1));
}

void ExtractArchive(const fs::path& archive, const fs::path& destDir) {
    RequireAnsi(archive.wstring());
    RequireAnsi(destDir.wstring());
    PartialFolder dest(destDir);
    auto r = RunProcess(TarPath(), L"-xf " + Quote(archive) + L" -C " + Quote(destDir));
    CheckTar(r, T(L"No se pudo extraer: "));
    dest.Keep();
}

fs::path CreateArchive(const fs::path& archive, const fs::path& baseDir, const std::vector<std::wstring>& names) {
    std::wstring ext = ExtOf(archive);
    std::wstring flags = ext == L"zip" ? L"-a --options zip:hdrcharset=UTF-8 -cf " : (ext == L"tgz" ? L"-czf " : L"-cf ");
    RequireAnsi(archive.wstring());
    RequireAnsi(baseDir.wstring());
    for (const auto& n : names) RequireAnsi(n);
    PartialFile partial(archive);
    std::wstring args = flags + Quote(partial.Path()) + L" -C " + Quote(baseDir);
    for (const auto& n : names) args += L" " + TarOperand(n);
    auto r = RunProcess(TarPath(), args);
    CheckTar(r, T(L"No se pudo comprimir: "));
    return partial.Commit();
}
