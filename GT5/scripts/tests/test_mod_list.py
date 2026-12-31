"""The shared mods' list (mod_tool.py index-entry and index-check): every kind of entry, and what is refused. Exit 0 = all right."""
import copy
import json
import shutil
import sys
import tempfile
import zipfile
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent))
import mod_tool as mt                                                                          # noqa: E402

bad = 0
WEB = "https://example.com/"


def check(what, good):
    global bad
    bad += not good
    print("  %s %s" % ("ok   " if good else "WRONG", what))


def livery(text, tail=b"\0\0\0\0", version=1):
    z = zlib.compressobj(9, zlib.DEFLATED, -15)
    raw = text if isinstance(text, bytes) else json.dumps(text).encode()
    body = z.compress(len(raw).to_bytes(4, "big") + raw + tail) + z.flush()
    return b"GT5P" + bytes([version]) + zlib.crc32(body).to_bytes(4, "big") + body


def main():
    top = Path(tempfile.mkdtemp(prefix="gt5_mod_list_"))
    try:
        gt5 = top / "GT5"
        (gt5 / "mods").mkdir(parents=True)

        def pack(name, files, **more):
            p = top / (name + ".zip")
            with zipfile.ZipFile(p, "w") as z:
                z.writestr("mod.json", json.dumps(dict({"name": name, "title": name.title(), "author": "me", "version": "1.0"}, **more)))
                for n, b in files.items():
                    z.writestr(n, b)
            return p

        values = pack("light-fiat", {}, cars={"*": {"power": 1.1}})
        rules = pack("night-run", {"rules.txt": "say \"Go\"\n"})
        car = pack("my-car", {"car.txt": "name = My Car\nfrom = _500_f_68\n", "body.glb": b"glTF" + bytes(200)})
        cow = top / "cow.gt5livery"
        cow.write_bytes(livery({"livery": 2, "title": "Cow", "author": "me", "car": "00240008", "car_name": "Fiat 500 F '68", "layers": []}))

        kinds = {}
        for p in (values, rules, car, cow):
            e = mt.index_entry(p, gt5, WEB + p.name)
            kinds[e["name"]] = e
        check("a mod of values has no kind", "kind" not in kinds["light-fiat"] and kinds["light-fiat"]["changes"] == ["cars"])
        check("race rules, a car and a livery have theirs", [kinds[n]["kind"] for n in ("night-run", "my-car", "cow")] == ["rules", "car", "livery"])
        check("a livery's entry says its car", kinds["cow"]["description"] == "Fiat 500 F '68" and kinds["cow"]["title"] == "Cow")

        index = {"format": 1, "mods": [kinds["light-fiat"]], "more": [kinds["night-run"], kinds["my-car"], dict(kinds["cow"], likes=12, picture="https://raw.githubusercontent.com/MormonFTP-hub/gt5-recomp/main/mods/cow.jpg")]}
        f = top / "mods-index.json"

        def problems(ix, *zips):
            f.write_text(json.dumps(ix), encoding="utf-8")
            return mt.index_check(f, list(zips), gt5)["problems"]

        p = problems(index, values, rules, car, cow)
        check("the list with all four and its files: nothing wrong" + "".join("\n        " + x for x in p), not p)
        check("the empty list: nothing wrong", not problems({"format": 1, "mods": []}))

        def change(where, i, **k):
            ix = copy.deepcopy(index)
            ix[where][i].update(k)
            return problems(ix)

        check("a kind in \"mods\" is refused", change("mods", 0, kind="car"))
        check("an unknown kind is refused", change("more", 0, kind="track"))
        check("a picture from elsewhere is refused", change("more", 2, picture=WEB + "a.jpg"))
        check("a livery as a zip is refused", change("more", 2, zip=WEB + "cow.zip"))
        check("a zip that isn't https is refused", change("mods", 0, zip="http://example.com/a.zip"))
        check("a car over the limit is refused", change("more", 1, size=mt.MAX_LISTED + 1) and not change("more", 1, size=mt.MAX_LISTED))
        check("a mod of values over the limit is refused", change("mods", 0, size=mt.MAX_LISTED))
        check("likes below nothing are refused", change("more", 2, likes=-1))
        check("two of one name are refused", change("more", 0, name="light-fiat"))
        ix = copy.deepcopy(index)
        ix["more"] = {}
        check("\"more\" that isn't a list is refused", problems(ix))

        ix = copy.deepcopy(index)
        del ix["more"][1]["kind"]
        ix["mods"].append(ix["more"].pop(1))
        check("a car without its kind is refused", problems(ix, car))
        good = cow.read_bytes()
        cow.write_bytes(good + b"x")
        check("another livery than the list's is refused", problems(index, cow))
        for what, b in (("cut short", good[:-3]), ("not one", b"\x89PNG" + good), ("a newer kind", livery({"livery": 2}, version=2)),
                        ("too long a text", livery(b"{" + b" " * (513 << 10))), ("text that is none", livery(b"[]")), ("empty", b"")):
            cow.write_bytes(b)
            try:
                mt.index_entry(cow, gt5, WEB + "cow.gt5livery")
                check("a livery, " + what + ", is refused", False)
            except mt.Refused as e:
                check("a livery, " + what + ", is refused", e.why == "livery")
    finally:
        shutil.rmtree(top, ignore_errors=True)
    print("all right" if not bad else "%d wrong" % bad)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
