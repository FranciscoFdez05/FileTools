// Text extraction: a small interpreter of page content streams that follows the text operators, on top of qpdf's
// parser. Characters come from each font's ToUnicode map or encoding; words and lines from their positions.
#include "docs.h"
#include "pdfedit.h"

#include <qpdf/Buffer.hh>
#include <qpdf/QPDF.hh>
#include <qpdf/QPDFExc.hh>
#include <qpdf/QPDFPageDocumentHelper.hh>
#include <qpdf/QPDFPageObjectHelper.hh>

#include <cmath>
#include <map>
#include <unordered_map>

namespace {

struct Matrix {
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
};
// Applies `m` first, then `n`.
Matrix Mul(const Matrix& m, const Matrix& n) {
    return {m.a * n.a + m.b * n.c,       m.a * n.b + m.b * n.d,       m.c * n.a + m.d * n.c,
            m.c * n.b + m.d * n.d,       m.e * n.a + m.f * n.c + n.e, m.e * n.b + m.f * n.d + n.f};
}

double Number(QPDFObjectHandle o, double fallback = 0) { return o.isNumber() ? o.getNumericValue() : fallback; }

// --- fonts ----------------------------------------------------------------------------------------

struct GlyphName {
    const char* name;
    wchar_t code;
};
// Adobe glyph names beyond single letters, which stand for themselves.
const GlyphName kGlyphNames[] = {
    {"space", 32}, {"exclam", 33}, {"quotedbl", 34}, {"numbersign", 35}, {"dollar", 36}, {"percent", 37},
    {"ampersand", 38}, {"quotesingle", 39}, {"parenleft", 40}, {"parenright", 41}, {"asterisk", 42}, {"plus", 43},
    {"comma", 44}, {"hyphen", 45}, {"period", 46}, {"slash", 47}, {"zero", 48}, {"one", 49}, {"two", 50},
    {"three", 51}, {"four", 52}, {"five", 53}, {"six", 54}, {"seven", 55}, {"eight", 56}, {"nine", 57},
    {"colon", 58}, {"semicolon", 59}, {"less", 60}, {"equal", 61}, {"greater", 62}, {"question", 63}, {"at", 64},
    {"bracketleft", 91}, {"backslash", 92}, {"bracketright", 93}, {"asciicircum", 94}, {"underscore", 95},
    {"grave", 96}, {"braceleft", 123}, {"bar", 124}, {"braceright", 125}, {"asciitilde", 126},
    {"nbspace", 32}, {"exclamdown", 0xA1}, {"cent", 0xA2}, {"sterling", 0xA3}, {"currency", 0xA4}, {"yen", 0xA5},
    {"brokenbar", 0xA6}, {"section", 0xA7}, {"dieresis", 0xA8}, {"copyright", 0xA9}, {"ordfeminine", 0xAA},
    {"guillemotleft", 0xAB}, {"logicalnot", 0xAC}, {"registered", 0xAE}, {"macron", 0xAF}, {"degree", 0xB0},
    {"plusminus", 0xB1}, {"acute", 0xB4}, {"mu", 0xB5}, {"paragraph", 0xB6}, {"periodcentered", 0xB7},
    {"cedilla", 0xB8}, {"ordmasculine", 0xBA}, {"guillemotright", 0xBB}, {"onequarter", 0xBC}, {"onehalf", 0xBD},
    {"threequarters", 0xBE}, {"questiondown", 0xBF}, {"Agrave", 0xC0}, {"Aacute", 0xC1}, {"Acircumflex", 0xC2},
    {"Atilde", 0xC3}, {"Adieresis", 0xC4}, {"Aring", 0xC5}, {"AE", 0xC6}, {"Ccedilla", 0xC7}, {"Egrave", 0xC8},
    {"Eacute", 0xC9}, {"Ecircumflex", 0xCA}, {"Edieresis", 0xCB}, {"Igrave", 0xCC}, {"Iacute", 0xCD},
    {"Icircumflex", 0xCE}, {"Idieresis", 0xCF}, {"Eth", 0xD0}, {"Ntilde", 0xD1}, {"Ograve", 0xD2}, {"Oacute", 0xD3},
    {"Ocircumflex", 0xD4}, {"Otilde", 0xD5}, {"Odieresis", 0xD6}, {"multiply", 0xD7}, {"Oslash", 0xD8},
    {"Ugrave", 0xD9}, {"Uacute", 0xDA}, {"Ucircumflex", 0xDB}, {"Udieresis", 0xDC}, {"Yacute", 0xDD},
    {"Thorn", 0xDE}, {"germandbls", 0xDF}, {"agrave", 0xE0}, {"aacute", 0xE1}, {"acircumflex", 0xE2},
    {"atilde", 0xE3}, {"adieresis", 0xE4}, {"aring", 0xE5}, {"ae", 0xE6}, {"ccedilla", 0xE7}, {"egrave", 0xE8},
    {"eacute", 0xE9}, {"ecircumflex", 0xEA}, {"edieresis", 0xEB}, {"igrave", 0xEC}, {"iacute", 0xED},
    {"icircumflex", 0xEE}, {"idieresis", 0xEF}, {"eth", 0xF0}, {"ntilde", 0xF1}, {"ograve", 0xF2}, {"oacute", 0xF3},
    {"ocircumflex", 0xF4}, {"otilde", 0xF5}, {"odieresis", 0xF6}, {"divide", 0xF7}, {"oslash", 0xF8},
    {"ugrave", 0xF9}, {"uacute", 0xFA}, {"ucircumflex", 0xFB}, {"udieresis", 0xFC}, {"yacute", 0xFD},
    {"thorn", 0xFE}, {"ydieresis", 0xFF}, {"dotlessi", 0x131}, {"Lslash", 0x141}, {"lslash", 0x142}, {"OE", 0x152},
    {"oe", 0x153}, {"Scaron", 0x160}, {"scaron", 0x161}, {"Ydieresis", 0x178}, {"Zcaron", 0x17D}, {"zcaron", 0x17E},
    {"florin", 0x192}, {"circumflex", 0x2C6}, {"caron", 0x2C7}, {"tilde", 0x2DC}, {"endash", 0x2013},
    {"emdash", 0x2014}, {"quoteleft", 0x2018}, {"quoteright", 0x2019}, {"quotesinglbase", 0x201A},
    {"quotedblleft", 0x201C}, {"quotedblright", 0x201D}, {"quotedblbase", 0x201E}, {"dagger", 0x2020},
    {"daggerdbl", 0x2021}, {"bullet", 0x2022}, {"ellipsis", 0x2026}, {"perthousand", 0x2030},
    {"guilsinglleft", 0x2039}, {"guilsinglright", 0x203A}, {"fraction", 0x2044}, {"Euro", 0x20AC},
    {"trademark", 0x2122}, {"minus", 0x2212}, {"fi", 0xFB01}, {"fl", 0xFB02}, {"ff", 0xFB00}, {"ffi", 0xFB03},
    {"ffl", 0xFB04}, {"alpha", 0x3B1}, {"beta", 0x3B2}, {"gamma", 0x3B3}, {"delta", 0x3B4}, {"epsilon", 0x3B5},
    {"lambda", 0x3BB}, {"pi", 0x3C0}, {"sigma", 0x3C3}, {"omega", 0x3C9}, {"Omega", 0x3A9}, {"Delta", 0x394},
    {"lessequal", 0x2264}, {"greaterequal", 0x2265}, {"notequal", 0x2260}, {"infinity", 0x221E}};

std::wstring FromCodePoint(uint32_t cp) {
    if (cp >= 0x10000 && cp < 0x110000)
        return {wchar_t(0xD800 + ((cp - 0x10000) >> 10)), wchar_t(0xDC00 + ((cp - 0x10000) & 0x3FF))};
    return cp ? std::wstring(1, wchar_t(cp)) : std::wstring();
}

std::wstring FromGlyphName(std::string name) {
    if (size_t dot = name.find('.'); dot != std::string::npos && dot) name.resize(dot);  // "a.sc"
    if (name.size() == 1) return std::wstring(1, wchar_t(name[0]));
    static const std::map<std::string, wchar_t> names = [] {
        std::map<std::string, wchar_t> m;
        for (const auto& g : kGlyphNames) m[g.name] = g.code;
        return m;
    }();
    if (auto it = names.find(name); it != names.end()) return std::wstring(1, it->second);
    size_t skip = name.starts_with("uni") && name.size() >= 7 ? 3 : name[0] == 'u' && name.size() >= 5 ? 1 : 0;
    if (skip) {
        std::string hex = skip == 3 ? name.substr(3, 4) : name.substr(1);
        char* end = nullptr;
        unsigned long cp = strtoul(hex.c_str(), &end, 16);
        if (end && !*end && cp < 0x110000) return FromCodePoint(uint32_t(cp));
    }
    return {};
}

// Splits ligatures and maps typographic blanks to a space, so the text can be searched and edited.
std::wstring Clean(const std::wstring& s) {
    std::wstring out;
    for (wchar_t c : s) {
        switch (c) {
            case 0xFB00: out += L"ff"; break;
            case 0xFB01: out += L"fi"; break;
            case 0xFB02: out += L"fl"; break;
            case 0xFB03: out += L"ffi"; break;
            case 0xFB04: out += L"ffl"; break;
            case 0xA0:
            case 0x2002:
            case 0x2003:
            case 0x2009: out += L' '; break;
            case 0xAD:
            case 0x200B:
            case 0xFEFF: break;
            default: out += c;
        }
    }
    return out;
}

// Tokens of a CMap program: "<...>" strings, "[", "]" and words.
std::vector<std::string> CMapTokens(const std::string& s) {
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size();) {
        char c = s[i];
        if (isspace((unsigned char)c) || !c) {
            ++i;
        } else if (c == '%') {
            while (i < s.size() && s[i] != '\n' && s[i] != '\r') ++i;
        } else if (c == '<' && i + 1 < s.size() && s[i + 1] != '<') {
            std::string hex = "<";
            for (++i; i < s.size() && s[i] != '>'; ++i)
                if (isxdigit((unsigned char)s[i])) hex += s[i];
            ++i;
            out.push_back(hex);
        } else if (c == '[' || c == ']') {
            out.push_back(std::string(1, c));
            ++i;
        } else {
            size_t start = i++;
            while (i < s.size() && !isspace((unsigned char)s[i]) && !strchr("<>[]%/", s[i])) ++i;
            out.push_back(s.substr(start, i - start));
        }
    }
    return out;
}

uint32_t HexValue(const std::string& token) { return uint32_t(strtoul(token.c_str() + 1, nullptr, 16)); }

std::wstring HexUtf16(const std::string& token) {
    std::wstring out;
    if (token.size() <= 3) return token.size() > 1 ? std::wstring(1, wchar_t(HexValue(token))) : out;
    for (size_t i = 1; i + 4 <= token.size(); i += 4)
        out += wchar_t(strtoul(token.substr(i, 4).c_str(), nullptr, 16));
    return out;
}

struct Font {
    bool composite = false;
    int codeBytes = 1;
    std::unordered_map<uint32_t, std::wstring> toUnicode;
    std::wstring simple[256];  // encoding of a simple font
    std::unordered_map<uint32_t, double> widths;  // thousandths of an em
    double defaultWidth = 500;

    explicit Font(QPDFObjectHandle dict) {
        auto subtype = dict.getKey("/Subtype");
        composite = subtype.isName() && subtype.getName() == "/Type0";
        codeBytes = composite ? 2 : 1;
        if (auto map = dict.getKey("/ToUnicode"); map.isStream()) ReadToUnicode(map);
        if (composite) ReadComposite(dict);
        else ReadSimple(dict, subtype.isName() ? subtype.getName() : "");
    }

    void ReadToUnicode(QPDFObjectHandle stream) {
        auto buf = stream.getStreamData(qpdf_dl_generalized);
        auto t = CMapTokens(std::string(reinterpret_cast<const char*>(buf->getBuffer()), buf->getSize()));
        auto isHex = [&](size_t i) { return i < t.size() && t[i][0] == '<'; };
        for (size_t i = 0; i < t.size(); ++i) {
            if (t[i] == "begincodespacerange" && composite && isHex(i + 1)) {
                codeBytes = std::clamp(int(t[i + 1].size() / 2), 1, 4);
            } else if (t[i] == "beginbfchar") {
                for (++i; isHex(i) && isHex(i + 1); i += 2) toUnicode[HexValue(t[i])] = HexUtf16(t[i + 1]);
                --i;
            } else if (t[i] == "beginbfrange") {
                for (++i; isHex(i) && isHex(i + 1) && i + 2 < t.size();) {
                    uint32_t lo = HexValue(t[i]), hi = std::min(HexValue(t[i + 1]), lo + 0xFFFF);
                    i += 2;
                    if (t[i] == "[") {
                        for (++i; isHex(i); ++i)
                            if (lo <= hi) toUnicode[lo++] = HexUtf16(t[i]);
                        ++i;  // "]"
                    } else if (isHex(i)) {
                        std::wstring s = HexUtf16(t[i++]);
                        for (uint32_t c = lo; c <= hi && !s.empty(); ++c) {
                            toUnicode[c] = s;
                            ++s.back();
                        }
                    } else {
                        break;
                    }
                }
                --i;
            }
        }
    }

    void ReadComposite(QPDFObjectHandle dict) {
        auto kids = dict.getKey("/DescendantFonts");
        if (!kids.isArray() || !kids.getArrayNItems()) return;
        auto cid = kids.getArrayItem(0);
        if (!cid.isDictionary()) return;
        defaultWidth = Number(cid.getKey("/DW"), 1000);
        auto w = cid.getKey("/W");
        if (!w.isArray()) return;
        // "first [w1 w2 ...]" or "first last w".
        for (int i = 0, n = w.getArrayNItems(); i + 1 < n;) {
            uint32_t first = uint32_t(Number(w.getArrayItem(i)));
            auto second = w.getArrayItem(i + 1);
            if (second.isArray()) {
                for (int k = 0; k < second.getArrayNItems(); ++k)
                    widths[first + k] = Number(second.getArrayItem(k), defaultWidth);
                i += 2;
            } else {
                if (i + 2 >= n) break;
                uint32_t last = std::min(uint32_t(Number(second)), first + 0xFFFF);
                double v = Number(w.getArrayItem(i + 2), defaultWidth);
                for (uint32_t c = first; c <= last; ++c) widths[c] = v;
                i += 3;
            }
        }
    }

    void ReadSimple(QPDFObjectHandle dict, const std::string& subtype) {
        auto descriptor = dict.getKey("/FontDescriptor");
        bool symbolic = false;
        if (descriptor.isDictionary()) {
            symbolic = (int(Number(descriptor.getKey("/Flags"))) & 4) != 0;
            defaultWidth = Number(descriptor.getKey("/MissingWidth"), defaultWidth);
        }
        auto encoding = dict.getKey("/Encoding");
        std::string base = encoding.isName() ? encoding.getName() : "";
        auto differences = QPDFObjectHandle::newNull();
        if (encoding.isDictionary()) {
            if (auto b = encoding.getKey("/BaseEncoding"); b.isName()) base = b.getName();
            differences = encoding.getKey("/Differences");
        }
        // A symbolic font without a named encoding uses its own: nothing here tells what it draws. Type 3 fonts
        // only have their glyph names.
        if (!base.empty() || (!symbolic && subtype != "/Type3")) {
            UINT page = base == "/MacRomanEncoding" ? 10000 : 1252;
            for (int c = 32; c < 256; ++c) {
                char ch = char(c);
                wchar_t w = 0;
                if (MultiByteToWideChar(page, 0, &ch, 1, &w, 1) == 1) simple[c] = std::wstring(1, w);
            }
        }
        if (differences.isArray()) {
            int code = 0;
            for (int i = 0; i < differences.getArrayNItems(); ++i) {
                auto item = differences.getArrayItem(i);
                if (item.isInteger()) code = int(item.getIntValue());
                else if (item.isName() && code >= 0 && code < 256) simple[code++] = FromGlyphName(item.getName().substr(1));
            }
        }
        auto list = dict.getKey("/Widths");
        int first = int(Number(dict.getKey("/FirstChar")));
        if (list.isArray()) {
            // Type 3 widths are in glyph space.
            double scale = 1;
            if (auto m = dict.getKey("/FontMatrix"); subtype == "/Type3" && m.isArray() && m.getArrayNItems() == 6)
                scale = std::abs(Number(m.getArrayItem(0), 0.001)) * 1000;
            for (int i = 0; i < list.getArrayNItems(); ++i) widths[first + i] = Number(list.getArrayItem(i)) * scale;
        } else {
            // The standard 14 fonts may omit their widths.
            auto font = dict.getKey("/BaseFont");
            std::string name = font.isName() ? font.getName() : "";
            auto has = [&](const char* part) { return name.find(part) != std::string::npos; };
            defaultWidth = has("Courier") ? 600 : 500;
            if (!has("Courier")) {
                auto kind = has("Times")  ? StandardFont::Times
                            : has("Bold") ? StandardFont::HelveticaBold
                                          : StandardFont::Helvetica;
                for (int c = 32; c < 256; ++c) {
                    char ansi = 0;
                    if (simple[c].size() == 1 && WideCharToMultiByte(1252, 0, simple[c].data(), 1, &ansi, 1, nullptr, nullptr) == 1)
                        widths[c] = StandardCharWidth((unsigned char)ansi, kind);
                }
            }
        }
    }

    double Width(uint32_t code) const {
        auto it = widths.find(code);
        return it == widths.end() ? defaultWidth : it->second;
    }

    // Empty if the font does not say.
    std::wstring Text(uint32_t code) const {
        if (auto it = toUnicode.find(code); it != toUnicode.end()) return Clean(it->second);
        return !composite && code < 256 ? Clean(simple[code]) : std::wstring();
    }
};

// --- layout ---------------------------------------------------------------------------------------

// Glyphs become words and lines in the order the file draws them, which is the reading order in practically every
// document made by a word processor, also with columns.
class LineBuilder {
public:
    // (x, y): start of the glyph; (dx, dy): its advance; all in page space.
    void Add(const std::wstring& text, double x, double y, double dx, double dy, double ux, double uy, double size) {
        // Coordinates along and across the writing direction, so rotated text reads like any other.
        double along = x * ux + y * uy, across = x * uy - y * ux;  // `across` grows downwards
        double advance = dx * ux + dy * uy;
        bool blank = text.find_first_not_of(L' ') == std::wstring::npos;
        if (open_) {
            double em = std::max(size, size_);
            bool turned = std::abs(ux - ux_) + std::abs(uy - uy_) > 0.05;
            double gap = along - end_;
            if (turned || std::abs(across - base_) > em * 0.5 || gap < -em * 1.5 || gap > em * 6) EndLine();
            else if (gap > em * 0.17) EndWord();
        }
        if (blank) {
            if (open_) {
                EndWord();
                end_ = along + advance;
            }
            return;
        }
        if (!open_) {
            open_ = true;
            base_ = across;
            ux_ = ux;
            uy_ = uy;
        }
        if (word_.text.empty()) word_.box = {float(along), float(across - size * 0.8), 0, float(size)};
        word_.text += text;
        end_ = along + advance;
        size_ = size;
        word_.box.w = float(end_ - word_.box.x);
    }

    std::vector<OcrLine> Finish() {
        EndLine();
        return std::move(lines_);
    }

private:
    void EndWord() {
        if (word_.text.empty()) return;
        if (!line_.text.empty()) line_.text += L' ';
        line_.text += word_.text;
        line_.words.push_back(std::move(word_));
        word_ = {};
    }
    void EndLine() {
        EndWord();
        open_ = false;
        if (line_.words.empty()) return;
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (const auto& w : line_.words) {
            x0 = std::min(x0, w.box.x);
            y0 = std::min(y0, w.box.y);
            x1 = std::max(x1, w.box.x + w.box.w);
            y1 = std::max(y1, w.box.y + w.box.h);
        }
        line_.box = {x0, y0, x1 - x0, y1 - y0};
        lines_.push_back(std::move(line_));
        line_ = {};
    }

    std::vector<OcrLine> lines_;
    OcrLine line_;
    OcrWord word_;
    bool open_ = false;
    double end_ = 0, base_ = 0, size_ = 0, ux_ = 1, uy_ = 0;
};

// --- interpreter ----------------------------------------------------------------------------------

struct Page {
    LineBuilder lines;
    std::map<QPDFObjGen, std::shared_ptr<Font>> fonts;
    size_t known = 0, unknown = 0;
    bool images = false;
};

struct State {
    Matrix ctm;
    std::shared_ptr<Font> font;
    double size = 0, charSpace = 0, wordSpace = 0, scale = 1, leading = 0, rise = 0;
};

class Interpreter : public QPDFObjectHandle::ParserCallbacks {
public:
    Interpreter(Page& page, QPDFObjectHandle resources, State state, int depth)
        : page_(page), resources_(resources), s_(std::move(state)), depth_(depth) {}

    void handleObject(QPDFObjectHandle obj, size_t, size_t) override {
        if (!obj.isOperator()) {
            if (args_.size() < 64) args_.push_back(obj);
            return;
        }
        Run(obj.getOperatorValue());
        args_.clear();
    }
    void handleEOF() override {}

private:
    double Arg(size_t i) const { return i < args_.size() ? Number(args_[i]) : 0; }
    Matrix ArgMatrix() const { return {Arg(0), Arg(1), Arg(2), Arg(3), Arg(4), Arg(5)}; }

    QPDFObjectHandle Resource(const char* kind, const std::string& name) {
        if (!resources_.isDictionary()) return QPDFObjectHandle::newNull();
        auto dict = resources_.getKey(kind);
        return dict.isDictionary() ? dict.getKey(name) : QPDFObjectHandle::newNull();
    }

    void NextLine(double x, double y) {
        line_ = Mul({1, 0, 0, 1, x, y}, line_);
        text_ = line_;
    }

    void Run(const std::string& op) {
        if (op == "q") {
            if (stack_.size() < 256) stack_.push_back(s_);
        } else if (op == "Q") {
            if (!stack_.empty()) {
                s_ = stack_.back();
                stack_.pop_back();
            }
        } else if (op == "cm") {
            s_.ctm = Mul(ArgMatrix(), s_.ctm);
        } else if (op == "BT") {
            text_ = line_ = Matrix();
        } else if (op == "Tf") {
            if (args_.size() >= 2 && args_[0].isName()) SetFont(args_[0].getName());
            s_.size = Arg(1);
        } else if (op == "Tc") {
            s_.charSpace = Arg(0);
        } else if (op == "Tw") {
            s_.wordSpace = Arg(0);
        } else if (op == "Tz") {
            s_.scale = Arg(0) / 100;
        } else if (op == "TL") {
            s_.leading = Arg(0);
        } else if (op == "Ts") {
            s_.rise = Arg(0);
        } else if (op == "Td") {
            NextLine(Arg(0), Arg(1));
        } else if (op == "TD") {
            s_.leading = -Arg(1);
            NextLine(Arg(0), Arg(1));
        } else if (op == "Tm") {
            text_ = line_ = ArgMatrix();
        } else if (op == "T*") {
            NextLine(0, -s_.leading);
        } else if (op == "Tj") {
            if (!args_.empty()) Show(args_[0]);
        } else if (op == "'") {
            NextLine(0, -s_.leading);
            if (!args_.empty()) Show(args_[0]);
        } else if (op == "\"") {
            s_.wordSpace = Arg(0);
            s_.charSpace = Arg(1);
            NextLine(0, -s_.leading);
            if (args_.size() > 2) Show(args_[2]);
        } else if (op == "TJ") {
            if (args_.empty() || !args_[0].isArray()) return;
            for (auto& item : args_[0].getArrayAsVector()) {
                if (item.isString()) Show(item);
                else if (item.isNumber())
                    text_ = Mul({1, 0, 0, 1, -item.getNumericValue() / 1000 * s_.size * s_.scale, 0}, text_);
            }
        } else if (op == "Do") {
            if (!args_.empty() && args_[0].isName()) Draw(Resource("/XObject", args_[0].getName()));
        } else if (op == "EI") {
            page_.images = true;
        }
    }

    void SetFont(const std::string& name) {
        auto dict = Resource("/Font", name);
        s_.font.reset();
        if (!dict.isDictionary()) return;
        if (!dict.isIndirect()) {
            s_.font = std::make_shared<Font>(dict);
            return;
        }
        auto& cached = page_.fonts[dict.getObjGen()];
        if (!cached) cached = std::make_shared<Font>(dict);
        s_.font = cached;
    }

    void Draw(QPDFObjectHandle object) {
        if (!object.isStream()) return;
        auto dict = object.getDict();
        auto subtype = dict.getKey("/Subtype");
        if (!subtype.isName()) return;
        if (subtype.getName() == "/Image") page_.images = true;
        if (subtype.getName() != "/Form" || depth_ >= 8) return;
        State inner = s_;
        if (auto m = dict.getKey("/Matrix"); m.isArray() && m.getArrayNItems() == 6) {
            auto v = m.getArrayAsVector();
            inner.ctm = Mul({Number(v[0]), Number(v[1]), Number(v[2]), Number(v[3]), Number(v[4]), Number(v[5])}, s_.ctm);
        }
        auto res = dict.getKey("/Resources");
        Interpreter form(page_, res.isDictionary() ? res : resources_, inner, depth_ + 1);
        QPDFPageObjectHelper(object).parseContents(&form);
    }

    void Show(QPDFObjectHandle str) {
        if (!str.isString()) return;
        std::string bytes = str.getStringValue();
        if (!s_.font) {
            page_.unknown += bytes.size();
            return;
        }
        const Font& font = *s_.font;
        size_t step = size_t(font.codeBytes);
        for (size_t i = 0; i + step <= bytes.size(); i += step) {
            uint32_t code = 0;
            for (size_t k = 0; k < step; ++k) code = code << 8 | (unsigned char)bytes[i + k];
            double advance = font.Width(code) / 1000 * s_.size + s_.charSpace;
            if (step == 1 && code == 32) advance += s_.wordSpace;
            advance *= s_.scale;

            Matrix m = Mul(text_, s_.ctm);
            double height = std::hypot(m.c, m.d) * std::abs(s_.size), length = std::hypot(m.a, m.b);
            std::wstring text = font.Text(code);
            bool known = !text.empty() && !std::any_of(text.begin(), text.end(), [](wchar_t c) {
                return c < 32 || c == 0xFFFD || (c >= 0xE000 && c < 0xF900);  // private use: no meaning
            });
            if (known) ++page_.known;
            else ++page_.unknown;
            if (known && height > 0.1 && length > 0) {
                double sign = s_.size < 0 ? -1 : 1;
                page_.lines.Add(text, m.e + m.c * s_.rise, m.f + m.d * s_.rise, m.a * advance, m.b * advance,
                                m.a / length * sign, m.b / length * sign, height);
            }
            text_ = Mul({1, 0, 0, 1, advance, 0}, text_);
        }
    }

    Page& page_;
    QPDFObjectHandle resources_;
    State s_;
    int depth_;
    std::vector<State> stack_;
    Matrix text_, line_;
    std::vector<QPDFObjectHandle> args_;
};

}  // namespace

std::vector<PdfPageText> PdfExtractText(const fs::path& in, const std::function<void(int, int)>& progress) {
    std::vector<PdfPageText> out;
    auto data = ReadFileBytes(in);
    try {
        QPDF pdf;
        pdf.setSuppressWarnings(true);
        pdf.processMemoryFile("pdf", reinterpret_cast<const char*>(data.data()), data.size());
        auto pages = QPDFPageDocumentHelper(pdf).getAllPages();
        std::map<QPDFObjGen, std::shared_ptr<Font>> fonts;
        for (size_t i = 0; i < pages.size(); ++i) {
            CheckCancelled();
            progress(int(i), int(pages.size()));
            Page page;
            page.fonts = std::move(fonts);
            PdfPageText result;
            try {
                Interpreter run(page, pages[i].getAttribute("/Resources", false), State(), 0);
                pages[i].parseContents(&run);
                result.lines = page.lines.Finish();
                size_t total = page.known + page.unknown;
                // A few characters over an image are a page number or a stamp on a scan.
                result.reliable = total > 0 && page.unknown * 20 <= total && !(page.images && page.known < 60);
            } catch (const std::exception&) {
                result = {};  // damaged page: OCR can still read what a viewer shows
            }
            fonts = std::move(page.fonts);
            out.push_back(std::move(result));
        }
    } catch (const QPDFExc& e) {
        if (e.getErrorCode() == qpdf_e_password) Fail(T(L"El PDF está protegido con contraseña"));
        out.clear();  // the caller falls back to OCR
    } catch (const std::exception&) {
        out.clear();
    }
    return out;
}
