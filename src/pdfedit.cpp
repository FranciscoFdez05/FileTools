#include "pdfedit.h"

#include "image.h"

#include <qpdf/Buffer.hh>
#include <qpdf/QPDF.hh>
#include <qpdf/QPDFAcroFormDocumentHelper.hh>
#include <qpdf/QPDFExc.hh>
#include <qpdf/QPDFPageDocumentHelper.hh>
#include <qpdf/QPDFPageObjectHelper.hh>
#include <qpdf/QPDFWriter.hh>

#include <set>

namespace {

// Runs `fn`, turning qpdf's exceptions into messages for the user.
template <class F>
auto Guard(F&& fn) -> decltype(fn()) {
    try {
        return fn();
    } catch (const QPDFExc& e) {
        if (e.getErrorCode() == qpdf_e_password) Fail(T(L"El PDF está protegido con contraseña"));
        Fail(T(L"No se pudo leer el PDF: ") + Utf8ToWide(e.getMessageDetail()));
    } catch (const std::exception& e) {
        Fail(T(L"No se pudo procesar el PDF: ") + Utf8ToWide(e.what()));
    }
}

struct OpenDoc {
    std::string bytes;  // qpdf reads from it lazily: must outlive `pdf`
    QPDF pdf;
};

std::unique_ptr<OpenDoc> OpenBytes(std::string bytes, const std::string& name) {
    auto doc = std::make_unique<OpenDoc>();
    doc->bytes = std::move(bytes);
    doc->pdf.setSuppressWarnings(true);  // damaged files are repaired silently, as viewers do
    doc->pdf.processMemoryFile(name.c_str(), doc->bytes.data(), doc->bytes.size());
    return doc;
}

std::unique_ptr<OpenDoc> OpenFile(const fs::path& path) {
    auto data = ReadFileBytes(path);
    return OpenBytes(std::string(data.begin(), data.end()), WideToUtf8(path.filename().wstring()));
}

std::string Write(QPDF& pdf, bool isSmall = false) {
    QPDFWriter w(pdf);
    w.setOutputMemory();
    if (isSmall) {
        w.setObjectStreamMode(qpdf_o_generate);
        w.setRecompressFlate(true);
    }
    w.write();
    auto buf = w.getBufferSharedPointer();
    return std::string(reinterpret_cast<const char*>(buf->getBuffer()), buf->getSize());
}

fs::path Save(const std::string& bytes, const fs::path& out) {
    PartialFile file(out);
    WriteFileBytes(file.Path(), bytes);
    return file.Commit();
}

// Adds every page of `src` to `dst`, with its form fields.
void CopyPage(QPDF& dst, QPDFPageObjectHelper page, QPDFAcroFormDocumentHelper& srcForm) {
    QPDFPageDocumentHelper pages(dst);
    pages.addPage(page, false);
    if (!srcForm.hasAcroForm()) return;
    QPDFPageObjectHelper added = pages.getAllPages().back();
    QPDFAcroFormDocumentHelper(dst).fixCopiedAnnotations(added.getObjectHandle(), page.getObjectHandle(), srcForm);
}

}  // namespace

// --- merge, split, rotate, clean ------------------------------------------------------------------

struct PdfMerger::Impl {
    std::vector<std::unique_ptr<OpenDoc>> sources;  // before `out`: it refers to their streams until written
    QPDF out;
    size_t pages = 0;

    void Add(std::unique_ptr<OpenDoc> src) {
        QPDFAcroFormDocumentHelper form(src->pdf);
        auto all = QPDFPageDocumentHelper(src->pdf).getAllPages();
        for (auto& page : all) {
            CheckCancelled();
            CopyPage(out, page, form);
            ++pages;
        }
        sources.push_back(std::move(src));
    }
};

PdfMerger::PdfMerger() : impl_(std::make_unique<Impl>()) { impl_->out.emptyPDF(); }
PdfMerger::~PdfMerger() = default;
void PdfMerger::AddPdf(const fs::path& file) {
    Guard([&] { impl_->Add(OpenFile(file)); });
}
void PdfMerger::AddPdfBytes(std::string bytes, const std::string& name) {
    Guard([&] { impl_->Add(OpenBytes(std::move(bytes), name)); });
}
size_t PdfMerger::PageCount() const { return impl_->pages; }
fs::path PdfMerger::Save(const fs::path& out) {
    return ::Save(Guard([&] { return Write(impl_->out); }), out);
}

void PdfSplit(const fs::path& in, const fs::path& folder, const std::wstring& base,
              const std::function<void(int, int)>& progress) {
    Guard([&] {
        auto src = OpenFile(in);
        QPDFAcroFormDocumentHelper form(src->pdf);
        QPDFPageDocumentHelper doc(src->pdf);
        doc.removeUnreferencedResources();  // or each page would drag the images of all the others
        auto pages = doc.getAllPages();
        for (size_t i = 0; i < pages.size(); ++i) {
            CheckCancelled();
            progress(int(i), int(pages.size()));
            QPDF one;
            one.emptyPDF();
            CopyPage(one, pages[i], form);
            wchar_t number[16];
            swprintf_s(number, L" - %03u.pdf", unsigned(i + 1));
            WriteFileBytes(folder / (base + number), Write(one));
        }
    });
}

fs::path PdfRotate(const fs::path& in, const fs::path& out) {
    return Save(Guard([&] {
                    auto src = OpenFile(in);
                    for (auto& page : QPDFPageDocumentHelper(src->pdf).getAllPages()) page.rotatePage(90, true);
                    return Write(src->pdf);
                }),
                out);
}

fs::path PdfStripMetadata(const fs::path& in, const fs::path& out) {
    return Save(Guard([&] {
                    auto src = OpenFile(in);
                    src->pdf.getTrailer().removeKey("/Info");
                    for (auto& obj : src->pdf.getAllObjects()) {
                        CheckCancelled();
                        QPDFObjectHandle dict = obj.isStream() ? obj.getDict() : obj;
                        if (!dict.isDictionary()) continue;
                        // /Metadata: XMP of the document, a page or an image. /PieceInfo: data private to the program
                        // that made the file (Illustrator, InDesign...).
                        for (const char* key : {"/Metadata", "/PieceInfo", "/LastModified"})
                            if (dict.hasKey(key)) dict.removeKey(key);
                    }
                    return Write(src->pdf);
                }),
                out);
}

// --- compress -------------------------------------------------------------------------------------

namespace {

constexpr uint32_t kMaxImageSide = 1600;  // about 140 dpi on a full A4 page
constexpr int kImageQuality = 65;

// 1 or 3 for the colour spaces we can hand to a JPEG encoder and back, else 0.
int PlainComponents(QPDFObjectHandle cs) {
    if (cs.isName()) return cs.getName() == "/DeviceRGB" ? 3 : cs.getName() == "/DeviceGray" ? 1 : 0;
    if (!cs.isArray() || cs.getArrayNItems() < 2 || !cs.getArrayItem(0).isName()) return 0;
    std::string family = cs.getArrayItem(0).getName();
    if (family == "/CalRGB") return 3;
    if (family == "/CalGray") return 1;
    if (family == "/ICCBased" && cs.getArrayItem(1).isStream()) {
        auto n = cs.getArrayItem(1).getDict().getKey("/N");
        if (n.isInteger() && (n.getIntValue() == 1 || n.getIntValue() == 3)) return int(n.getIntValue());
    }
    return 0;
}

bool HasExif(const unsigned char* d, size_t n) {
    static const unsigned char tag[] = {'E', 'x', 'i', 'f', 0};
    const unsigned char* end = d + std::min<size_t>(n, 65536);
    return std::search(d, end, std::begin(tag), std::end(tag)) != end;
}

// Replaces one image by a smaller JPEG when that is possible without changing how it is drawn.
void ShrinkImage(QPDFObjectHandle image) {
    QPDFObjectHandle dict = image.getDict();
    auto w = dict.getKey("/Width"), h = dict.getKey("/Height"), bpc = dict.getKey("/BitsPerComponent");
    if (!w.isInteger() || !h.isInteger() || !bpc.isInteger() || bpc.getIntValue() != 8) return;
    // Masks by colour and custom decoding depend on exact sample values.
    if (dict.hasKey("/Decode") || dict.getKey("/Mask").isArray()) return;
    int comps = PlainComponents(dict.getKey("/ColorSpace"));
    if (!comps) return;
    uint32_t width = uint32_t(w.getIntValue()), height = uint32_t(h.getIntValue());
    if (width < 64 || height < 64 || uint64_t(width) * height > 200'000'000ull) return;

    auto raw = image.getRawStreamData();
    auto filter = dict.getKey("/Filter");
    if (filter.isArray() && filter.getArrayNItems() == 1) filter = filter.getArrayItem(0);
    ::Image img;
    if (filter.isName() && filter.getName() == "/DCTDecode") {
        // Our decoder honours the EXIF rotation, PDF viewers do not.
        if (HasExif(raw->getBuffer(), raw->getSize())) return;
        try {
            img = LoadImageMemory(raw->getBuffer(), raw->getSize());
        } catch (const AppError&) {
            return;
        }
        if (img.w != width || img.h != height) return;
    } else {
        if (raw->getSize() < 32 * 1024) return;  // small lossless art: keep it crisp
        std::shared_ptr<Buffer> data;
        try {
            data = image.getStreamData(qpdf_dl_generalized);
        } catch (const std::exception&) {
            return;  // JPX, JBIG2, CCITT...
        }
        if (data->getSize() < size_t(width) * height * comps) return;
        img = ::Image(width, height);
        const unsigned char* s = data->getBuffer();
        for (size_t i = 0; i < size_t(width) * height; ++i, s += comps) {
            uint8_t* d = img.px.data() + i * 4;
            d[0] = s[comps == 3 ? 2 : 0];
            d[1] = s[comps == 3 ? 1 : 0];
            d[2] = s[0];
            d[3] = 255;
        }
    }
    img = FitWithin(img, kMaxImageSide);
    EncodeOpts opts;
    opts.quality = kImageQuality;
    auto jpeg = EncodeImage(img, ImgFmt::Jpg, opts);
    if (jpeg.size() >= raw->getSize() * 9 / 10) return;
    // Our encoder always writes three components, so a gray image changes its colour space.
    if (comps == 1) dict.replaceKey("/ColorSpace", QPDFObjectHandle::newName("/DeviceRGB"));
    dict.replaceKey("/Width", QPDFObjectHandle::newInteger(img.w));
    dict.replaceKey("/Height", QPDFObjectHandle::newInteger(img.h));
    image.replaceStreamData(std::string(jpeg.begin(), jpeg.end()), QPDFObjectHandle::newName("/DCTDecode"),
                            QPDFObjectHandle::newNull());
}

}  // namespace

std::string PdfCompress(const fs::path& in, const std::function<void(int, int)>& progress) {
    return Guard([&] {
        auto src = OpenFile(in);
        std::vector<QPDFObjectHandle> images;
        std::set<QPDFObjGen> masks;  // soft masks must stay single-channel
        for (auto& obj : src->pdf.getAllObjects()) {
            if (!obj.isStream()) continue;
            auto sub = obj.getDict().getKey("/Subtype");
            if (!sub.isName() || sub.getName() != "/Image") continue;
            images.push_back(obj);
            for (const char* key : {"/SMask", "/Mask"})
                if (auto m = obj.getDict().getKey(key); m.isStream()) masks.insert(m.getObjGen());
        }
        for (size_t i = 0; i < images.size(); ++i) {
            CheckCancelled();
            progress(int(i), int(images.size()));
            if (!masks.count(images[i].getObjGen())) ShrinkImage(images[i]);
        }
        return Write(src->pdf, true);
    });
}
