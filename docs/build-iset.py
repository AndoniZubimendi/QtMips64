#!/usr/bin/env python3
"""Genera el set de instrucciones de QtMips64 a partir de un YAML editable.

El objetivo es conservar el formato de la referencia histórica de WinMIPS64
(una tabla compacta con secciones) sin depender de un editor visual.  La fuente
de datos es docs/iset/instrucciones.yaml y el PDF se genera con XeLaTeX.
"""

from __future__ import annotations

import re
import subprocess
import sys
import tempfile
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parent.parent
DOCS = ROOT / "docs"
SOURCE = DOCS / "iset" / "instrucciones.yaml"
SITE = ROOT / "site"
OUTPUT = SITE / "QtMips64-set-instr.pdf"

R_REGISTERS = {"rd", "rf", "rg", "ri", "rt"}
F_REGISTERS = {"fd", "ff", "fg", "fs", "ft"}
SPECIAL_TOKENS = {"Inm", "offN", "N", "rN", "r31", "FP"}


def latex_escape(text: str) -> str:
    text = text.replace("\\", r"\textbackslash{}")
    for char, replacement in {
        "&": r"\&",
        "%": r"\%",
        "$": r"\$",
        "#": r"\#",
        "_": r"\_",
        "{": r"\{",
        "}": r"\}",
        "~": r"\textasciitilde{}",
        "^": r"\textasciicircum{}",
    }.items():
        text = text.replace(char, replacement)
    return text.replace("≠", r"$\neq$")


def token_pattern(mnemonics: set[str]) -> re.Pattern[str]:
    tokens = sorted(R_REGISTERS | F_REGISTERS | SPECIAL_TOKENS | mnemonics,
                    key=len, reverse=True)
    alternatives = "|".join(re.escape(token) for token in tokens)
    return re.compile(rf"(?<![A-Za-z0-9_])(?:{alternatives})(?![A-Za-z0-9_])")


def render_token(token: str) -> str:
    if token in R_REGISTERS:
        return rf"\reg{{{token[-1]}}}"
    if token in F_REGISTERS:
        return rf"\freg{{{token[-1]}}}"
    return rf"\mono{{{latex_escape(token)}}}"


def render_inline(text: str, pattern: re.Pattern[str], *, mono_context: bool) -> str:
    parts: list[str] = []
    position = 0
    for match in pattern.finditer(text):
        plain = text[position:match.start()]
        if plain:
            if mono_context:
                parts.append(rf"\mono{{{latex_escape(plain)}}}")
            else:
                parts.append(latex_escape(plain))
        parts.append(render_token(match.group(0)))
        position = match.end()

    plain = text[position:]
    if plain:
        if mono_context:
            parts.append(rf"\mono{{{latex_escape(plain)}}}")
        else:
            parts.append(latex_escape(plain))
    return "".join(parts)


def render_tex(data: dict) -> str:
    sections = data["sections"]
    mnemonics = {
        row["mnemonic"]
        for section in sections
        for row in section["rows"]
    }
    pattern = token_pattern(mnemonics)

    title = latex_escape(str(data.get("title", "")))
    footer = latex_escape(str(data.get("footer", "")))

    lines = [
        r"\documentclass[9pt]{article}",
        r"\usepackage[paperwidth=8.5in,paperheight=14in,margin=0.45in,top=0.35in,bottom=0.45in]{geometry}",
        r"\usepackage{fontspec}",
        r"\usepackage[table]{xcolor}",
        r"\usepackage{array}",
        r"\usepackage{longtable}",
        r"\usepackage[hidelinks]{hyperref}",
        r"\hypersetup{pdftitle={" + title + r"},pdfauthor={Andoni Zubimendi}}",
        r"\setmainfont{texgyretermes-regular.otf}[BoldFont=texgyretermes-bold.otf,ItalicFont=texgyretermes-italic.otf,BoldItalicFont=texgyretermes-bolditalic.otf]",
        r"\setsansfont{texgyreheros-regular.otf}[BoldFont=texgyreheros-bold.otf,ItalicFont=texgyreheros-italic.otf,BoldItalicFont=texgyreheros-bolditalic.otf]",
        r"\setmonofont{texgyrecursor-regular.otf}[BoldFont=texgyrecursor-bold.otf,ItalicFont=texgyrecursor-italic.otf,BoldItalicFont=texgyrecursor-bolditalic.otf]",
        r"\pagestyle{empty}",
        r"\setlength{\parindent}{0pt}",
        r"\setlength{\tabcolsep}{4pt}",
        r"\setlength{\LTpre}{0pt}",
        r"\setlength{\LTpost}{0pt}",
        r"\renewcommand{\arraystretch}{1.0}",
        r"\arrayrulecolor{gray!60}",
        r"\newcommand{\mono}[1]{\texttt{#1}}",
        r"\newcommand{\reg}[1]{\texttt{r}\textsubscript{\textit{#1}}}",
        r"\newcommand{\freg}[1]{\texttt{f}\textsubscript{\textit{#1}}}",
        r"\newcommand{\sechead}[1]{\rowcolor{black}\multicolumn{3}{@{}l@{}}{\color{white}\sffamily\bfseries #1}}",
        r"\begin{document}",
        r"\fontsize{8.4}{12.2}\selectfont",
        r"\begin{center}",
        r"{\bfseries\fontsize{14}{16}\selectfont " + title + r"}",
        r"\end{center}",
        r"\vspace{2pt}",
        r"\begin{longtable}{@{}p{0.18\textwidth}p{0.16\textwidth}p{0.62\textwidth}@{}}",
    ]

    for section in sections:
        lines.append(
            r"\sechead{" + latex_escape(str(section["title"])) + r"} \\ \hline")
        for row in section["rows"]:
            mnemonic = r"\textbf{\mono{" + latex_escape(str(row["mnemonic"])) + r"}}"
            syntax = render_inline(str(row.get("syntax", "")), pattern,
                                   mono_context=True)
            description = render_inline(str(row.get("description", "")), pattern,
                                        mono_context=False)
            lines.append(
                mnemonic + " & " + syntax + " & " + description + r" \\ \hline")

    lines.extend([
        r"\end{longtable}",
        r"\vfill",
        r"{\footnotesize\sffamily " + footer + r"}",
        r"\end{document}",
        "",
    ])
    return "\n".join(lines)


def main() -> int:
    data = yaml.safe_load(SOURCE.read_text(encoding="utf-8"))
    tex = render_tex(data)
    SITE.mkdir(exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="qtmips64-iset-") as temp:
        temp_path = Path(temp)
        tex_path = temp_path / "set-instr.tex"
        tex_path.write_text(tex, encoding="utf-8")
        command = [
            "xelatex",
            "-interaction=nonstopmode",
            "-halt-on-error",
            "-output-directory", str(temp_path),
            str(tex_path),
        ]
        try:
            subprocess.run(command, check=True, cwd=temp_path,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           text=True)
        except subprocess.CalledProcessError as error:
            print(error.stdout, file=sys.stderr)
            return 1
        generated = temp_path / "set-instr.pdf"
        if not generated.exists():
            print("XeLaTeX no generó el PDF", file=sys.stderr)
            return 1
        OUTPUT.write_bytes(generated.read_bytes())

    print(f"PDF generado: {OUTPUT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
