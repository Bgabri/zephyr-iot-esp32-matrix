#!/usr/bin/env python3
"""Embed PNG files from a directory into a generated C++ header + source.

Generates two files:
  <OUT_BASE>.hpp  - declarations (namespace Assets)
  <OUT_BASE>.cpp  - definitions (const data + Image instances)

Usage:
  embed_png.py INPUT_DIR OUT_BASE
where OUT_BASE is a path without extension (can be relative to CMake binary dir).
"""
from __future__ import annotations

import argparse
import os
import re
import sys
import textwrap
from pathlib import Path
from typing import Dict, List, Tuple

from PIL import Image


def parse_args() -> argparse.Namespace:
    p = argparse.ArgumentParser(description="Embed PNGs as C++ static assets")
    p.add_argument("input_dir", type=Path, help="Directory containing PNG files")
    p.add_argument("out_base", type=Path, help="Output base path (no extension)")
    return p.parse_args()


def sanitize_ident(path: str) -> str:
    """Create a safe C++ identifier from a relative path.

    Examples:
      "logo.png" -> "logo_png"
      "icons/logo.png" -> "icons_logo_png"
    """
    name = re.sub(r"[^0-9A-Za-z_]", "_", path)
    name = name.strip("_")
    if not name:
        name = "img"
    if re.match(r"^[0-9]", name):
        name = "_" + name
    # lower for nicer names, optional
    return name.lower()


def extract_png(path: Path) -> Tuple[int, int, List[int]]:
    """Return (width, height, list_of_pixels) where each pixel is 0xRRGGBBAA."""
    img = Image.open(path).convert("RGBA")
    w, h = img.size
    pixels: List[int] = []
    for (r, g, b, a) in img.getdata():
        pixels.append((r << 24) | (g << 16) | (b << 8) | a)
    return w, h, pixels


def find_pngs(input_dir: Path) -> Dict[str, Tuple[int, int, List[int]]]:
    pngs: Dict[str, Tuple[int, int, List[int]]] = {}
    for p in sorted(input_dir.rglob("*.png")):
        rel = str(p.relative_to(input_dir)).replace("\\", "/")
        pngs[rel] = extract_png(p)
    return pngs


def write_atomic(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_text(content, encoding="utf-8", newline="\n")
    tmp.replace(path)


def format_array_u32(values: List[int], per_line: int = 8) -> str:
    lines = []
    for i in range(0, len(values), per_line):
        chunk = values[i : i + per_line]
        line = ", ".join(f"0x{v:08x}u" for v in chunk)
        lines.append("    " + line)
    return ",\n".join(lines)


def generate_header(out_hpp: Path, entries: List[Tuple[str, str]]) -> None:
    hdr = textwrap.dedent(
        """\
        #pragma once

        #include <cstdint>
        #include <cstddef>

        namespace Assets {

        struct Image {
            uint32_t width;
            uint32_t height;
            const uint32_t *data; /* packed 0xRRGGBBAA */
            size_t size; /* number of pixels */
        };

        """
    )
    for rel, ident in entries:
        hdr += f"extern const Image {ident};\n"
        hdr += f"extern const uint32_t {ident}_data[];\n\n"
    hdr += "} // namespace Assets\n"
    write_atomic(out_hpp, hdr)


def generate_cpp(out_cpp: Path, out_hpp: Path, pngs: Dict[str, Tuple[int, int, List[int]]]) -> None:
    cpp = f'#include "{out_hpp.name}"\n\nnamespace Assets {{\n\n'
    for rel, (w, h, rgba) in pngs.items():
        ident = sanitize_ident(rel)
        cpp += f"const uint32_t {ident}_data[] = {{\n"
        cpp += format_array_u32(rgba)
        cpp += "\n};\n\n"
        cpp += (
            f"const Image {ident} = {{ {w}u, {h}u, {ident}_data, "
            f"sizeof({ident}_data)/sizeof({ident}_data[0]) }};\n\n"
        )
    cpp += "} // namespace Assets\n"
    write_atomic(out_cpp, cpp)


def main() -> int:
    args = parse_args()
    input_dir: Path = args.input_dir
    out_base: Path = args.out_base

    if not input_dir.exists() or not input_dir.is_dir():
        print(f"Input directory not found: {input_dir}", file=sys.stderr)
        return 2

    out_cpp = out_base.with_suffix(".cpp")
    out_hpp = out_base.with_suffix(".hpp")

    pngs = find_pngs(input_dir)
    if not pngs:
        print(f"No PNG files found in: {input_dir}", file=sys.stderr)

    # Build entries list with sanitized, unique identifiers
    seen: Dict[str, int] = {}
    entries: List[Tuple[str, str]] = []
    unique_pngs: Dict[str, Tuple[int, int, List[int]]] = {}
    for rel, data in pngs.items():
        base_ident = sanitize_ident(rel)
        ident = base_ident
        count = 1
        while ident in seen:
            ident = f"{base_ident}_{count}"
            count += 1
        seen[ident] = 1
        entries.append((rel, ident))
        unique_pngs[rel] = data

    generate_header(out_hpp, entries)
    generate_cpp(out_cpp, out_hpp, unique_pngs)

    print(f"Generated: {out_cpp} {out_hpp}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())