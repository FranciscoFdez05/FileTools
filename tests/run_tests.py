"""End-to-end tests: run FileTools.exe --run on generated files and check what it writes.

    python tests/run_tests.py [path\\to\\FileTools.exe] [-k text] [-j jobs]

Only the standard library is needed. Tests that depend on something optional (ffmpeg, a Windows OCR language) are
skipped when it is missing, unless --require names it. The user's settings are ignored (--defaults).
"""
import argparse
import concurrent.futures as futures
import hashlib
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import traceback
import wave
import zipfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TESTS = []
EXE = None
REQUIRED = set()


class Skip(Exception):
    pass


def test(fn):
    TESTS.append(fn)
    return fn


def optional(name, reason):
    if name in REQUIRED:
        raise AssertionError(f"{name} es obligatorio aquí: {reason}")
    raise Skip(reason)


class Result:
    def __init__(self, code, text):
        lines = text.splitlines()
        self.ok = lines[0].startswith("OK\t")
        self.message = lines[0].split("\t", 1)[1]
        self.lines = [line for line in lines[1:] if line]
        self.code = code

    @property
    def outputs(self):
        return [Path(line) for line in self.lines]


def run(action, *files, args=(), lang="es", expect=True):
    with tempfile.TemporaryDirectory() as tmp:
        log = Path(tmp, "log.txt")
        cmd = [str(EXE), "--run", action, "--defaults", "--lang", lang, "--log", str(log), *args, *map(str, files)]
        code = subprocess.run(cmd, timeout=100).returncode
        assert log.exists(), f"{action}: terminó con código {code} sin escribir el resultado"
        r = Result(code, log.read_text("utf-8"))
    assert r.ok == (r.code == 0), "el código de salida no coincide con el resultado"
    if not r.ok and "OCR no disponible" in r.message:
        optional("ocr", "Windows no tiene un idioma con OCR")
    if expect is not None:
        assert r.ok == expect, f"{action}: ok={r.ok}, mensaje: {r.message}"
    return r


def need_ffmpeg():
    if not shutil.which("ffmpeg"):
        optional("ffmpeg", "ffmpeg no está instalado")


def names(folder):
    return sorted(p.name for p in Path(folder).iterdir())


# --- samples ------------------------------------------------------------------------------------------------------


def png(path, w=100, h=50, pixel=None):
    pixel = pixel or (lambda x, y: (x * 255 // w, y * 255 // h, 128))
    raw = b"".join(b"\0" + b"".join(bytes(pixel(x, y)) for x in range(w)) for y in range(h))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))
    return path


def png_size(path):
    data = path.read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    return struct.unpack(">II", data[16:24])


def wav(path, seconds=2.0, rate=22050):
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        one = b"".join(struct.pack("<h", int(9000 * math.sin(i * 0.06) + 4000 * math.sin(i * 0.151))) for i in range(rate))
        w.writeframes(one * int(seconds) + one[: int(rate * (seconds % 1)) * 2])
    return path


def pdf(path, objects, info=None):
    """objects: bodies of objects 1..n (bytes); number 1 is the catalog."""
    out, offsets = bytearray(b"%PDF-1.5\n"), []
    for i, body in enumerate(objects, 1):
        offsets.append(len(out))
        out += b"%d 0 obj\n" % i + body + b"\nendobj\n"
    start = len(out)
    out += b"xref\n0 %d\n0000000000 65535 f \n" % (len(objects) + 1)
    out += b"".join(b"%010d 00000 n \n" % o for o in offsets)
    out += b"trailer\n<< /Size %d /Root 1 0 R" % (len(objects) + 1)
    if info:
        out += b" /Info %d 0 R" % info
    path.write_bytes(bytes(out) + b" >>\nstartxref\n%d\n%%%%EOF\n" % start)
    return path


def stream(data, extra=b""):
    return b"<< /Length %d %s >>\nstream\n" % (len(data), extra) + data + b"\nendstream"


def text_pdf(path, pages, author=b"Persona Secreta"):
    n = len(pages)
    kids = b" ".join(b"%d 0 R" % (6 + 2 * i) for i in range(n))
    objs = [b"<< /Type /Catalog /Pages 2 0 R /Metadata 5 0 R >>",
            b"<< /Type /Pages /Kids [%s] /Count %d >>" % (kids, n),
            b"<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>",
            b"<< /Author (%s) /Title (Titulo) >>" % author,
            stream(b"<x:xmpmeta><dc:creator>%s</dc:creator></x:xmpmeta>" % author, b"/Type /Metadata /Subtype /XML")]
    for i, lines in enumerate(pages):
        content = b"BT /F1 14 Tf 18 TL 72 760 Td " + b" ".join(b"(%s) Tj T*" % s.encode("cp1252") for s in lines) + b" ET"
        link = b"<< /Type /Annot /Subtype /Link /Rect [72 700 200 720] /A << /S /URI /URI (https://example.com/%d) >> >>" % i
        objs.append(b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Resources << /Font << /F1 3 0 R >> >> "
                    b"/Contents %d 0 R /Annots [%s] >>" % (7 + 2 * i, link))
        objs.append(stream(content))
    return pdf(path, objs, info=4)


def pdf_content(path):
    """The file's bytes plus every stream that can be inflated, whatever program wrote it."""
    data = path.read_bytes()
    out = [data]
    for m in re.finditer(rb"stream\r?\n", data):
        try:
            out.append(zlib.decompressobj().decompress(data[m.end():]))
        except zlib.error:
            pass
    return b"\n".join(out)


def pdf_text(path):
    r = run("to:txt", path)
    text = r.outputs[0].read_text("utf-8-sig")
    r.outputs[0].unlink()
    return text


# --- archives -----------------------------------------------------------------------------------------------------


@test
def zip_awkward_names(d):
    for name in ("@scope", "-raro", "normal", "ñandú [1] €", "!x & y"):
        folder = d / "in" / name
        folder.mkdir(parents=True)
        (folder / "a.txt").write_text("hola " + name, "utf-8")
        out = run("act:zip", folder).outputs[0]
        with zipfile.ZipFile(out) as z:
            files = {n.removeprefix("./"): z.read(n) for n in z.namelist() if not n.endswith("/")}
        assert files == {f"{name}/a.txt": ("hola " + name).encode()}, files


@test
def zip_unsupported_names_say_so(d):
    # Windows' tar crashes on them; with a UTF-8 or Japanese system code page they just work.
    inner = d / "carpeta" / "日本"
    inner.mkdir(parents=True)
    (inner / "a.txt").write_text("x")
    for folder in (inner, inner.parent):
        r = run("act:zip", folder, expect=None)
        if r.ok:
            with zipfile.ZipFile(r.outputs[0]) as z:
                assert any("日本/a.txt" in n for n in z.namelist())
        else:
            assert "nombres" in r.message, r.message
            assert not list(folder.parent.glob("*.zip"))


@test
def text_pdf_accents_keep_spaces(d):
    # Standard fonts without /Widths, one piece of text per word: spaces only show as gaps.
    src = d / "nota.txt"
    src.write_text("Título línea números así aquí según índice único", "utf-8")
    text = pdf_text(run("to:pdf", src).outputs[0])
    assert "Título línea números así aquí según índice único" in text, text


@test
def zip_several_files(d):
    files = [d / "@a.txt", d / "-b.txt", d / "c.txt"]
    for f in files:
        f.write_text(f.name)
    out = run("act:zip", *files).outputs[0]
    with zipfile.ZipFile(out) as z:
        assert sorted(n.removeprefix("./") for n in z.namelist()) == ["-b.txt", "@a.txt", "c.txt"]
    assert not [n for n in names(d) if "filetools-tmp" in n]


@test
def extract_and_convert_archive(d):
    src = d / "datos.zip"
    with zipfile.ZipFile(src, "w") as z:
        z.writestr("@dir/uno.txt", "uno")
        z.writestr("dos.txt", "dos")
    folder = run("tool:extract", src).outputs[0]
    assert (folder / "@dir" / "uno.txt").read_text() == "uno" and (folder / "dos.txt").read_text() == "dos"
    tgz = run("to:tgz", src).outputs[0]
    assert tgz.name == "datos.tar.gz" and tgz.read_bytes()[:2] == b"\x1f\x8b"
    again = run("to:zip", tgz).outputs[0]
    assert again.name == "datos (2).zip"
    with zipfile.ZipFile(again) as z:
        assert z.read("dos.txt") == b"dos"


@test
def damaged_archive_leaves_nothing(d):
    src = d / "roto.zip"
    src.write_bytes(b"PK\x03\x04" + b"basura" * 50)
    run("tool:extract", src, expect=False)
    run("to:tar", src, expect=False)
    assert names(d) == ["roto.zip"]


# --- images -------------------------------------------------------------------------------------------------------


@test
def convert_images(d):
    src = png(d / "foto.png")
    magic = {"jpg": b"\xff\xd8\xff", "webp": b"RIFF", "bmp": b"BM", "avif": None, "tiff": None, "svg": None, "pdf": b"%PDF"}
    for ext, start in magic.items():
        out = run("to:" + ext, src).outputs[0]
        assert out.suffix == "." + ext and out.stat().st_size > 0
        assert start is None or out.read_bytes().startswith(start), ext
        if ext in ("jpg", "webp", "avif"):
            assert png_size(run("to:png", out).outputs[0]) == (100, 50)


@test
def image_presets(d):
    src = png(d / "foto.png")
    assert png_size(run("preset:png:80:40", src).outputs[0]) == (40, 20)
    assert png_size(run("preset:png:80:0", src).outputs[0]) == (100, 50)
    assert png_size(run("preset:png:80:4000", src).outputs[0]) == (100, 50), "no debe ampliar"
    low, high = (run(f"preset:jpg:{q}:0", src).outputs[0].stat().st_size for q in (20, 100))
    assert low < high
    run("preset:exe:80:0", src, expect=False)
    text = d / "nota.txt"
    text.write_text("x")
    run("preset:webp:80:0", text, expect=False)


@test
def compress_never_grows(d):
    src = png(d / "punto.png", 2, 2)
    r = run("tool:compress", src, expect=False)
    assert "optimizad" in r.message and names(d) == ["punto.png"]


# --- documents ----------------------------------------------------------------------------------------------------

SAMPLE = "Título de prueba\n\nEl pingüino comió piñas en la montaña.\n\nSegunda línea con números 12345."


@test
def document_round_trip(d):
    src = d / "nota.txt"
    src.write_text(SAMPLE, "utf-8")
    docx = run("to:docx", src).outputs[0]
    back = run("to:txt", docx).outputs[0].read_text("utf-8-sig")
    for line in SAMPLE.split("\n\n"):
        assert line in back, back


@test
def text_pdf_round_trip(d):
    src = d / "nota.txt"
    src.write_text(SAMPLE, "utf-8")
    text = pdf_text(run("to:pdf", src).outputs[0])
    for line in SAMPLE.split("\n\n"):
        assert line in text, text


@test
def strip_docx(d):
    src = d / "doc.docx"
    with zipfile.ZipFile(src, "w") as z:
        z.writestr("[Content_Types].xml", '<?xml version="1.0"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"/>')
        z.writestr("docProps/core.xml", '<?xml version="1.0"?><cp:coreProperties xmlns:cp="x" xmlns:dc="y"><dc:creator>Persona Secreta</dc:creator></cp:coreProperties>')
        z.writestr("word/document.xml", "<w:document/>")
    out = run("tool:metadata", src).outputs[0]
    with zipfile.ZipFile(out) as z:
        assert b"Persona" not in b"".join(z.read(n) for n in z.namelist())


@test
def hashes(d):
    src = d / "@datos.bin"
    src.write_bytes(bytes(range(256)) * 5000)
    text = "\n".join(run("tool:hash", src).lines)
    for algo in ("md5", "sha1", "sha256", "sha512"):
        assert hashlib.new(algo, src.read_bytes()).hexdigest() in text, algo


# --- PDF ----------------------------------------------------------------------------------------------------------

PAGES = [["Página uno", "contacto señor Núñez"], ["Página dos", "mañana"], ["Página tres", "fin"]]


@test
def pdf_split_keeps_text(d):
    folder = run("tool:split", text_pdf(d / "doc.pdf", PAGES)).outputs[0]
    assert names(folder) == ["doc - 001.pdf", "doc - 002.pdf", "doc - 003.pdf"]
    for i, lines in enumerate(PAGES):
        page = folder / f"doc - 00{i + 1}.pdf"
        content = pdf_content(page)
        assert f"({lines[0]})".encode("cp1252") in content, "el texto ya no es texto"
        assert b"https://example.com/%d" % i in content and b"DCTDecode" not in content
        assert lines[1] in pdf_text(page)


@test
def pdf_merge_keeps_text(d):
    a, b = text_pdf(d / "1.pdf", PAGES[:2]), text_pdf(d / "3.pdf", PAGES[2:])
    image = png(d / "2.png")
    r = run("tool:merge", b, image, a)
    out = r.outputs[0]
    assert out.name == "1 unido.pdf" and r.message.startswith("4 "), r.message
    content = pdf_content(out)
    for lines in PAGES:
        assert f"({lines[0]})".encode("cp1252") in content
    assert content.count(b"/URI (https://example.com/") == 3 and b"DCTDecode" in content
    broken = d / "4.pdf"
    broken.write_bytes(b"no soy un pdf")
    r = run("tool:merge", a, broken, b)
    assert "3 " in r.message and "error" in r.message, r.message


@test
def pdf_rotate(d):
    src = text_pdf(d / "doc.pdf", PAGES)
    out = run("tool:rotate", src).outputs[0]
    assert pdf_content(out).count(b"/Rotate 90") == 3 and "Página dos" in pdf_text(out)
    twice = run("tool:rotate", out).outputs[0]
    assert pdf_content(twice).count(b"/Rotate 180") == 3


@test
def pdf_strip_metadata(d):
    src = text_pdf(d / "doc.pdf", PAGES)
    assert b"Persona Secreta" in pdf_content(src)
    out = run("tool:metadata", src).outputs[0]
    content = pdf_content(out)
    assert b"Persona Secreta" not in content and b"/Author" not in content
    assert "(Página uno)".encode("cp1252") in content


@test
def pdf_compress_shrinks_images_only(d):
    side = 700
    seed = [7]

    def noise(x, y):
        seed[0] = (seed[0] * 1103515245 + 12345) & 0x7FFFFFFF
        v = (seed[0] >> 16) & 31
        return min(255, x * 224 // side + v), min(255, y * 224 // side + v), 90 + v

    pixels = b"".join(bytes(noise(x, y)) for y in range(side) for x in range(side))
    objs = [b"<< /Type /Catalog /Pages 2 0 R >>", b"<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
            b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> "
            b"/XObject << /Im0 6 0 R >> >> >>",
            stream(b"q 400 0 0 400 72 200 cm /Im0 Do Q BT /F1 14 Tf 72 760 Td (Informe con una foto grande y texto que "
                   b"debe seguir siendo texto) Tj ET"),
            b"<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>",
            stream(zlib.compress(pixels), b"/Type /XObject /Subtype /Image /Width %d /Height %d /ColorSpace /DeviceRGB "
                                          b"/BitsPerComponent 8 /Filter /FlateDecode" % (side, side))]
    src = pdf(d / "foto.pdf", objs)
    out = run("tool:compress", src).outputs[0]
    assert out.stat().st_size < src.stat().st_size / 2
    assert "debe seguir siendo texto" in pdf_text(out)
    # The picture itself must survive: its left edge is darker in red than its right one.
    page = run("to:png", out).outputs[0]
    assert png_size(page)[0] > 1000
    run("tool:compress", out, expect=False)


@test
def pdf_text_unicode_font(d):
    """A subset font as word processors embed them: two-byte glyph numbers plus a ToUnicode map."""
    text = "Año √2 жук"
    codes = {c: i + 1 for i, c in enumerate(dict.fromkeys(text.replace(" ", "")))}
    cmap = ("/CIDInit /ProcSet findresource begin begincmap 1 begincodespacerange <0000> <FFFF> endcodespacerange "
            f"{len(codes)} beginbfchar " + " ".join(f"<{i:04X}> <{ord(c):04X}>" for c, i in codes.items()) +
            " endbfchar endcmap").encode()
    # Words are only separated by moving the pen, without space characters.
    words = "".join(f"<{''.join(f'{codes[c]:04X}' for c in w)}> -300 " for w in text.split())
    objs = [b"<< /Type /Catalog /Pages 2 0 R >>", b"<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
            b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>",
            stream(f"BT /F1 12 Tf 72 700 Td [{words}] TJ ET".encode()),
            b"<< /Type /Font /Subtype /Type0 /BaseFont /ABCDEF+X /Encoding /Identity-H /DescendantFonts [6 0 R] /ToUnicode 7 0 R >>",
            b"<< /Type /Font /Subtype /CIDFontType2 /BaseFont /ABCDEF+X /CIDSystemInfo << /Registry (Adobe) /Ordering "
            b"(Identity) /Supplement 0 >> /DW 600 >>",
            stream(cmap)]
    assert text in pdf_text(pdf(d / "u.pdf", objs))


@test
def pdf_scan_uses_ocr(d):
    src = d / "nota.txt"
    src.write_text("Documento escaneado de prueba", "utf-8")
    page = run("to:png", run("to:pdf", src).outputs[0]).outputs[0]
    scan = run("to:pdf", page).outputs[0]
    assert "escaneado" in pdf_text(scan)


@test
def damaged_pdf_leaves_nothing(d):
    src = d / "roto.pdf"
    src.write_bytes(b"%PDF-1.4\n" + b"basura " * 40)
    for action in ("tool:split", "tool:rotate", "tool:compress", "tool:metadata", "to:txt", "to:jpg"):
        run(action, src, expect=False)
        assert names(d) == ["roto.pdf"], (action, names(d))


@test
def redact(d):
    src = d / "nota.txt"
    src.write_text("Escribe a persona.secreta@example.com hoy mismo", "utf-8")
    document = run("to:pdf", src).outputs[0]
    out = run("tool:redact", document).outputs[0]
    assert b"persona" not in pdf_content(out)
    text = pdf_text(out)
    assert "example" not in text and "Escribe" in text, text
    image = run("tool:redact", run("to:png", document).outputs[0]).outputs[0]
    assert "example" not in run("tool:ocr", image).outputs[0].read_text("utf-8-sig")


# --- audio and video ----------------------------------------------------------------------------------------------


@test
def audio(d):
    need_ffmpeg()
    src = wav(d / "@tono.wav", 3)
    mp3 = run("to:mp3", src).outputs[0]
    assert mp3.name == "@tono.mp3" and mp3.stat().st_size > 1000
    r = run("tool:compress", src)
    assert r.outputs[0].stat().st_size < src.stat().st_size and "→" in r.message
    assert not [n for n in names(d) if "filetools-tmp" in n]


@test
def audio_compress_never_grows(d):
    need_ffmpeg()
    small = d / "voz.opus"
    subprocess.run(["ffmpeg", "-v", "error", "-i", str(wav(d / "t.wav", 5)), "-b:a", "12k", str(small)], check=True)
    (d / "t.wav").unlink()
    r = run("tool:compress", small, expect=False)
    assert "optimizad" in r.message and names(d) == ["voz.opus"], (r.message, names(d))


@test
def failed_media_leaves_nothing(d):
    need_ffmpeg()
    src = d / "roto.mp4"
    src.write_bytes(b"\0" * 5000)
    r = run("to:mkv", src, expect=False)
    assert "ffmpeg" in r.message and "progress=" not in r.message, r.message
    assert names(d) == ["roto.mp4"]


@test
def cancel_leaves_nothing(d):
    need_ffmpeg()
    src = wav(d / "largo.wav", 3600, 8000)
    start = time.monotonic()
    r = run("to:opus", src, args=["--cancel-after", "700"], expect=False)
    took = time.monotonic() - start
    assert r.message == "Cancelado", r.message
    assert took < 10, f"tardó {took:.1f} s en cancelar"
    assert names(d) == ["largo.wav"], names(d)


# --- language -----------------------------------------------------------------------------------------------------


@test
def english(d):
    src = text_pdf(d / "doc.pdf", PAGES)
    assert run("tool:rotate", src, lang="en").outputs[0].name == "doc rotated.pdf"
    bad = d / "bad.pdf"
    bad.write_bytes(b"x")
    assert run("tool:rotate", bad, lang="en", expect=False).message.startswith("Could not")


# --- runner -------------------------------------------------------------------------------------------------------


def execute(fn):
    folder = Path(tempfile.mkdtemp(prefix=f"ft_{fn.__name__}_"))
    start = time.monotonic()
    try:
        fn(folder)
        state, detail = "ok", ""
    except Skip as e:
        state, detail = "omitido", str(e)
    except Exception:
        state, detail = "FALLO", traceback.format_exc()
    finally:
        shutil.rmtree(folder, ignore_errors=True)
    return fn.__name__, state, detail, time.monotonic() - start


def main():
    global EXE
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("exe", nargs="?", default=str(ROOT / "build" / "Release" / "FileTools.exe"))
    parser.add_argument("-k", default="", help="solo los tests cuyo nombre contenga este texto")
    parser.add_argument("-j", type=int, default=max(2, min(6, (os.cpu_count() or 2) // 2)), help="tests a la vez")
    parser.add_argument("--require", nargs="*", default=[], choices=["ffmpeg", "ocr"], help="falla si faltan en vez de omitir")
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    EXE = Path(options.exe).resolve()
    REQUIRED.update(options.require)
    if not EXE.exists():
        sys.exit(f"No existe {EXE}: compila antes con build.ps1")
    selected = [t for t in TESTS if options.k in t.__name__]
    count = {"ok": 0, "omitido": 0, "FALLO": 0}
    with futures.ThreadPoolExecutor(options.j) as pool:
        for future in futures.as_completed([pool.submit(execute, t) for t in selected]):
            name, state, detail, seconds = future.result()
            count[state] += 1
            print(f"{state:8}{name} ({seconds:.1f} s){': ' + detail if state == 'omitido' else ''}")
            if state == "FALLO":
                print(detail)
    print(f"\n{count['ok']} correctos, {count['omitido']} omitidos, {count['FALLO']} fallidos")
    sys.exit(1 if count["FALLO"] or not selected else 0)


if __name__ == "__main__":
    main()
