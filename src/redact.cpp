#include "redact.h"

#include "floatshelf.h"
#include "gfx.h"
#include "history.h"
#include "image.h"
#include "ocr.h"
#include "pdf.h"

#include <dwmapi.h>
#include <windowsx.h>
#include <unknwn.h>
#include <winrt/base.h>

#include <cmath>
#include <thread>

using namespace Gdiplus;

namespace {

constexpr wchar_t kClass[] = L"FileTools.Redact";
constexpr UINT WM_PAGE = WM_APP + 1;      // lParam: PageResult*
constexpr UINT WM_ANALYSED = WM_APP + 2;  // lParam: std::wstring* error (empty: fine)
constexpr UINT WM_SAVED = WM_APP + 3;     // lParam: SaveResult*
constexpr UINT WM_SAVE_STEP = WM_APP + 4;

constexpr float kToolbarH = 56, kStatusH = 34, kPad = 18;
constexpr double kPdfDpi = 200;
constexpr int kPdfQuality = 88;

// Same dark look as the image editor.
const Color kCanvas(255, 20, 20, 22), kPanel(255, 36, 36, 40), kText(255, 238, 238, 242), kSub(255, 150, 150, 160),
    kBtn(255, 52, 52, 58), kBtnHot(255, 66, 66, 74), kAccent(255, 28, 132, 230), kAccentHot(255, 62, 154, 240),
    kLine(255, 60, 60, 66), kBad(255, 240, 110, 100);

enum Id { ID_NONE, ID_PREV, ID_NEXT, ID_UNDO, ID_CLEAR, ID_CANCEL, ID_SAVE };

struct PageResult {
    uint32_t index = 0, count = 1;
    ::Image image;              // images: kept whole
    std::vector<uint8_t> jpeg;  // PDF pages: compressed, there may be hundreds
    uint32_t w = 0, h = 0;
    std::vector<OcrBox> zones;
};

struct SaveResult {
    fs::path out;
    std::wstring error;
};

struct Page {
    ::Image image;
    std::vector<uint8_t> jpeg;
    uint32_t w = 0, h = 0;
    std::vector<OcrBox> zones;
    std::vector<std::vector<OcrBox>> undo;
};

// Rounded outwards: a sliver of a letter left uncovered may be enough to read it.
void Cover(::Image& img, const std::vector<OcrBox>& zones) {
    for (const auto& z : zones) {
        int x0 = int(std::floor(z.x)), y0 = int(std::floor(z.y));
        FillRect(img, x0, y0, int(std::ceil(z.x + z.w)) - x0, int(std::ceil(z.y + z.h)) - y0, 0xFF000000);
    }
}

int g_open = 0;

// Runs `fn` on its own MTA thread; returns the message of whatever went wrong.
template <class F>
std::wstring Attempt(F&& fn) {
    try {
        fn();
        return {};
    } catch (const Cancelled&) {
        return T(L"Cancelado");
    } catch (const AppError& e) {
        return e.message;
    } catch (const winrt::hresult_error& e) {
        return std::wstring(e.message());
    } catch (const std::exception& e) {
        return Utf8ToWide(e.what());
    }
}

template <class R>
void Post(HWND hwnd, UINT msg, R* result) {
    if (!PostMessageW(hwnd, msg, 0, (LPARAM)result)) delete result;
}

class Window {
public:
    explicit Window(const fs::path& file) : file_(file), pdf_(ExtOf(file) == L"pdf") {
        static bool registered = false;
        HINSTANCE inst = GetModuleHandleW(nullptr);
        if (!registered) {
            WNDCLASSEXW wc{sizeof(wc)};
            wc.lpfnWndProc = &Window::Proc;
            wc.hInstance = inst;
            wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
            wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
            wc.lpszClassName = kClass;
            RegisterClassExW(&wc);
            registered = true;
        }
        POINT cursor;
        GetCursorPos(&cursor);
        MONITORINFO mi{sizeof(mi)};
        GetMonitorInfoW(MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST), &mi);
        s_ = gfx::DpiScaleAt(cursor);
        const RECT& wa = mi.rcWork;
        int w = std::min(int(1000 * s_), int(wa.right - wa.left - 40));
        int h = std::min(int(900 * s_), int(wa.bottom - wa.top - 40));
        std::wstring title = T(L"Censurar") + std::wstring(L" · ") + file.filename().wstring();
        CreateWindowExW(0, kClass, title.c_str(), WS_OVERLAPPEDWINDOW, (wa.left + wa.right - w) / 2,
                        (wa.top + wa.bottom - h) / 2, w, h, nullptr, nullptr, inst, this);
        if (!hwnd_) return;
        ++g_open;
        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd_, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
        s_ = GetDpiForWindow(hwnd_) / 96.0f;
        Layout();
        ShowWindow(hwnd_, SW_SHOWNORMAL);
        // The drag left Explorer in the foreground: an Alt tap lets SetForegroundWindow succeed.
        INPUT in[2] = {};
        in[0].type = in[1].type = INPUT_KEYBOARD;
        in[0].ki.wVk = in[1].ki.wVk = VK_MENU;
        in[1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(2, in, sizeof(INPUT));
        SetForegroundWindow(hwnd_);
        StartAnalysis();
    }

private:
    struct Button {
        int id;
        std::wstring label;
        RectF r;
        bool accent;
    };

    static LRESULT CALLBACK Proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_NCCREATE) {
            self = static_cast<Window*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            self->hwnd_ = hwnd;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)self);
        }
        if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
        LRESULT r = self->Handle(msg, wp, lp);
        if (msg == WM_NCDESTROY) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            --g_open;
            delete self;
        }
        return r;
    }

    // --- work ----------------------------------------------------------------------------

    void StartAnalysis() {
        std::thread([hwnd = hwnd_, file = file_, pdf = pdf_, job = job_] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            JobScope scope(job.get());
            std::wstring error = Attempt([&] {
                auto deliver = [&](uint32_t index, uint32_t count, ::Image&& img) {
                    auto r = std::make_unique<PageResult>();
                    r->index = index;
                    r->count = count;
                    r->w = img.w;
                    r->h = img.h;
                    r->zones = FindSensitive(RunOcr(img));
                    if (pdf) {
                        EncodeOpts opts;
                        opts.quality = kPdfQuality;
                        r->jpeg = EncodeImage(img, ImgFmt::Jpg, opts);
                    } else {
                        r->image = std::move(img);
                    }
                    CheckCancelled();
                    Post(hwnd, WM_PAGE, r.release());
                };
                if (pdf) PdfRenderPages(file, kPdfDpi, deliver);
                else deliver(0, 1, LoadImageFile(file));
            });
            Post(hwnd, WM_ANALYSED, new std::wstring(error));
            winrt::uninit_apartment();
        }).detach();
    }

    void Save() {
        if (busy_ || analysing_) return;
        std::vector<std::vector<OcrBox>> zones;
        size_t total = 0;
        for (const auto& p : pages_) {
            zones.push_back(p.zones);
            total += p.zones.size();
        }
        if (!total) {
            SetStatus(T(L"No hay ninguna zona marcada: arrastra sobre lo que quieras tapar"), true);
            return;
        }
        busy_ = true;
        SetStatus(T(L"Guardando…"));
        std::thread([hwnd = hwnd_, file = file_, pdf = pdf_, job = job_, zones = std::move(zones)] {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
            JobScope scope(job.get());
            auto* r = new SaveResult;
            r->error = Attempt([&] {
                if (pdf) {
                    // Whole pages become images: covered text must not survive underneath.
                    PdfWriter out;
                    PdfRenderPages(file, kPdfDpi, [&](uint32_t i, uint32_t count, ::Image&& page) {
                        PostMessageW(hwnd, WM_SAVE_STEP, i + 1, count);
                        if (i < zones.size()) Cover(page, zones[i]);
                        out.AddImagePage(page, kPdfDpi, kPdfQuality);
                    });
                    fs::path path = OutPath(file, L"pdf", T(L"censurado"));
                    out.Save(path);
                    r->out = path;
                } else {
                    ::Image img = LoadImageFile(file);
                    Cover(img, zones[0]);
                    ImgFmt fmt;
                    if (!ParseImgFmt(ExtOf(file), fmt) || !CanEncode(fmt)) fmt = ImgFmt::Png;
                    fs::path path = OutPath(file, ImgFmtExt(fmt), T(L"censurado"));
                    EncodeOpts opts;
                    opts.quality = 95;
                    SaveImage(img, path, fmt, opts);
                    r->out = path;
                }
            });
            Post(hwnd, WM_SAVED, r);
            winrt::uninit_apartment();
        }).detach();
    }

    void OnPage(PageResult* raw) {
        std::unique_ptr<PageResult> r(raw);
        count_ = r->count;
        Page p;
        p.image = std::move(r->image);
        p.jpeg = std::move(r->jpeg);
        p.w = r->w;
        p.h = r->h;
        p.zones = std::move(r->zones);
        pages_.push_back(std::move(p));
        if (pages_.size() == 1) Go(0);
        UpdateStatus();
        Layout();
    }

    void OnAnalysed(std::wstring* raw) {
        std::unique_ptr<std::wstring> error(raw);
        analysing_ = false;
        if (!error->empty()) {
            // Without every page the copy would be incomplete, so saving stays off.
            failed_ = true;
            SetStatus(*error, true);
        } else {
            UpdateStatus();
        }
        Layout();
    }

    void OnSaved(SaveResult* raw) {
        std::unique_ptr<SaveResult> r(raw);
        busy_ = false;
        if (!r->error.empty()) {
            SetStatus(r->error, true);
            return;
        }
        AddRecent({r->out});
        RECT wr;
        GetWindowRect(hwnd_, &wr);
        OpenFloatShelf({r->out}, POINT{(wr.left + wr.right) / 2, (wr.top + wr.bottom) / 2});
        DestroyWindow(hwnd_);
    }

    // --- state ---------------------------------------------------------------------------

    Page* Current() { return current_ < pages_.size() ? &pages_[current_] : nullptr; }

    void Go(size_t index) {
        if (index >= pages_.size()) return;
        current_ = index;
        drawing_ = false;
        hotZone_ = -1;
        shown_ = {};
        if (pdf_) {
            Attempt([&] { shown_ = LoadImageMemory(pages_[index].jpeg.data(), pages_[index].jpeg.size()); });
        }
        scaled_.reset();
        Layout();
    }

    void SetStatus(const std::wstring& text, bool bad = false) {
        status_ = text;
        statusBad_ = bad;
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void UpdateStatus() {
        size_t total = 0;
        for (const auto& p : pages_) total += p.zones.size();
        std::wstring text;
        if (analysing_)
            text = T(L"Buscando datos sensibles…") +
                   (count_ > 1 ? L" " + std::to_wstring(pages_.size()) + L" / " + std::to_wstring(count_) : L"") + L"   ·   ";
        text += std::to_wstring(total) + T(total == 1 ? T(L" zona marcada") : T(L" zonas marcadas"));
        text += L"   ·   ";
        text += T(L"Arrastra para tapar otra zona, haz clic en una para quitarla. Revisa el resultado: el OCR puede fallar.");
        SetStatus(text);
    }

    void Edit(std::vector<OcrBox> zones) {
        Page* p = Current();
        if (!p || busy_) return;
        p->undo.push_back(std::move(p->zones));
        p->zones = std::move(zones);
        hotZone_ = -1;
        if (!failed_) UpdateStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnButton(int id) {
        if (!Enabled(id)) return;
        switch (id) {
            case ID_PREV: Go(current_ - 1); break;
            case ID_NEXT: Go(current_ + 1); break;
            case ID_CLEAR: Edit({}); break;
            case ID_UNDO:
                if (Page* p = Current(); p && !p->undo.empty()) {
                    p->zones = std::move(p->undo.back());
                    p->undo.pop_back();
                    hotZone_ = -1;
                    UpdateStatus();
                }
                break;
            case ID_SAVE: Save(); break;
            case ID_CANCEL: DestroyWindow(hwnd_); break;
        }
    }

    bool Enabled(int id) const {
        const Page* p = current_ < pages_.size() ? &pages_[current_] : nullptr;
        switch (id) {
            case ID_PREV: return current_ > 0;
            case ID_NEXT: return current_ + 1 < pages_.size();
            case ID_CLEAR: return p && !p->zones.empty() && !busy_;
            case ID_UNDO: return p && !p->undo.empty() && !busy_;
            case ID_SAVE: return !busy_ && !analysing_ && !failed_;
        }
        return true;
    }

    // --- geometry ------------------------------------------------------------------------

    RectF Client() const {
        RECT rc;
        GetClientRect(hwnd_, &rc);
        return RectF(0, 0, float(rc.right), float(rc.bottom));
    }

    void Layout() {
        RectF c = Client();
        float s = s_, y = 10 * s, h = 36 * s;
        buttons_.clear();
        float x = kPad * s;
        auto left = [&](int id, const wchar_t* label, float w) {
            buttons_.push_back({id, label, RectF(x, y, w * s, h), false});
            x += (w + 8) * s;
        };
        if (count_ > 1) {
            left(ID_PREV, L"‹", 40);
            pageLabel_ = RectF(x, y, 90 * s, h);
            x += 98 * s;
            left(ID_NEXT, L"›", 40);
        }
        left(ID_UNDO, T(L"Deshacer"), 100);
        left(ID_CLEAR, T(L"Quitar todas"), 116);
        buttons_.push_back({ID_SAVE, T(L"Guardar"), RectF(c.Width - (kPad + 110) * s, y, 110 * s, h), true});
        buttons_.push_back({ID_CANCEL, T(L"Cancelar"), RectF(c.Width - (kPad + 228) * s, y, 110 * s, h), false});

        canvas_ = RectF(0, kToolbarH * s, c.Width, std::max(1.0f, c.Height - (kToolbarH + kStatusH) * s));
        if (Page* p = Current(); p && p->w && p->h) {
            float margin = 16 * s;
            scale_ = std::max(0.01f, std::min({(canvas_.Width - margin * 2) / p->w, (canvas_.Height - margin * 2) / p->h, 3.0f}));
            off_ = PointF(std::round(canvas_.X + (canvas_.Width - p->w * scale_) / 2),
                          std::round(canvas_.Y + (canvas_.Height - p->h * scale_) / 2));
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    PointF ToImage(float x, float y) const {
        const Page& p = pages_[current_];
        return PointF(std::clamp((x - off_.X) / scale_, 0.0f, float(p.w)), std::clamp((y - off_.Y) / scale_, 0.0f, float(p.h)));
    }
    RectF ToScreen(const OcrBox& z) const {
        return RectF(off_.X + z.x * scale_, off_.Y + z.y * scale_, z.w * scale_, z.h * scale_);
    }
    int ZoneAt(float x, float y) {
        Page* p = Current();
        if (!p) return -1;
        for (int i = int(p->zones.size()) - 1; i >= 0; --i)
            if (ToScreen(p->zones[i]).Contains(x, y)) return i;
        return -1;
    }
    int ButtonAt(float x, float y) const {
        for (const auto& b : buttons_)
            if (b.r.Contains(x, y)) return Enabled(b.id) ? b.id : ID_NONE;
        return ID_NONE;
    }
    static OcrBox Between(PointF a, PointF b) {
        return {std::min(a.X, b.X), std::min(a.Y, b.Y), std::abs(a.X - b.X), std::abs(a.Y - b.Y)};
    }

    // --- painting ------------------------------------------------------------------------

    void Paint(Graphics& g) {
        RectF c = Client();
        SolidBrush canvas(kCanvas), panel(kPanel), text(kText), sub(kSub), bad(kBad);
        g.FillRectangle(&canvas, c);
        Page* p = Current();
        const ::Image* img = !p ? nullptr : pdf_ ? &shown_ : &p->image;
        if (img && img->w) {
            int w = std::max(1, int(std::lround(p->w * scale_))), h = std::max(1, int(std::lround(p->h * scale_)));
            if (!scaled_ || int(scaled_->GetWidth()) != w || int(scaled_->GetHeight()) != h) {
                scaled_ = std::make_unique<Bitmap>(w, h, PixelFormat32bppPARGB);
                Graphics sg(scaled_.get());
                sg.Clear(Color(255, 255, 255, 255));
                sg.SetInterpolationMode(InterpolationModeHighQualityBicubic);
                sg.SetPixelOffsetMode(PixelOffsetModeHalf);
                Bitmap src(img->w, img->h, img->w * 4, PixelFormat32bppARGB, const_cast<uint8_t*>(img->px.data()));
                sg.DrawImage(&src, RectF(0, 0, float(w), float(h)));
            }
            g.DrawImage(scaled_.get(), off_.X, off_.Y, float(w), float(h));
            // Slightly see-through, to check what each area hides; the saved copy is solid black.
            SolidBrush cover(Color(205, 0, 0, 0)), hot(Color(150, 170, 30, 20));
            Pen edge(Color(255, 235, 64, 52), 1.5f * s_);
            for (int i = 0; i < int(p->zones.size()); ++i) {
                RectF r = ToScreen(p->zones[i]);
                g.FillRectangle(i == hotZone_ ? &hot : &cover, r);
                g.DrawRectangle(&edge, r);
            }
            if (drawing_) {
                RectF r = ToScreen(Between(from_, to_));
                g.FillRectangle(&cover, r);
                g.DrawRectangle(&edge, r);
            }
        }
        g.FillRectangle(&panel, RectF(0, 0, c.Width, kToolbarH * s_));
        g.FillRectangle(&panel, RectF(0, c.Height - kStatusH * s_, c.Width, kStatusH * s_));
        Pen line(kLine, 1);
        g.DrawLine(&line, 0.0f, kToolbarH * s_ - 0.5f, c.Width, kToolbarH * s_ - 0.5f);
        Font font(gfx::TextFamily(), 12.5f * s_, FontStyleRegular, UnitPixel);
        for (const auto& b : buttons_) {
            bool on = Enabled(b.id), hot = hot_ == b.id;
            GraphicsPath path;
            gfx::AddRoundRect(path, b.r, 8 * s_);
            SolidBrush fill(b.accent && on ? (hot ? kAccentHot : kAccent) : hot ? kBtnHot : kBtn);
            g.FillPath(&fill, &path);
            gfx::DrawCentered(g, b.label, font, on ? text : sub, b.r);
        }
        if (count_ > 1 && !pages_.empty())
            gfx::DrawCentered(g, std::to_wstring(current_ + 1) + L" / " + std::to_wstring(count_), font, text, pageLabel_);
        StringFormat fmt(StringFormatFlagsNoWrap);
        fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetTrimming(StringTrimmingEllipsisCharacter);
        g.DrawString(status_.c_str(), -1, &font,
                     RectF(kPad * s_, c.Height - kStatusH * s_, c.Width - 2 * kPad * s_, kStatusH * s_), &fmt,
                     statusBad_ ? &bad : &sub);
    }

    LRESULT Handle(UINT msg, WPARAM wp, LPARAM lp) {
        float x = float(GET_X_LPARAM(lp)), y = float(GET_Y_LPARAM(lp));
        switch (msg) {
            case WM_ERASEBKGND: return 1;
            case WM_PAINT: {
                PAINTSTRUCT ps;
                HDC dc = BeginPaint(hwnd_, &ps);
                RectF c = Client();
                if (c.Width >= 1 && c.Height >= 1) {
                    Bitmap buffer(int(c.Width), int(c.Height), PixelFormat32bppPARGB);
                    Graphics g(&buffer);
                    g.SetSmoothingMode(SmoothingModeAntiAlias);
                    g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
                    Paint(g);
                    Graphics(dc).DrawImage(&buffer, 0, 0);
                }
                EndPaint(hwnd_, &ps);
                return 0;
            }
            case WM_SIZE: Layout(); return 0;
            case WM_GETMINMAXINFO:
                reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = {LONG(760 * s_), LONG(480 * s_)};
                return 0;
            case WM_DPICHANGED: {
                s_ = HIWORD(wp) / 96.0f;
                auto* r = reinterpret_cast<RECT*>(lp);
                SetWindowPos(hwnd_, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            case WM_PAGE: OnPage(reinterpret_cast<PageResult*>(lp)); return 0;
            case WM_ANALYSED: OnAnalysed(reinterpret_cast<std::wstring*>(lp)); return 0;
            case WM_SAVED: OnSaved(reinterpret_cast<SaveResult*>(lp)); return 0;
            case WM_SAVE_STEP:
                if (busy_) SetStatus(T(L"Guardando…") + std::wstring(L" ") + std::to_wstring(wp) + L" / " + std::to_wstring(lp));
                return 0;
            case WM_SETCURSOR:
                if (LOWORD(lp) == HTCLIENT) {
                    POINT p;
                    GetCursorPos(&p);
                    ScreenToClient(hwnd_, &p);
                    bool button = ButtonAt(float(p.x), float(p.y)) != ID_NONE || hotZone_ >= 0;
                    SetCursor(LoadCursor(nullptr, button ? IDC_HAND
                                                  : canvas_.Contains(float(p.x), float(p.y)) ? IDC_CROSS : IDC_ARROW));
                    return TRUE;
                }
                break;
            case WM_MOUSEMOVE: {
                if (drawing_) {
                    to_ = ToImage(x, y);
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    return 0;
                }
                int hot = ButtonAt(x, y), zone = canvas_.Contains(x, y) ? ZoneAt(x, y) : -1;
                if (hot != hot_ || zone != hotZone_) {
                    hot_ = hot;
                    hotZone_ = zone;
                    InvalidateRect(hwnd_, nullptr, FALSE);
                }
                return 0;
            }
            case WM_LBUTTONDOWN:
                pressed_ = ButtonAt(x, y);
                pressedZone_ = -1;
                if (pressed_ || busy_ || !Current() || !canvas_.Contains(x, y)) return 0;
                pressedZone_ = ZoneAt(x, y);
                from_ = to_ = ToImage(x, y);
                drawing_ = pressedZone_ < 0;
                SetCapture(hwnd_);
                return 0;
            case WM_LBUTTONUP: {
                bool drew = drawing_;
                drawing_ = false;
                ReleaseCapture();
                int id = ButtonAt(x, y);
                if (pressed_ && id == pressed_) {
                    pressed_ = ID_NONE;
                    OnButton(id);  // may destroy the window
                    return 0;
                }
                pressed_ = ID_NONE;
                Page* p = Current();
                if (!p) return 0;
                auto zones = p->zones;
                if (drew) {
                    OcrBox z = Between(from_, ToImage(x, y));
                    if (z.w * scale_ >= 4 && z.h * scale_ >= 4) {
                        zones.push_back(z);
                        Edit(std::move(zones));
                    }
                } else if (pressedZone_ >= 0 && pressedZone_ < int(zones.size()) && ZoneAt(x, y) == pressedZone_) {
                    zones.erase(zones.begin() + pressedZone_);
                    Edit(std::move(zones));
                }
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            case WM_MOUSEWHEEL: OnButton(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? ID_PREV : ID_NEXT); return 0;
            case WM_KEYDOWN: {
                bool ctrl = GetKeyState(VK_CONTROL) < 0;
                if (wp == VK_PRIOR || wp == VK_LEFT) OnButton(ID_PREV);
                else if (wp == VK_NEXT || wp == VK_RIGHT) OnButton(ID_NEXT);
                else if (wp == 'Z' && ctrl) OnButton(ID_UNDO);
                else if ((wp == 'S' && ctrl) || wp == VK_RETURN) OnButton(ID_SAVE);
                else if (wp == VK_ESCAPE) DestroyWindow(hwnd_);
                return 0;
            }
            case WM_DESTROY: job_->cancel = true; return 0;
        }
        return DefWindowProcW(hwnd_, msg, wp, lp);
    }

    HWND hwnd_ = nullptr;
    fs::path file_;
    bool pdf_;
    float s_ = 1;
    std::shared_ptr<JobContext> job_ = std::make_shared<JobContext>();
    bool analysing_ = true, failed_ = false, busy_ = false;

    std::vector<Page> pages_;
    size_t current_ = 0;
    uint32_t count_ = 1;
    ::Image shown_;  // decoded PDF page
    std::unique_ptr<Bitmap> scaled_;

    RectF canvas_, pageLabel_;
    float scale_ = 1;
    PointF off_;
    std::vector<Button> buttons_;
    int hot_ = ID_NONE, pressed_ = ID_NONE, hotZone_ = -1, pressedZone_ = -1;
    bool drawing_ = false;
    PointF from_, to_;
    std::wstring status_ = T(L"Buscando datos sensibles…");
    bool statusBad_ = false;
};

}  // namespace

void OpenRedactWindow(const fs::path& file) { new Window(file); }  // owned by its HWND, deleted on WM_NCDESTROY
bool RedactWindowsOpen() { return g_open > 0; }
