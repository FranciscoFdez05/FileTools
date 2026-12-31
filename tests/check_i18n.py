"""Checks the translations: every T(L"...") has an English text in src/i18n.cpp, and no Spanish text in the code is
shown without going through T()."""
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "src"
LITERALS = re.compile(r'(?:L"(?:[^"\\\n]|\\.)*"\s*)+')
ACCENT = re.compile(r"[áéíóúñüÁÉÍÓÚÑ¿¡]")
# Tables translated where they are used, and file names of the program's own data.
DEFERRED = re.compile(r"constexpr const wchar_t\*|const Aspect kAspects")


def joined(text):
    return "".join(re.findall(r'L"((?:[^"\\\n]|\\.)*)"', text))


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    table = (SRC / "i18n.cpp").read_text("utf-8")
    known = dict(re.findall(r'\{L"((?:[^"\\\n]|\\.)*)",\s*L"((?:[^"\\\n]|\\.)*)"\}', table))
    problems = []
    for path in sorted(SRC.glob("*.cpp")):
        if path.name == "i18n.cpp":
            continue
        code = re.sub(r"^\s*//.*$", "", path.read_text("utf-8"), flags=re.M)
        for m in LITERALS.finditer(code):
            text = joined(m.group())
            line = f"{path.name}: {text[:80]!r}"
            if code[max(0, m.start() - 2):m.start()] == "T(":
                if text not in known:
                    problems.append("sin traducir  " + line)
            elif ACCENT.search(text):
                statement = code[max(code.rfind(";", 0, m.start()), 0):m.start()]
                if DEFERRED.search(statement):
                    if text not in known and text != "Español":
                        problems.append("sin traducir  " + line)
                else:
                    problems.append("sin T()       " + line)
    for es, en in known.items():
        if es[:1] == " " != en[:1] or es[-1:] == " " != en[-1:]:
            problems.append(f"espacios      {es!r} -> {en!r}")
    print("\n".join(problems) or f"{len(known)} textos traducidos, ninguno pendiente")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
