#pragma once
#include "ocr.h"

#include <memory>

// Structural PDF editing with qpdf: pages are copied, not rendered, so text, links and quality survive.
// Every function throws AppError; those that write a file go through PartialFile and return the path written.

// Collects pages from PDFs and images into one new document.
class PdfMerger {
public:
    PdfMerger();
    ~PdfMerger();
    void AddPdf(const fs::path& file);
    void AddPdfBytes(std::string bytes, const std::string& name);  // e.g. an image page made with PdfWriter
    size_t PageCount() const;
    fs::path Save(const fs::path& out);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// One file per page in `folder` (which must exist): "<base> - 001.pdf", ...
void PdfSplit(const fs::path& in, const fs::path& folder, const std::wstring& base,
              const std::function<void(int, int)>& progress);
fs::path PdfRotate(const fs::path& in, const fs::path& out);  // 90 degrees clockwise
// Drops the document information, XMP packets and private application data, and with them older revisions.
fs::path PdfStripMetadata(const fs::path& in, const fs::path& out);
// Recompresses the images and packs the objects. Text stays text. Returns the new file's bytes.
std::string PdfCompress(const fs::path& in, const std::function<void(int, int)>& progress);

// Text of one page as laid out in the file. `reliable` is false when it should be read with OCR instead: a scan, or
// fonts that do not say which characters they draw.
struct PdfPageText {
    std::vector<OcrLine> lines;
    bool reliable = false;
};
std::vector<PdfPageText> PdfExtractText(const fs::path& in, const std::function<void(int, int)>& progress);
