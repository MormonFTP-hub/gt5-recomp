"""Engine swaps in a terminal (engine_swap.py, "bash GT5/play.sh swap"): finding cars, the mod it writes, changing and taking out,
what it says without lists. On Windows the launcher's own code is compiled too: the same weights, and the same file letter for letter.
Exit 0 = all right.
    python test_engine_swap.py [<a real GT5/mods/car_facts.txt>]"""
import contextlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from decimal import Decimal
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent))
import engine_swap as es                                                                       # noqa: E402

bad = 0


def check(what, good):
    global bad
    bad += not good
    print("  %s %s" % ("ok   " if good else "WRONG", what))


def fact(label, full, maker, ps, kgfm, rpm, kg, drive, size, breath, front):
    c = [label, "1", full, full, maker, "1990", "1", "1000", ps, kgfm, rpm, kg, drive, "5", size, "L4", "DOHC", breath, "1000:100", "00010001", front]
    return "\t".join(str(x) for x in c)


CARS = [
    fact("_500_f_68", "Fiat 500 F '68", "Fiat", 18, 3.1, 5000, 520, "RR", "499cc", "NA", 42),
    fact("_500_l_69", "Fiat 500 L '69", "Fiat", 18, 3.1, 5000, 530, "RR", "499cc", "NA", 42),
    fact("enzo_ferrari_02", "Enzo Ferrari '02", "Ferrari", 660, 67, 8200, 1365, "MR", "5998cc", "NA", 44),
    fact("enzo_ferrari_02_std", "Enzo Ferrari '02", "Ferrari", 660, 67, 8200, 1365, "MR", "5998cc", "NA", 44),
    fact("_787b_91", "Mazda 787B Race car '91", "Mazda", 700, 62, 9000, 830, "MR", "654x4cc", "NA", 45),
    fact("mx5_eu_89", "Mazda MX-5 (NA) '89", "Mazda", 120, 14, 7200, 940, "FR", "1597cc", "NA", 52),
    fact("trueno_gt_apex_83", "Toyota SPRINTER TRUENO GT-APEX (AE86) '83", "Toyota", 130, 15.2, 7000, 940, "FR", "1587cc", "NA", 53),
    fact("levin_bzr_98", "Toyota COROLLA LEVIN BZ-R '98", "Toyota", 165, 16.5, 8000, 1070, "FF", "1587cc", "NA", 61),
    fact("r34_gtr_v2_nur_02", "Nissan SKYLINE GT-R V\u30fbspec II N\u00fcr (R34) '02", "Nissan", 280, 40, 8000, 1560, "4WD", "2568cc", "TURBO", 55),
    fact("tesla_roadster_08", "Tesla Motors Tesla Roadster '08", "Tesla Motors", 252, 28.6, 13000, 1238, "MR", "", "", 35),
    fact("any_color_sample", "Colour chart", "", 1, 1, 1, 1, "FR", "1cc", "NA", 50),
]


def run(gt5, *words, typed=None):
    """(what it ended with, what it said)"""
    out, old_in, old_env = io.StringIO(), sys.stdin, os.environ.pop("GT5_SWAP_ASK", None)
    if typed is not None:
        os.environ["GT5_SWAP_ASK"] = "1"
    sys.stdin = io.StringIO(typed or "")
    try:
        with contextlib.redirect_stdout(out):
            rc = es.main(list(words) + ["--gt5", str(gt5)])
    finally:
        sys.stdin = old_in
        os.environ.pop("GT5_SWAP_ASK", None)
        if old_env is not None:
            os.environ["GT5_SWAP_ASK"] = old_env
    return rc, out.getvalue()


def launcher_says(top, cars, mod):
    """The launcher's own Kilos, With (ModCars.cs) and Json (ModFile.cs), compiled as they stand: {(car, engine): (weight, front)}, and the mod's
    text. None without the compiler or the source."""
    csc = Path(os.environ.get("WINDIR", "C:/Windows")) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
    app = next((p for p in (HERE.parents[2] / "share_docs/launcher/app", HERE.parents[2] / "launcher/app") if p.is_dir()), None)
    if not csc.is_file() or not app:
        return None
    swaps, files = (app / "ModCars.cs").read_text(encoding="utf-8-sig"), (app / "ModFile.cs").read_text(encoding="utf-8-sig")

    def part(text, head):                                        # a whole function, by its indentation
        return re.search(r"^ {8}" + re.escape(head) + r".*?^ {8}\}", text.replace("\r\n", "\n"), re.M | re.S).group(0)
    pairs = [(a, b) for a in cars.values() for b in cars.values() if a is not b]
    (top / "cars.txt").write_text("\n".join("\t".join((c.label, c.size, c.breath, c.drive, str(c.kg), str(c.front))) for c in cars.values()), encoding="utf-8")
    (top / "mod.txt").write_text(json.dumps(mod), encoding="utf-8")
    (top / "say.cs").write_text("""using System; using System.Collections; using System.Collections.Generic; using System.Globalization; using System.IO; using System.Text; using System.Text.RegularExpressions; using System.Web.Script.Serialization;
class Car { public string Label, Size, Breath, Drive; public double Kg, Front; }
static class Say {
""" + part(swaps, "public static double Kilos(Car c)") + "\n" + part(swaps, "public static string With(Car a, Car b, string field)") + "\n" + part(files, "public static string Json(object o, int deep)") + "\n" + part(files, "static string Quote(string s)") + """
static void Main(string[] x) {
    var l = new List<Car>(); var o = new StringBuilder();
    foreach (string t in File.ReadAllLines(x[0])) { var c = t.Split('\\t'); l.Add(new Car { Label = c[0], Size = c[1], Breath = c[2], Drive = c[3], Kg = double.Parse(c[4], CultureInfo.InvariantCulture), Front = double.Parse(c[5], CultureInfo.InvariantCulture) }); }
    foreach (var a in l) foreach (var b in l) if (a != b) o.Append(With(a, b, "weight") + "\\t" + With(a, b, "front_weight") + "\\n");
    File.WriteAllText(x[2], o.ToString()); File.WriteAllText(x[3], Json(new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(x[1])), 0) + "\\n", new UTF8Encoding(false)); } }
""", encoding="utf-8")
    subprocess.run([str(csc), "/nologo", "/codepage:65001", "/r:System.Web.Extensions.dll", "/out:" + str(top / "say.exe"), str(top / "say.cs")], check=True, stdout=subprocess.DEVNULL)
    subprocess.run([str(top / "say.exe"), str(top / "cars.txt"), str(top / "mod.txt"), str(top / "with.txt"), str(top / "json.txt")], check=True)
    lines = [x.split("\t") for x in (top / "with.txt").read_text(encoding="utf-8").splitlines()]
    return {(a.label, b.label): tuple(w) for (a, b), w in zip(pairs, lines)}, (top / "json.txt").read_text(encoding="utf-8")


def main():
    top = Path(tempfile.mkdtemp(prefix="gt5_engine_swap_"))
    gt5, file = top / "GT5", top / "GT5" / "mods" / "engine-swap" / "mod.json"
    try:
        (gt5 / "mods").mkdir(parents=True)
        (gt5 / "config").mkdir()
        shutil.copy(HERE.parents[1] / "config" / "engine_ideas.txt", gt5 / "config")
        rc, said = run(gt5, typed="")
        check("without the lists: one line that says to start the game once", rc == 1 and said == es.NO_LISTS + "\n")
        check("and so with a swap asked for", run(gt5, "fiat", "enzo") == (1, es.NO_LISTS + "\n") and not file.parent.exists())
        facts = gt5 / "mods" / "car_facts.txt"
        facts.write_text("# label\n" + "\n".join(CARS) + "\n# Made from the game's files: files 1 2 3 4 -\n", encoding="utf-8")

        cars = es.read_cars(gt5)
        names = lambda t: [c.label for c in es.matches(cars, t)]                               # noqa: E731
        check("the colour charts are no cars, and the cars stand by name", "any_color_sample" not in cars and list(cars)[0] == "enzo_ferrari_02")
        check("a part of a name: one car", names("500 f 68") == ["_500_f_68"] and names("787") == ["_787b_91"])
        check("several, those that have it just so first", names("500 f") == ["_500_f_68", "_500_l_69"])
        check("with and without hyphen, accents and capitals", all(names(t) == ["r34_gtr_v2_nur_02"] for t in ("gt-r", "GTR", "nur", "N\u00fcr", "skyline v spec")))
        check("the middle of a word when no word begins so", names("line") == ["r34_gtr_v2_nur_02"] and names("rueno") == ["trueno_gt_apex_83"])
        check("nothing for nothing", names("") == [] and names("  ") == [] and names("zzz") == [])

        ideas = [x.split() for x in (gt5 / "config" / "engine_ideas.txt").read_text(encoding="utf-8").splitlines() if x and x[0] != "#"]
        check("the ideas: two names a line, no car twice", len(ideas) >= 12 and all(len(x) == 2 for x in ideas) and len({x[0] for x in ideas}) == len(ideas))
        check("those with cars of this game are offered", [x[0] for x in es.ideas(gt5, cars, es.Mod(gt5))] == ["trueno_gt_apex_83", "_500_f_68", "mx5_eu_89"])

        # one line, as it stands in the guide
        rc, said = run(gt5, "500 f 68", "enzo")
        want = ('{\n  "name": "engine-swap",\n  "description": "Made in the launcher.",\n  "default": true,\n  "cars": {\n'
                '    "_500_f_68": {"weight": 710, "front_weight": 28, "engine": "enzo_ferrari_02", "gearbox": "enzo_ferrari_02"}\n  }\n}\n')
        check("a swap in one line: the file as the launcher writes it", rc == 0 and file.read_bytes() == want.encode())
        check("it says what changes, and how it is taken out", "18 -> 660 PS" in said and "520 -> 710 kg" in said and "swap out _500_f_68" in said)
        rc, said = run(gt5, "fiat", "enzo")
        check("several cars and nobody to ask: they are listed, nothing is changed", rc == 1 and "(_500_l_69)" in said and file.read_bytes() == want.encode())
        check("list", run(gt5, "list") == (0, "Fiat 500 F '68 with the engine of Enzo Ferrari '02\n"))
        rc, said = run(gt5, "mx-5", "787b", "--own-gearbox", "--own-sound")
        mx = json.loads(file.read_text(encoding="utf-8"))["cars"]["mx5_eu_89"]
        check("its own gearbox and sound", rc == 0 and "gearbox" not in mx and mx["engine_sound"] == "mx5_eu_89" and "its own sound" in said and "gearbox" not in said)
        run(gt5, "mx-5", "tesla")
        mx = json.loads(file.read_text(encoding="utf-8"))["cars"]["mx5_eu_89"]
        check("another engine, of a size nobody knows: the weight goes back to the car's own", mx == {"engine": "tesla_roadster_08", "engine_sound": "mx5_eu_89", "gearbox": "tesla_roadster_08"})
        d = json.loads(file.read_text(encoding="utf-8"))
        d["cars"]["_500_f_68"]["weight"] = 600
        d["cars"]["levin_bzr_98"] = {"power": "x1.5", "note": [1, 2.50, None, False]}
        d.update(author="me \"and\" \u00fc\t", version=1.50, description="Mine")
        file.write_text("\ufeff" + json.dumps(d).replace("1.5,", "1.50,"), encoding="utf-8")
        run(gt5, "500 f 68", "787b")
        d = json.loads(file.read_text(encoding="utf-8"), parse_float=Decimal)
        check("a weight somebody typed stays, and so does the rest of the file", d["cars"]["_500_f_68"]["weight"] == 600 and d["cars"]["_500_f_68"]["engine"] == "_787b_91" and
              d["author"] == "me \"and\" \u00fc\t" and d["description"] == "Mine" and d["cars"]["levin_bzr_98"]["power"] == "x1.5")
        rc, said = run(gt5, "out", "500")
        check("taken out by a part of its name among the swapped", rc == 0 and "_500_f_68" not in json.loads(file.read_text(encoding="utf-8"))["cars"])
        run(gt5, "out", "all")
        d = json.loads(file.read_text(encoding="utf-8"))
        check("out all: what somebody wrote beside the cars keeps the file", "cars" not in d and d["author"])
        file.write_text(want, encoding="utf-8")
        facts.rename(top / "facts")
        check("taken out without the lists too; an empty mod goes, folder and all", run(gt5, "out", "all")[0] == 0 and not file.parent.exists() and run(gt5, "list")[1].startswith("No car"))
        (top / "facts").rename(facts)
        file.parent.mkdir()
        file.write_text("{\"cars\": {,}}", encoding="utf-8")
        rc, said = run(gt5, "500 f 68", "enzo")
        check("a file with a mistake in it is never written over", rc == 1 and "mistake" in said and file.read_text(encoding="utf-8") == "{\"cars\": {,}}")
        file.unlink()

        # asked and answered
        rc, said = run(gt5, typed="2\n\n")
        check("an idea by its number", rc == 0 and file.read_bytes() == want.encode() and "The next start of the game has them." in said)
        rc, said = run(gt5, typed="1\n3\n1\n2\n1\n1\ntrueno\n\n")
        one = json.loads(file.read_text(encoding="utf-8"))["cars"]["_500_f_68"]
        check("its sound, its gearbox, then another engine: what was chosen stays", one["engine"] == "trueno_gt_apex_83" and one["engine_sound"] == "_500_f_68" and "gearbox" not in one)
        rc, said = run(gt5, typed="1\n4\n\n")
        check("taken out by its number", "has its own engine again" in said and not file.exists())
        rc, said = run(gt5, typed="fiat\n2\nenz\n\n")
        check("a car by a part of its name, one of several by its number, the engine; two with the same engine are one",
              list(json.loads(file.read_text(encoding="utf-8"))["cars"]) == ["_500_l_69"] and "Which one?" in said)
        rc, said = run(gt5, typed="zzz\n\nmx\nmx\n\n\n")
        check("a name no car has, itself as its own engine: asked again, nothing is done", rc == 0 and len(json.loads(file.read_text(encoding="utf-8"))["cars"]) == 1)
        check("words it can't use", run(gt5, "one")[0] == 2 and run(gt5)[0] == 2)

        # the switch of the mod in settings.sh
        sh = gt5 / "settings.sh"
        for before, default, after in (("export GT5_MOD_ENGINE_SWAP=0\n", "true", ""), ("export GT5_MOD_ENGINE_SWAP=1\n", "true", "1"), ("", "false", "1"), ("export GT5_MOD_ENGINE_SWAP=0\n", "false", "1")):
            sh.write_text("# mine\nexport GT5_SPEED=60\n" + before, encoding="utf-8")
            file.write_text(want.replace("\"default\": true", "\"default\": " + default), encoding="utf-8")
            run(gt5, "mx-5", "787b")
            t = sh.read_text(encoding="utf-8")
            check("switched %s, default %s: on after a swap" % (before.strip()[-1:] or "nowhere", default), ("ENGINE_SWAP=" + after in t if after else "ENGINE_SWAP" not in t) and "# mine\nexport GT5_SPEED=60\n" in t)
        sh.unlink()

        # the launcher's own code says the same
        if len(sys.argv) > 1:
            shutil.copy(sys.argv[1], facts)
            cars = es.read_cars(gt5)
        mod = {"name": "engine-swap", "default": True, "cars": {"a": {"weight": 710, "x": "1\u00fc\"\\\n"}, "b": {}, "c": {"l": [1, "x", {"y": None}], "z": False}}, "events": {}, "n": -3}
        said = launcher_says(top, cars, mod)
        if said is None:
            print("       (the launcher's own numbers: only on Windows)")
        else:
            text = lambda v: "" if v is None else str(v)                                       # noqa: E731
            wrong = [k for k, v in said[0].items() if v != (text(es.with_engine(cars[k[0]], cars[k[1]], "weight")), text(es.with_engine(cars[k[0]], cars[k[1]], "front_weight")))]
            check("the launcher works out the same weights (%d pairs of cars)" % len(said[0]), said[0] and not wrong)
            for k in wrong[:5]:
                print("         ", k, said[0][k], es.with_engine(cars[k[0]], cars[k[1]], "weight"), es.with_engine(cars[k[0]], cars[k[1]], "front_weight"))
            check("and writes the same file", es.text_of(mod) + "\n" == said[1])
    finally:
        shutil.rmtree(top, ignore_errors=True)
    print("FAILED" if bad else "all ok")
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
