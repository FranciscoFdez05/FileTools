#pragma once
#include "common.h"

bool IsAudioExt(const std::wstring& ext);
bool IsVideoExt(const std::wstring& ext);
bool IsArchiveExt(const std::wstring& ext);

fs::path FfmpegPath();  // empty if not installed
// Runs: ffmpeg -i <in> <args> <out>, reporting its progress. `out` only appears once it is complete; returns the
// path actually written (see PartialFile).
fs::path Ffmpeg(const fs::path& in, const std::wstring& args, const fs::path& out);
// Codec arguments for converting into `ext`.
std::wstring FfmpegArgsFor(const std::wstring& targetExt, bool sourceIsVideo);

// Archives through Windows' bundled bsdtar (tar.exe).
void ExtractArchive(const fs::path& archive, const fs::path& destDir);
// Returns the path actually written.
fs::path CreateArchive(const fs::path& archive, const fs::path& baseDir, const std::vector<std::wstring>& names);
