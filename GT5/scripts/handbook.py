#!/usr/bin/env python3
"""The handbook for modders: every source file of the port and every function in it, made from the source's own comments.

    python scripts/handbook.py make  [--out <folder>] [--runtime <ps3recomp>]     writes the pages (default: docs/handbook)
    python scripts/handbook.py check [--runtime <ps3recomp>]                      what is missing or no longer true; exit 1

The pages are never written by hand and never kept in the developer's tree: export_share.py makes them out of what it has just put
together, so they can't be old. By hand is only docs/handbook/README.md, the way into it; check looks up every file, function and
setting named there, and that every source file says at its top what it is for.

Works in the shared repository and in the developer's tree (there the list in export_share.py says what is shared).
"""
import argparse
import ast
import fnmatch
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
GUIDE = "docs/handbook/README.md"

# A page of the handbook: name, title, what is on it, the files (first fit counts; the path in the shared repository)
PAGES = [
    ("natives", "The game's functions written anew", "single functions of the game as native code, and how they are proven to be the same", "GT5/src/native/*"),
    ("engine", "Speed, time, memory and starting up", "the frame rate, waiting, threads, what happens before the first picture, the logs",
     "GT5/src/gt5_carworkers*|GT5/src/gt5_modelfirst*|GT5/src/gt5_arrayguard*|GT5/src/gt5_loadwait*|GT5/src/gt5_threadstats*"),
    ("driving", "Driving and controllers", "pads, wheels, vibration, grip, driving aids, the car data for other programs",
     "GT5/src/gt5_pad*|GT5/src/*wheel*|GT5/src/*vibration*|GT5/src/*grip*|GT5/src/*autopilot*|GT5/src/*telemetry*|GT5/src/gt5_gt7*|GT5/src/*keys*|GT5/src/*tilt*|GT5/src/*brake*|GT5/src/*hard*|GT5/src/*aid*|GT5/src/*driven*|GT5/src/*moves*|GT5/src/*stepblend*|GT5/src/*ffb*"),
    ("sound", "Sound and music", "engine sounds, music, the voices", "GT5/src/*audio*|GT5/src/*music*|GT5/src/*snd*|GT5/src/*sound*|GT5/src/*spotter*|GT5/src/*engineer*|GT5/src/*atrac*"),
    ("films", "Films", "GT TV, the opening, recording", "GT5/src/*movie*|GT5/src/*video*|GT5/src/*film*|GT5/src/*gttv*|GT5/src/*rec_*|GT5/src/*recorder*"),
    ("menus", "Menus and the race display", "the port's own F1 menu, the race display, texts, the way through the game's menus",
     "GT5/src/menu/*|GT5/src/*hud*|GT5/src/*menu*|GT5/src/*radar*|GT5/src/*lapline*|GT5/src/*passcard*|GT5/src/*moments*|GT5/src/*units*|GT5/src/*glyph*|GT5/src/*text*|GT5/src/*names*|GT5/src/*dashboard*|GT5/src/*grim*"),
    ("cameras", "Cameras and the cockpit", "free camera, field of view, wide screens, mirrors, the windows",
     "GT5/src/*cam*|GT5/src/*cockpit*|GT5/src/*widescreen*|GT5/src/*steadyview*|GT5/src/*headtrack*|GT5/src/*mirror*|GT5/src/*glass*|GT5/src/*chase*|GT5/src/*fov*|GT5/src/*split*|GT5/src/*view*"),
    ("picture", "What the picture is made of", "light, shadows, rain, trees, crowd, car models, photos, anti-aliasing",
     "GT5/src/*shadow*|GT5/src/*rain*|GT5/src/*tree*|GT5/src/*crowd*|GT5/src/*scenery*|GT5/src/*smoke*|GT5/src/*lamp*|GT5/src/*glare*|GT5/src/*carlod*|GT5/src/*cardirt*|GT5/src/*texcars*|GT5/src/*detail*|GT5/src/*bump*|GT5/src/*photo*|GT5/src/*cover*|GT5/src/aa/*|GT5/src/upscale/*|GT5/src/*light*|GT5/src/*sky*|GT5/src/*wiper*|GT5/src/*shader*"),
    ("races", "Races, career and what mods change", "cars' numbers, events, the career, replays, ghosts, saves, mods' files",
     "GT5/src/*career*|GT5/src/*mod*|GT5/src/*car*|GT5/src/*race*|GT5/src/*event*|GT5/src/*ghost*|GT5/src/*replay*|GT5/src/*save*|GT5/src/*endurance*|GT5/src/*course*|GT5/src/*timeline*|GT5/src/*highlight*|GT5/src/*onemake*|GT5/src/*bspec*|GT5/src/*track*|GT5/src/*pinkslip*|GT5/src/*lap*"),
    ("online", "Playing together", "LAN and online rooms, parties, chat, Discord", "GT5/src/*lan*|GT5/src/*net*|GT5/src/*party*|GT5/src/*chat*|GT5/src/*lobby*|GT5/src/*discord*|GT5/src/*room*|GT5/src/*psp*|GT5/src/*http*|GT5/src/*profile*"),
    ("launcher", "The launcher", "the Windows program that sets everything up", "launcher/*"),
    ("coursemaker", "The Course Maker", "the track editor", "coursemaker/*"),
    ("scripts", "Scripts", "setting up, building, saves, mods, looking into the game", "GT5/scripts/*|GT5/lang/*|*.ps1|*.py"),
    ("building", "Building and tests", "CMake, Linux, the tests that need no game", "GT5/linux/*|GT5/cmake/*|GT5/CMakeLists.txt|*.sh"),
]
CODE = (".c", ".cpp", ".h", ".inc", ".hpp", ".cs", ".py", ".ps1", ".sh")
NOT = ("GT5/third_party/*", "*/imgui/*", "*/smaa/*", "*gt5_glyph_art.c", "*/SettingsTable.cs", "GT5/scripts/ps3_unlock.py")      # other people's code, tables made by a script
RUNTIME = [("runtime-vulkan", "The runtime: the picture with Vulkan", "libs/video/*vulkan*|libs/video/*_vk*|libs/video/*spirv*"),
           ("runtime-dx12", "The runtime: the picture with DirectX 12", "libs/video/*d3d12*|libs/video/*dx12*|libs/video/rsx_live_draw*|libs/video/*hlsl*"),
           ("runtime-picture", "The runtime: the picture, for both", "libs/video/*"), ("runtime-devices", "The runtime: sound, films, controllers, network, files", "libs/*"),
           ("runtime-machine", "The runtime: the processors and the system calls", "runtime/*|include/*")]


# ---- which files ----
def shared_files(root):
    """{path in the shared repository: path here}"""
    out = {}
    if os.path.isdir(os.path.join(root, "share_docs")):                # the developer's tree
        with open(os.path.join(root, "export_share.py"), encoding="utf-8") as f:
            tree = ast.parse(f.read())
        lists = {}
        for n in tree.body:
            if isinstance(n, (ast.Assign, ast.AugAssign)):
                t = n.targets[0] if isinstance(n, ast.Assign) else n.target
                if isinstance(t, ast.Name) and t.id in ("FILES", "SKIP_SCRIPTS"):
                    lists.setdefault(t.id, []).extend(x.value for x in ast.walk(n.value) if isinstance(x, ast.Constant) and isinstance(x.value, str))
        for rel in lists["FILES"]:
            out["GT5/" + rel] = os.path.join(root, "GT5", *rel.split("/"))
        for name in os.listdir(os.path.join(root, "GT5", "scripts")):
            if name.endswith((".py", ".ps1", ".cmd", ".sh")) and name not in lists["SKIP_SCRIPTS"]:
                out["GT5/scripts/" + name] = os.path.join(root, "GT5", "scripts", name)
        base, skip = os.path.join(root, "share_docs"), ()
    else:
        base, skip = root, (".git", "ps3recomp", "input", "vfs", "generated", "spu", "build", "build-check", "deps", "logs", "textures")
    for d, dirs, names in os.walk(base):
        dirs[:] = sorted(x for x in dirs if x not in skip and not os.path.islink(os.path.join(d, x)))
        for n in names:
            p = os.path.join(d, n)
            out[os.path.relpath(p, base).replace("\\", "/")] = p
    return {k: v for k, v in sorted(out.items()) if os.path.isfile(v) and (k == GUIDE or not k.startswith(os.path.dirname(GUIDE) + "/"))}


def source_files(files):
    return {k: v for k, v in files.items() if k.endswith(CODE) and not any(fnmatch.fnmatch(k, p) for p in NOT)}


def page_of(path, pages=PAGES):
    return next((p[0] for p in pages if any(fnmatch.fnmatch(path.lower(), x.lower()) for x in p[-1].split("|"))), None)


# ---- reading a source ----
def read(path):
    with open(path, "rb") as f:
        return f.read().decode("utf-8-sig", "replace").replace("\r\n", "\n")


BLANK = re.compile(r"""//[^\n]*|/\*.*?\*/|R"([^()\s]{0,16})\(.*?\)\1"|\$?@"(?:[^"]|"")*"|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])+'""", re.S)
PREPROC = re.compile(r"^[ \t]*#(?:[^\n\\]|\\.|\\\n)*", re.M)
NOT_FN = {"if", "for", "while", "switch", "else", "do", "return", "catch", "sizeof", "using", "lock", "foreach", "fixed", "defined", "alignas",
          "decltype", "noexcept", "void", "int", "bool", "char", "float", "double", "auto", "const", "static", "extern", "struct", "and", "or", "not", "__attribute__", "__declspec", "try", "when", "checked", "unchecked", "static_assert", "case", "new"}


def same_length(m):
    return re.sub(r"[^\n]", " ", m.group(0))


def braces(text, sharp=False):
    """C, C++, C#: [(name, line, arguments, start of its header)] of every function with a body, in order."""
    bare = BLANK.sub(same_length, text)
    bare = PREPROC.sub(same_length, bare)
    out, scopes, start = [], [], 0          # scopes: (kind, name)   kind: "in" (its members are looked at) or "body"
    for m in re.finditer(r"[{};]", bare):
        c, at = m.group(0), m.start()
        if c == "{":
            head = bare[start:at]
            inside = any(k == "body" for k, _ in scopes)
            kind, name = "body", ""
            if not inside:
                kind, name, args, off = header(head, sharp)
                if kind == "fn":
                    owner = "::".join(n for k, n in scopes if k == "in" and n)
                    full = (owner + "::" if owner and "::" not in name else "") + name
                    pos = start + off
                    out.append((full.replace("::", ".") if sharp else full, bare.count("\n", 0, pos) + 1, args, pos))
                    kind = "body"
            scopes.append((kind, name if kind == "in" else ""))
            start = at + 1
        elif c == "}":
            if scopes:
                scopes.pop()
            start = at + 1
        elif not (c == ";" and bare.count("(", start, at) > bare.count(")", start, at)):         # not the ; inside for (;;)
            start = at + 1
    return out


def header(head, sharp):
    """What stands before a brace: ("in", name) namespace or class, ("fn", name, arguments, where its line starts), ("body", "")."""
    h = head.strip()
    off = len(head) - len(head.lstrip())
    m = re.match(r"(?:(?:\[[^\]]*\]|public|private|internal|protected|static|sealed|abstract|partial|typedef|template\s*<[^{]*?>|export|inline|unsafe)\s*)*"
                 r"(namespace|class|struct|union|interface|record|extern|enum)\b\s*(?:alignas\s*\([^)]*\)\s*)?([\w:.]*)", h)
    if m and m.group(1) == "enum":
        return "body", "", "", 0
    if m and m.group(1) == "extern" and "(" not in h:
        return "in", "", "", 0
    if m and m.group(1) != "extern" and ("(" not in h or re.match(r"[^(]*\)?\s*:[^:]", h[m.end():])):
        return "in", m.group(2), "", 0
    if not h or h.startswith("=") or "(" not in h:
        return "body", "", "", 0
    # the first bracket that belongs to a name, with nothing assigned before it
    depth = 0
    for i, c in enumerate(h):
        if c in "<[":
            depth += 1 if c == "[" or re.search(r"[\w)]\s*$", h[:i]) else 0
        elif c in ">]" and depth:
            depth -= 1
        elif c == "=" and not depth and h[i - 1:i + 2].count("=") == 1 and "operator" not in h[max(0, i - 12):i]:
            return "body", "", "", 0
        elif c == "(" and not depth:
            n = re.search(r"((?:[A-Za-z_]\w*(?:<[^<>()]*>)?\s*::\s*)*(?:operator\s*[^\s\w(]{1,3}|~?[A-Za-z_]\w*))(?:<[^<>()]*>)?\s*$", h[:i])
            if not n:
                return "body", "", "", 0
            name = re.sub(r"\s+", "", n.group(1)) if not n.group(1).startswith("operator") else n.group(1)
            if name in ("__attribute__", "__declspec", "alignas", "decltype") or name.isupper() and re.match(r"\s*[\w*&]", after(h, i)):
                continue
            if name in NOT_FN:
                return "body", "", "", 0
            close = h.find(")", i) if h.count("(", i) == 1 else len(h) - len(after(h, i)) - 1
            args = re.sub(r"\s+", " ", h[i + 1:close]).strip()
            return "fn", name, args, off
    return "body", "", "", 0


def after(h, i):
    """What follows the bracket that opens at i."""
    d = 0
    for k in range(i, len(h)):
        d += (h[k] == "(") - (h[k] == ")")
        if not d:
            return h[k + 1:]
    return ""


def comment_before(lines, n):
    """The comment that ends on the line above line n (1-based), its text; attributes and templates between are passed over."""
    i = n - 2
    while i >= 0 and re.match(r"\s*(\[[A-Z]\w*.*\]|template\s*<.*|__attribute__.*|@\w+.*)$", lines[i]):
        i -= 1
    if i < 0:
        return ""
    if lines[i].rstrip().endswith("*/"):
        k = i
        while k >= 0 and "/*" not in lines[k]:
            k -= 1
        if k < 0 or not lines[k].lstrip().startswith("/*"):
            return ""
        return clean(lines[k:i + 1])
    k = i
    while k >= 0 and re.match(r"\s*(//|#(?!\s*(?:include|if|ifdef|ifndef|endif|else|elif|define|undef|pragma|region|endregion|error)\b))", lines[k]) and not HEADING.match(lines[k]):
        k -= 1
    return clean(lines[k + 1:i + 1])


HEADING = re.compile(r"\s*(?://+|#+|/\*+)\s*[-=*]{2,}.*[-=*]{2,}\s*(?:\*/)?\s*$")         # "---- the check ----": over several functions, about none of them


def clean(lines):
    out = []
    for x in lines:
        x = re.sub(r"^\s*(?:///?|/\*+|\*+/|\*(?!/)|#+)?\s?", "", x)
        x = re.sub(r"\*+/\s*$", "", x).rstrip()
        x = re.sub(r"</?(?:summary|remarks|para)>", "", x)
        if re.fullmatch(r"\s*[-=*#~]{4,}\s*", x):
            x = ""
        x = re.sub(r"^\s*[-=]{3,}\s*(.*?)\s*[-=]{3,}\s*$", r"\1", x)
        out.append(re.sub(r"\s*[-=]{6,}\s*$", "", x))
    return "\n".join(out).strip("\n")


def top_comment(path, text):
    """What the file says about itself: the first comment (or docstring) before any code."""
    if path.endswith(".py"):
        try:
            body = ast.parse(text).body
        except SyntaxError:
            body = []
        for n in body[:5]:                             # a script that works out its folders first has its text behind that
            if isinstance(n, ast.Expr) and isinstance(n.value, ast.Constant) and isinstance(n.value.value, str):
                return re.sub(r"^ {4}", "", n.value.value.strip("\n"), flags=re.M)
    if path.endswith(".ps1"):
        m = re.match(r"\s*(?:#Requires[^\n]*\n\s*)*<#(.*?)#>", text, re.S)
        if m:
            s = re.sub(r"^\s*\.(SYNOPSIS|DESCRIPTION|NOTES)\s*$", "", m.group(1), flags=re.M)
            return clean(re.split(r"^\s*\.(?:EXAMPLE|PARAMETER)\b", s, flags=re.M)[0].split("\n"))
    lines = text.split("\n")
    i = 0
    while i < min(len(lines), 60):
        s = lines[i].strip()
        if not s or s.startswith(("#!", "#pragma", "#ifndef", "#define", "#include", "using ", "# -*-", "#Requires", "param", "@echo", "set -", "#nullable", "extern \"C\" {")) or s == "#if 1":
            i += 1
            continue
        if s.startswith("/*"):
            k = i
            while k < len(lines) and "*/" not in lines[k]:
                k += 1
            return clean(lines[i:k + 1])
        if s.startswith("//") or s.startswith("#") and path.endswith((".py", ".ps1", ".sh", ".txt", ".cmake")):
            k = i
            while k < len(lines) and re.match(r"\s*//" if s.startswith("//") else r"\s*#", lines[k]):
                k += 1
            return clean(lines[i:k])
        break
    # a class of its own with its comment further down (C#)
    m = re.search(r"((?:^[ \t]*//[^\n]*\n)+)[ \t]*(?:\[[^\]]*\]\s*)*(?:public |internal |static |sealed |abstract |partial )*(?:class|struct|enum)\b", text[:20000], re.M)
    return clean(m.group(1).split("\n")) if m else ""


def functions(path, text):
    """[(name, line, arguments, what it does)]"""
    lines = text.split("\n")
    out = []
    if path.endswith(".py"):
        try:
            tree = ast.parse(text)
        except SyntaxError:
            return []

        def walk(body, owner):
            for n in body:
                if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef)):
                    first = min([n.lineno] + [d.lineno for d in n.decorator_list])
                    out.append((owner + n.name, n.lineno, ast.unparse(n.args), ast.get_docstring(n) or comment_before(lines, first)))
                elif isinstance(n, ast.ClassDef):
                    walk(n.body, n.name + ".")
                elif isinstance(n, (ast.If, ast.Try)):
                    walk(n.body, owner)
        walk(tree.body, "")
    elif path.endswith(".ps1"):
        for m in re.finditer(r"^[ \t]*function\s+([\w:-]+)\s*(?:\(([^)]*)\))?", text, re.M | re.I):
            n = text.count("\n", 0, m.start()) + 1
            out.append((m.group(1), n, re.sub(r"\s+", " ", m.group(2) or ""), comment_before(lines, n)))
    elif path.endswith(".sh"):
        for m in re.finditer(r"^([A-Za-z_]\w*)\s*\(\)\s*\{", text, re.M):
            n = text.count("\n", 0, m.start()) + 1
            out.append((m.group(1), n, "", comment_before(lines, n)))
    else:
        sharp = path.endswith(".cs")
        for name, n, args, _ in braces(text, sharp):
            says = comment_before(lines, n)
            if sharp:
                name = name.replace("Gt5Launcher.", "").replace("CourseMaker.", "")
            if not says:
                m = re.search(r"(?://|/\*)\s*(.+?)\s*(?:\*/)?$", lines[n - 1]) or (re.fullmatch(r"\s*(?://|/\*)\s*(.+?)\s*(?:\*/)?", lines[n]) if n < len(lines) and lines[n - 1].rstrip().endswith("{") else None)
                says = m.group(1) if m else ""
            out.append((name, n, args, says))
    return out


# ---- writing ----
def words(s, most):
    """The first sentence or two of a comment, as many as fit."""
    s = re.sub(r"\s+", " ", s).strip()
    if len(s) <= most:
        return s
    cut = max((m.end() for m in re.finditer(r"[.:;!?](?= )", s[:most])), default=0)
    if cut < most * 0.35:
        return s[:most].rsplit(" ", 1)[0].rstrip(",;:") + " ..."
    s = s[:cut].rstrip(" :;")
    if s.count("(") > s.count(")") and s.rfind("(") > 20:             # cut in the middle of a bracket: without it
        s = s[:s.rfind("(")].rstrip(" ,;:-")
    return s


def md(s):
    """Text that Markdown leaves as it is; what stands in `these` stays code."""
    parts = re.split(r"(`[^`\n]+`)", s)
    return "".join(p if i % 2 else re.sub(r"([\\*_<>\[\]|#~])", r"\\\1", p).replace("`", "\\`") for i, p in enumerate(parts))


def first_part(top, most=900):
    """The file's own words without its name in front: whole paragraphs, as many as fit."""
    top = re.sub(r"\s*\((?:[^()]|\([^()]*\))*wip_v0102(?:[^()]|\([^()]*\))*\)", "", top)          # the author's own notes, which nobody else has
    paras = [re.sub(r"\s+", " ", p).strip() for p in re.split(r"\n\s*\n", top)]
    out = []
    for p in paras:
        if not out:
            p = re.sub(r"^\[?[\w./\\-]+\.(?:cpp|c|h|cs|py|ps1|sh|inc)\]?\s*(?:--?|:|–|\.)\s*", "", p)
            p = re.sub(r"^\[[\w -]+\]\s+", "", p)
            p = p[:1].upper() + p[1:] if re.match(r"[a-z]+\b(?![_.(=])", p) else p
        if not p:
            continue
        if out and sum(map(len, out)) + len(p) > most:
            break
        out.append(words(p, most))
    return out


def anchor(name):
    return re.sub(r"[^\w -]", "", name.lower()).replace(" ", "-")


class Book:
    def __init__(self, root, runtime=None):
        self.root, self.runtime = root, runtime
        self.files = shared_files(root)
        self.sources = source_files(self.files)
        self.known = self.settings()
        self.units = {}                # path: {page, top, functions, settings, words, lines}
        for path, real in self.sources.items():
            self.add(path, real, page_of(path) or "engine")
        if runtime:
            for d in ("libs", "runtime", "include"):
                for at, dirs, names in os.walk(os.path.join(runtime, d)):
                    dirs[:] = sorted(x for x in dirs if x not in ("tests", "third_party"))
                    for n in sorted(names):
                        path = os.path.relpath(os.path.join(at, n), runtime).replace("\\", "/")
                        if n.endswith(CODE) and not n.endswith("settings_table.h"):
                            self.add(path, os.path.join(at, n), page_of(path, RUNTIME), True)

    def settings(self):
        out = set()
        for name in ("settings.toml", "settings_known.txt"):
            p = self.files.get("GT5/config/" + name) or os.path.join(self.root, "GT5", "config", name)
            if os.path.isfile(p):
                out.update(re.findall(r'^(?:key\s*=\s*")?([A-Z][A-Z0-9]*_[A-Z0-9_]+)\b', read(p), re.M))
        if not out:                                        # the shared repository doesn't have the lists: what the menus and the documentation name
            for name in ("GT5/src/menu/gt5_menu_list.h", "launcher/app/SettingsTable.cs", "docs/SETTINGS.md"):
                if name in self.files:
                    out.update(re.findall(r'["`]((?:GT5|PS3|LD|RSX|PAD|AUDIO|VK|PPU|SPU)_[A-Z0-9_]+)\b', read(self.files[name])))
        return out

    def add(self, path, real, page, runtime=False):
        text = read(real)
        used = set(re.findall(r'"([A-Z][A-Z0-9]*_[A-Z0-9_]+)"', text))
        self.units[path] = {"page": page, "top": top_comment(path, text), "functions": functions(path, text), "settings": sorted(used & self.known if self.known else set()),
                            "words": sorted(set(re.findall(r'"\[([a-z][\w -]{1,18})\] ', text))), "lines": text.count("\n") + 1, "runtime": runtime}

    def test_of(self, path):
        base = re.sub(r"^gt5_", "", os.path.splitext(os.path.basename(path))[0])
        for t in ("GT5/linux/test_%s.cpp" % base, "GT5/linux/test_%s.c" % base, "GT5/scripts/tests/test_%s.py" % base):
            if t in self.files and t != path:
                return t
        return None

    def pages(self):
        """{file name: text} of every page but the guide."""
        out = {}
        every = [(n, t, w) for n, t, w, _ in PAGES] + ([(n, t, "ps3recomp with this port's patch: the PS3's machine and system, made anew") for n, t, _ in RUNTIME] if self.runtime else [])
        for name, title, about in every:
            units = [(p, u) for p, u in self.units.items() if u["page"] == name]
            if units:
                out[name + ".md"] = self.page(title, about, units)
        out["settings-in-code.md"] = self.settings_page()
        out["log-words.md"] = self.words_page()
        return out

    def link(self, path, line=0):
        return "../../%s%s" % (path.replace(" ", "%20"), "#L%d" % line if line else "")

    def page(self, title, about, units):
        n = sum(len(u["functions"]) for _, u in units)
        o = ["# " + title, "", "%s. %d files, %d functions. [The handbook](README.md)" % (about[0].upper() + about[1:], len(units), n), "",
             "Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.", ""]
        o += ["| File | What it is for |", "|---|---|"]
        for path, u in units:
            top = first_part(u["top"], 160)
            o.append("| [%s](#%s) | %s |" % (md(os.path.basename(path)), anchor(os.path.basename(path)), md(words(top[0], 160)) if top else ""))
        for path, u in units:
            o += ["", "## " + os.path.basename(path), ""]
            o.append(("`%s`, %d lines" % (path, u["lines"])) if u["runtime"] else "[%s](%s), %d lines" % (md(path), self.link(path), u["lines"]))
            t = self.test_of(path)
            if t:
                o[-1] += ", tried by [%s](%s)" % (md(os.path.basename(t)), self.link(t))
            for p in first_part(u["top"]):
                o += ["", md(p)]
            if u["settings"]:
                o += ["", "Settings: " + ", ".join("`%s`" % s for s in u["settings"])]
            if u["words"]:
                o += ["", "In the log: " + ", ".join("`[%s]`" % s for s in u["words"])]
            if u["functions"]:
                o.append("")
            for name, line, args, says in u["functions"]:
                a = args if len(args) <= 90 else args[:90].rsplit(",", 1)[0] + ", ..."
                code = "`%s(%s)`" % (name, a.replace("`", "'"))
                o.append("- %s%s" % (code if u["runtime"] else "[%s](%s)" % (code, self.link(path, line)), ": " + md(words(says, 220)) if says else ""))
        return "\n".join(o) + "\n"

    def table(self, title, about, head, get):
        rows = {}
        for path, u in self.units.items():
            for s in u[get]:
                rows.setdefault(s, []).append((path, u))
        o = ["# " + title, "", about + " [The handbook](README.md)", "", "| %s | Files |" % head, "|---|---|"]
        for s in sorted(rows):
            o.append("| `%s` | %s |" % (s if get == "settings" else "[%s]" % s, ", ".join("[%s](%s.md#%s)" % (md(os.path.basename(p)), u["page"], anchor(os.path.basename(p))) for p, u in rows[s])))
        return "\n".join(o) + "\n"

    def settings_page(self):
        return self.table("Which file reads which setting", "Every setting by its name in `settings.bat`, and the source files that know it. What a setting does: [SETTINGS.md](../SETTINGS.md).", "Setting", "settings")

    def words_page(self):
        return self.table("Which file writes which line of the log", "Lines in `logs/play.err` begin with a word in square brackets.", "Word", "words")

    # ---- the check ----
    def check(self, guide=None):
        """What isn't so, one line each."""
        bad = []
        for path, u in self.units.items():
            if not u["runtime"] and not first_part(u["top"]):
                bad.append("%s doesn't say at its top what it is for" % path)
        if guide is None:
            p = self.files.get(GUIDE)
            if not p:
                return bad + ["there is no %s" % GUIDE]
            guide = read(p)
        names, made = {}, self.pages()
        for path, u in self.units.items():
            for f in u["functions"]:
                names.setdefault(re.split(r"::|\.", f[0])[-1], path)
        text = {}
        base = {}
        for path in self.files:
            base.setdefault(os.path.basename(path), path)
        fence = re.sub(r"```.*?```", "", guide, flags=re.S)
        for at in re.findall(r"\]\((?!https?:)([^)\s]+)\)", fence):
            file, _, sub = at.partition("#")
            if not file:
                continue
            path = os.path.normpath(os.path.join(os.path.dirname(GUIDE), file)).replace("\\", "/")
            if os.path.dirname(file) == "" and file in made or path == GUIDE:
                if sub and not re.search(r"^#+ .*$", made.get(file, guide), re.M) or sub and sub not in [anchor(h) for h in re.findall(r"^#+ (.*)$", made.get(file, guide), re.M)]:
                    bad.append("the guide links to %s: no such heading" % at)
            elif path not in self.files and not any(k.startswith(path.rstrip("/") + "/") for k in self.files):
                bad.append("the guide links to %s: no such file" % at)
        for code in re.findall(r"`([^`\n]+)`", fence):
            c = code.replace("\\", "/")
            if re.fullmatch(r"[\w./-]+\.(?:c|cpp|h|inc|cs|py|ps1|sh|toml|txt|cmd|bat|json|cmake)", c):
                if not (c in self.files or os.path.basename(c) in base and ("/" not in c or base[os.path.basename(c)].endswith(c) or any(k.endswith("/" + c) for k in self.files))
                        or any(k == c or k.endswith("/" + c) for k in self.units) or c in MADE_LATER):
                    bad.append("the guide names the file %s: not there" % code)
            elif re.fullmatch(r"[A-Za-z_]\w*\([^)]*\)", c):
                n = c.split("(")[0]
                if n not in names:
                    if not text:
                        text = {k: read(v) for k, v in self.sources.items()}
                    if not any(re.search(r"\b%s\s*\(" % re.escape(n), t) for t in text.values()):
                        bad.append("the guide names the function %s: not there" % code)
            elif re.fullmatch(r"(?:GT5|PS3|LD|RSX)_[A-Z0-9]\w*(?:=\S*)?", c) and self.known and c.split("=")[0] not in self.known:
                bad.append("the guide names the setting %s: not there" % code)
        return bad

    def described(self):
        n = [bool(f[3]) for u in self.units.values() for f in u["functions"]]
        return sum(n), len(n)


# files a player's folder has that no source tree has
MADE_LATER = {"EBOOT.elf", "settings.bat", "gt5.exe", "mod.json", "play.err", "GT5/settings.bat", "input/EBOOT.elf", "GT5/input/EBOOT.elf", "GT5/patches/ps3recomp.patch", "logs/play.err"}


def main(argv=None):
    ap = argparse.ArgumentParser(description="the modders' handbook out of the source (the top of handbook.py)")
    ap.add_argument("what", choices=("make", "check"))
    ap.add_argument("--root", default=ROOT)
    ap.add_argument("--out")
    ap.add_argument("--runtime", help="a ps3recomp with this port's patch: its files get pages too")
    a = ap.parse_args(argv)
    runtime = a.runtime or (os.path.join(a.root, "ps3recomp") if os.path.isdir(os.path.join(a.root, "ps3recomp", "libs")) and not os.path.isdir(os.path.join(a.root, "share_docs")) else None)
    book = Book(a.root, runtime)
    said, every = book.described()
    print("handbook: %d files, %d functions, %d of them with words of their own" % (len(book.units), every, said))
    if a.what == "make":
        out = a.out or os.path.join(a.root, "docs", "handbook")
        if os.path.isdir(os.path.join(a.root, "share_docs")) and not a.out:
            sys.exit("handbook: this is the developer's tree, where the pages are not kept: --out <folder>")
        os.makedirs(out, exist_ok=True)
        for name, text in book.pages().items():
            with open(os.path.join(out, name), "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
    bad = book.check()
    for b in bad:
        print("  " + b)
    return 1 if bad and a.what == "check" else 0


if __name__ == "__main__":
    sys.exit(main())
