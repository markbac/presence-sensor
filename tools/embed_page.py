"""Packs web/index.html into a header, so that the firmware can serve it. PlatformIO runs this before each build."""
import gzip
import os

Import("env")  # noqa: F821, given by PlatformIO

source = os.path.join(env["PROJECT_DIR"], "web", "index.html")  # noqa: F821
folder = os.path.join(env.subst("$BUILD_DIR"), "page")  # noqa: F821
target = os.path.join(folder, "web_page.h")

with open(source, "rb") as file:
    packed = gzip.compress(file.read(), 9, mtime=0)
text = "// Made by tools/embed_page.py from web/index.html.\n#pragma once\n#include <cstdint>\n"
text += "static const uint8_t kWebPage[] = {" + ",".join(map(str, packed)) + "};\n"

os.makedirs(folder, exist_ok=True)
old = open(target).read() if os.path.exists(target) else ""
if old != text:
    with open(target, "w", newline="\n") as file:
        file.write(text)
env.Append(CPPPATH=[folder])  # noqa: F821
print(f"Web page: {len(packed)} bytes")
