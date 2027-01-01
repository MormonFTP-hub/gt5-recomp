#!/usr/bin/env python3
"""The Vulkan renderer's shaders for the finished picture as SPIR-V words.
GT5/src/menu/gt5_look_spirv.h from the shader text in gt5_look_dx12.cpp: the colour look's vertex and pixel shader, for gt5_look_vk.cpp.
One text for both renderers: only where its numbers come from is another.
GT5/src/menu/gt5_photo_spirv.h from the text at the top of gt5_photo_vk.cpp: Photo Mode's compute shader.
Run after a change of one; needs dxc and spirv-val from the Vulkan SDK (VULKAN_SDK, or --sdk). --check: compare only.

    python GT5/scripts/look_spirv.py [--sdk C:/VulkanSDK/1.4.363.0] [--check]
"""
import argparse
import ast
import hashlib
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
MENU = os.path.join(os.path.dirname(HERE), "src", "menu")
SRC = os.path.join(MENU, "gt5_look_dx12.cpp")
OUT = os.path.join(MENU, "gt5_look_spirv.h")
PHOTO_SRC = os.path.join(MENU, "gt5_photo_vk.cpp")
PHOTO_OUT = os.path.join(MENU, "gt5_photo_spirv.h")
NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0)
CONSTANTS = "cbuffer P : register(b0) { float4 a; float4 g; float4 e; float4 f; };\n"


def shader(text, name):
    """The C string `name`: its lines, one after the other."""
    at = text.index("const char %s[] =\n" % name)
    out = []
    for line in text[at:].split("\n")[1:]:
        line = line.strip()
        out.append(ast.literal_eval(line.rstrip(";")))
        if line.endswith(";"):
            return "".join(out)
    sys.exit("no end of %s in %s" % (name, SRC))


def compile_one(sdk, hlsl, stage, tmp):
    exe = ".exe" if os.name == "nt" else ""
    src, out = os.path.join(tmp, stage + ".hlsl"), os.path.join(tmp, stage + ".spv")
    with open(src, "w", encoding="ascii", newline="\n") as f:
        f.write(hlsl)
    # t0, t1, s0 become bindings 0, 1, 2 of set 0
    subprocess.run([os.path.join(sdk, "Bin", "dxc" + exe), "-nologo", "-spirv", "-fspv-target-env=vulkan1.0", "-O3", "-fvk-s-shift", "2", "0",
                    "-T", stage + "_6_0", "-E", "main", "-Fo", out, src], check=True, creationflags=NO_WINDOW)
    subprocess.run([os.path.join(sdk, "Bin", "spirv-val" + exe), "--target-env", "vulkan1.0", out], check=True, creationflags=NO_WINDOW)
    with open(out, "rb") as f:
        b = f.read()
    return [int.from_bytes(b[i:i + 4], "little") for i in range(0, len(b), 4)]


def words(name, w):
    return ["static const unsigned int %s[%d] = {" % (name, len(w))] + ["".join("0x%x," % x for x in w[i:i + 16]) for i in range(0, len(w), 16)] + ["};"]


def look(sdk, tmp):
    with open(SRC, encoding="utf-8") as f:
        text = f.read()
    vs, ps = shader(text, "k_vs"), shader(text, "k_ps")
    if ps.count(CONSTANTS) != 1:
        sys.exit("the pixel shader's constants are others now: look_spirv.py has to follow")
    ps = ps.replace(CONSTANTS, "struct Look { float4 a, g, e, f; };\n[[vk::push_constant]] Look look;\n"
                               "static const float4 a = look.a, g = look.g, e = look.e, f = look.f;\n")
    out = ["/* The colour look's shaders as SPIR-V, written by GT5/scripts/look_spirv.py from gt5_look_dx12.cpp. Not edited by hand.",
           " * Source: %s */" % hashlib.sha256((vs + ps).encode()).hexdigest()[:16], "#pragma once"]
    for stage, hlsl in (("vs", vs), ("ps", ps)):
        out += words("k_look_%s_spv" % stage, compile_one(sdk, hlsl, stage, tmp))
    return out


def photo(sdk, tmp):
    with open(PHOTO_SRC, encoding="utf-8") as f:
        text = f.read()
    cs = text[text.index("[photo.hlsl]\n") + len("[photo.hlsl]\n"):text.index("[end] */")]
    return ["/* Photo Mode's shader as SPIR-V, written by GT5/scripts/look_spirv.py from gt5_photo_vk.cpp. Not edited by hand.",
            " * Source: %s */" % hashlib.sha256(cs.encode()).hexdigest()[:16], "#pragma once"] + words("k_photo_cs_spv", compile_one(sdk, cs, "cs", tmp))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--sdk", default=os.environ.get("VULKAN_SDK", ""))
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    if not a.sdk:
        sys.exit("no Vulkan SDK: set VULKAN_SDK or give --sdk")
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        for path, make in ((OUT, look), (PHOTO_OUT, photo)):
            text, name = "\n".join(make(a.sdk, tmp)) + "\n", os.path.basename(path)
            if a.check:
                with open(path, encoding="ascii") as f:
                    same = f.read() == text
                print(name + (": up to date" if same else " is not what the source makes: run look_spirv.py"))
                bad |= not same
                continue
            with open(path, "w", encoding="ascii", newline="\n") as f:
                f.write(text)
            print("wrote " + path)
    return int(bad)


if __name__ == "__main__":
    sys.exit(main())
