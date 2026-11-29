#!/usr/bin/env python3
"""Genera un PDF único a partir del orden de navegación de MkDocs."""

from __future__ import annotations

import re
import subprocess
import sys
import tempfile
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parent.parent
DOCS = ROOT / "docs"
SITE = ROOT / "site"
OUTPUT = SITE / "QtMips64-manual.pdf"


def version() -> str:
    text = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(r"project\(QtMips64 VERSION ([0-9.]+)", text)
    return match.group(1) if match else "dev"


def flatten_nav(item) -> list[Path]:
    if isinstance(item, str):
        return [DOCS / item]
    if isinstance(item, dict):
        pages: list[Path] = []
        for value in item.values():
            pages.extend(flatten_nav(value))
        return pages
    if isinstance(item, list):
        pages = []
        for value in item:
            pages.extend(flatten_nav(value))
        return pages
    return []


def rewrite_images(text: str, source: Path) -> str:
    def replace(match: re.Match[str]) -> str:
        alt, target = match.group(1), match.group(2)
        if "://" in target or target.startswith("#"):
            return match.group(0)
        path = (source.parent / target).resolve()
        return f"![{alt}]({path.as_posix()})"

    return re.sub(r"!\[([^\]]*)\]\(([^)]+)\)", replace, text)


def main() -> int:
    config = yaml.safe_load((DOCS / "mkdocs.yml").read_text(encoding="utf-8"))
    pages = flatten_nav(config["nav"])
    skip = {DOCS / "RELEASING.md", DOCS / "STYLE.md"}
    pages = [path for path in pages if path.exists() and path not in skip]
    if not pages:
        print("No hay páginas para el PDF", file=sys.stderr)
        return 1

    with tempfile.NamedTemporaryFile("w", suffix=".md", encoding="utf-8",
                                     delete=False) as handle:
        combined = Path(handle.name)
        for index, page in enumerate(pages):
            if index:
                handle.write("\n\n\\newpage\n\n")
            handle.write(rewrite_images(page.read_text(encoding="utf-8"), page))
            handle.write("\n")

    SITE.mkdir(exist_ok=True)
    command = [
        "pandoc",
        str(combined),
        "-o", str(OUTPUT),
        "--from", "markdown+link_attributes",
        "--pdf-engine=xelatex",
        "--toc",
        "--toc-depth=2",
        "--number-sections",
        "--include-in-header", str(DOCS / "pdf/header.tex"),
        "-V", "geometry:margin=2.5cm",
        "-V", "fontsize=10pt",
        "-V", "lang=es",
        "-V", f"title=QtMips64 {version()}",
        "-V", "subtitle=Manual de usuario, programación y referencia",
        "-V", "date=",
    ]
    try:
        subprocess.run(command, check=True)
    finally:
        combined.unlink(missing_ok=True)

    print(f"PDF generado: {OUTPUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
