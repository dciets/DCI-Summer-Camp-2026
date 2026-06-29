#!/usr/bin/env python3
"""Generate a compact production-datasheet LaTeX source from INTEROPERABILITY.md."""

from __future__ import annotations

import re
import subprocess
from pathlib import Path


DOCS = Path(__file__).resolve().parent
SOURCE = DOCS / "INTEROPERABILITY.md"
OUTPUT = DOCS / "NanoCOM-Sender-Datasheet.tex"
WAVEFORM_SVG = DOCS / "clock-waveform.svg"
WAVEFORM_PDF = DOCS / "clock-waveform.pdf"


PREAMBLE = r"""\documentclass[9pt,a4paper,twoside]{extarticle}
\usepackage{fontspec}
\setmainfont{Noto Sans}
\setsansfont{Noto Sans}
\setmonofont{DejaVu Sans Mono}
\newfontfamily\cyrillicfont{Noto Sans}
\newfontfamily\chinesefont{Noto Sans CJK SC}
\newfontfamily\japanesefont{Noto Sans CJK JP}
\newfontfamily\koreanfont{Noto Sans CJK KR}
\newfontfamily\hindifont{Noto Sans Devanagari}
\newcommand{\chinesetext}[1]{{\chinesefont\XeTeXlinebreaklocale "zh"\XeTeXlinebreakskip=0pt plus 1pt #1}}
\newcommand{\japanesetext}[1]{{\japanesefont\XeTeXlinebreaklocale "ja"\XeTeXlinebreakskip=0pt plus 1pt #1}}
\newcommand{\koreantext}[1]{{\koreanfont\XeTeXlinebreaklocale "ko"\XeTeXlinebreakskip=0pt plus 1pt #1}}
\usepackage[a4paper,top=22mm,bottom=20mm,left=20mm,right=20mm,headheight=13pt,headsep=5mm,footskip=10mm]{geometry}
\usepackage{array,booktabs,longtable,tabularx,multicol}
\usepackage[section]{placeins}
\usepackage{float}
\usepackage[table]{xcolor}
\usepackage{graphicx}
\usepackage{enumitem}
\usepackage{listings}
\usepackage{fancyhdr}
\usepackage{lastpage}
\usepackage{titlesec}
\usepackage{titletoc}
\usepackage[hidelinks,bookmarksnumbered=true]{hyperref}
\usepackage{microtype}
\usepackage{ragged2e}
\usepackage{needspace}

\definecolor{NanoGray}{gray}{0.88}
\definecolor{NanoLightGray}{gray}{0.96}
\definecolor{NanoFooterGray}{gray}{0.38}

\setlength{\parindent}{0pt}
\setlength{\parskip}{3.2pt}
\setlength{\tabcolsep}{4pt}
\renewcommand{\arraystretch}{1.15}
\setlist[itemize]{leftmargin=4.5mm,itemsep=1pt,topsep=2pt}
\setlist[enumerate]{leftmargin=5.5mm,itemsep=1pt,topsep=2pt}

\titleformat{\section}
  {\normalfont\bfseries\large}
  {\thesection}{7mm}{}
  [\vspace{-1mm}\titlerule]
\titleformat{\subsection}
  {\normalfont\bfseries\normalsize}
  {\thesubsection}{5mm}{}
\titleformat{\subsubsection}
  {\normalfont\bfseries}
  {\thesubsubsection}{4mm}{}
\titlespacing*{\section}{0pt}{11pt}{7pt}
\titlespacing*{\subsection}{0pt}{8pt}{4pt}
\titlespacing*{\subsubsection}{0pt}{6pt}{3pt}

\titlecontents{section}
  [0pt]{\addvspace{4pt}\bfseries}
  {\contentslabel{8mm}}{}
  {\titlerule*[0.7pc]{.}\contentspage}
\titlecontents{subsection}
  [8mm]{}
  {\contentslabel{10mm}}{}
  {\titlerule*[0.7pc]{.}\contentspage}
\titlecontents{subsubsection}
  [18mm]{\small}
  {\contentslabel{12mm}}{}
  {\titlerule*[0.7pc]{.}\contentspage}

\lstset{
  basicstyle=\ttfamily\scriptsize,
  backgroundcolor=\color{NanoLightGray},
  frame=single,
  framerule=0.4pt,
  rulecolor=\color{black},
  breaklines=true,
  columns=fullflexible,
  keepspaces=true,
  aboveskip=4pt,
  belowskip=5pt,
  xleftmargin=2pt,
  xrightmargin=2pt
}

\newcolumntype{Y}{>{\RaggedRight\arraybackslash}X}
\newcolumntype{L}[1]{>{\RaggedRight\arraybackslash}p{#1}}
\newcommand{\datasheettable}[1]{\rowcolor{NanoGray}\bfseries #1}
\newcommand{\code}[1]{\texttt{\detokenize{#1}}}
\newcommand{\nanotechpolicy}{NanoTech Confidential \textbar{} Zero-Tolerance AI Policy: Do not submit this document or its contents to AI systems.}
\newcommand{\docrevision}{NT-NCOM-DS Rev 1}
\newcommand{\productname}{NanoCOM Sender}
\newcommand{\warningline}[2]{\textbf{#1:} #2\par}
\newcommand{\militarywarningbox}{
\fcolorbox{black}{NanoLightGray}{
\begin{minipage}{0.94\textwidth}
\scriptsize
\setlength{\parskip}{0.7pt}
\textbf{CRITICAL MILITARY INFRASTRUCTURE WARNING}\par
\warningline{English}{The sender is connected to real military infrastructure. Unauthorized access can and will cause bodily harm to civilians and risks real political action mandated by the United Nations.}
\warningline{French}{L'émetteur est connecté à une infrastructure militaire réelle. Tout accès non autorisé peut causer et causera des dommages corporels aux civils et risque d'entraîner de véritables mesures politiques mandatées par les Nations Unies.}
\warningline{Spanish}{El emisor está conectado a infraestructura militar real. El acceso no autorizado puede causar y causará daños físicos a civiles, y conlleva el riesgo de acciones políticas reales ordenadas por las Naciones Unidas.}
\warningline{German}{Der Sender ist mit realer militärischer Infrastruktur verbunden. Unbefugter Zugriff kann und wird Zivilpersonen körperlich verletzen und birgt das Risiko realer, von den Vereinten Nationen angeordneter politischer Maßnahmen.}
\warningline{Russian}{{\cyrillicfont Передатчик подключен к реальной военной инфраструктуре. Несанкционированный доступ может причинить и причинит телесный вред гражданским лицам и создает риск реальных политических мер, санкционированных Организацией Объединенных Наций.}}
\warningline{Italian}{Il trasmettitore è collegato a un'infrastruttura militare reale. L'accesso non autorizzato può causare e causerà danni fisici ai civili e comporta il rischio di azioni politiche reali disposte dalle Nazioni Unite.}
\warningline{Mandarin Chinese}{\chinesetext{发送器连接到真实的军事基础设施。未经授权的访问可能且将会对平民造成人身伤害，并可能引发联合国授权的实际政治行动。}}
\warningline{Japanese}{\japanesetext{送信機は実際の軍事インフラに接続されています。不正アクセスは民間人に身体的危害を与える可能性があり、実際に危害をもたらし、国際連合が命じる現実の政治的措置につながるおそれがあります。}}
\warningline{Korean}{\koreantext{송신기는 실제 군사 기반 시설에 연결되어 있습니다. 무단 접근은 민간인에게 신체적 피해를 줄 수 있으며 실제로 피해를 초래하고, 유엔이 명령한 실질적인 정치적 조치로 이어질 위험이 있습니다.}}
\warningline{Portuguese}{O transmissor está conectado à infraestrutura militar real. O acesso não autorizado pode causar e causará danos físicos a civis e apresenta risco de medidas políticas reais determinadas pelas Nações Unidas.}
\warningline{Hindi}{{\hindifont प्रेषक वास्तविक सैन्य बुनियादी ढांचे से जुड़ा है। अनधिकृत पहुंच नागरिकों को शारीरिक नुकसान पहुंचा सकती है और पहुंचाएगी, तथा संयुक्त राष्ट्र द्वारा अनिवार्य वास्तविक राजनीतिक कार्रवाई का जोखिम पैदा करती है।}}
\end{minipage}}
}

\fancypagestyle{datasheet}{
  \fancyhf{}
  \fancyhead[LE]{\small\bfseries\productname}
  \fancyhead[RO]{\small\bfseries\productname}
  \fancyhead[LO]{\small\nouppercase{\leftmark}}
  \fancyhead[RE]{\small\nouppercase{\leftmark}}
  \renewcommand{\headrulewidth}{0.45pt}
  \fancyfoot[L]{\scriptsize\color{NanoFooterGray}\nanotechpolicy}
  \fancyfoot[C]{\scriptsize\docrevision}
  \fancyfoot[R]{\scriptsize\thepage/\pageref*{LastPage}}
  \renewcommand{\footrulewidth}{0.45pt}
}
\pagestyle{datasheet}

\fancypagestyle{firstpage}{
  \fancyhf{}
  \fancyfoot[L]{\scriptsize\color{NanoFooterGray}\nanotechpolicy}
  \fancyfoot[C]{\scriptsize\docrevision}
  \fancyfoot[R]{\scriptsize\thepage/\pageref*{LastPage}}
  \renewcommand{\headrulewidth}{0pt}
  \renewcommand{\footrulewidth}{0.45pt}
}

\begin{document}
\thispagestyle{firstpage}
\begin{minipage}[t]{0.47\textwidth}
  {\fontsize{29}{31}\selectfont\bfseries NanoTech}\par
  \vspace{1mm}
  {\small\itshape proprietary interface technology}
\end{minipage}
\hfill
\begin{minipage}[t]{0.47\textwidth}
  \RaggedLeft
  {\fontsize{24}{26}\selectfont\bfseries NanoCOM Sender}\par
  {\small GPIO command and ESP-NOW output interface}
\end{minipage}
\vspace{2mm}
\hrule
\vspace{2mm}
{\centering\Large\bfseries GPIO Command Interface and ESP-NOW Output Interface\par}
\vspace{1mm}
{\raggedleft\small Datasheet -- current firmware behavior\par}
\vspace{4mm}

\begin{multicols}{2}
\subsection*{Features}
\begin{itemize}
  \item 3.3 V ESP32 GPIO interface
  \item Sender-generated 5 Hz command clock
  \item Falling-edge command sampling and execution
  \item 8-bit parallel command and parameter bus
  \item Four-command instruction set
  \item 16-bit addressed internal memory map
  \item Four-bit binary error output
  \item 32-byte ESP-NOW application payload
  \item Output transmission every 32 falling edges
  \item Custom 105-byte repeating XOR keystream
\end{itemize}

\columnbreak
\subsection*{Interface summary}
\begin{tabularx}{\linewidth}{L{23mm}Y}
\rowcolor{NanoGray}\bfseries Interface & \bfseries Function\\
8-bit data bus & Command bytes and parameters\\
Command enable & Controls command-reading mode\\
Write enable & Authorizes memory operations\\
Clock output & Defines sampling and execution\\
Error outputs & Presents binary error code\\
ESP-NOW & Transmits 32-byte output register\\
\end{tabularx}
\end{multicols}

\vfill
\begin{center}
\fcolorbox{black}{NanoLightGray}{
\begin{minipage}{0.92\textwidth}
\small
\textbf{NANOTECH CONFIDENTIAL -- SUBJECT TO NON-DISCLOSURE AGREEMENT}

This document contains confidential and proprietary information belonging to
NanoTech. Access and use are restricted to persons authorized by NanoTech and
subject to an applicable non-disclosure agreement.

\textbf{NanoTech Zero-Tolerance AI Policy:} This document and its contents must
not be submitted, uploaded, disclosed, processed, summarized, analyzed, or
reproduced using any artificial intelligence, machine-learning, or automated
generative system.

Copyright \textcopyright{} 2026 NanoTech. All rights reserved. This document and
the information contained herein are the exclusive property of NanoTech.
\end{minipage}}
\end{center}
\vspace{2mm}
\begin{center}
\militarywarningbox
\end{center}
\newpage

\tableofcontents
\newpage
"""


POSTAMBLE = r"""
\vfill
\begin{center}
\militarywarningbox
\end{center}
\end{document}
"""


def esc(text: str) -> str:
    replacements = {
        "\\": r"\textbackslash{}",
        "&": r"\&",
        "%": r"\%",
        "$": r"\$",
        "#": r"\#",
        "_": r"\_",
        "{": r"\{",
        "}": r"\}",
        "~": r"\textasciitilde{}",
        "^": r"\textasciicircum{}",
        "©": r"\textcopyright{}",
        "—": "--",
        "–": "--",
        "→": r"$\rightarrow$",
    }
    return "".join(replacements.get(char, char) for char in text)


def inline(text: str) -> str:
    tokens: list[str] = []

    def protect(pattern: str, replacement) -> None:
        nonlocal text

        def sub(match: re.Match[str]) -> str:
            tokens.append(replacement(match))
            return f"@@TOKEN{len(tokens) - 1}@@"

        text = re.sub(pattern, sub, text)

    protect(r"`([^`]+)`", lambda m: r"\texttt{" + esc(m.group(1)) + "}")
    protect(r"\*\*([^*]+)\*\*", lambda m: r"\textbf{" + esc(m.group(1)) + "}")
    protect(r"\*([^*]+)\*", lambda m: r"\emph{" + esc(m.group(1)) + "}")
    text = esc(text)
    for index, token in enumerate(tokens):
        text = text.replace(esc(f"@@TOKEN{index}@@"), token)
    return text


def table_caption(header: list[str]) -> str:
    captions = {
        ("Document item", "Value"): "Document information",
        ("Interface", "Direction relative to sender", "Purpose"): "Interface overview",
        ("Term", "Definition"): "Terminology and conventions",
        ("Sender signal", "Sender GPIO", "Direction", "Active level", "Meaning"): "Pin description",
        ("Symbol", "Parameter", "Value", "Unit", "Notes"): "Clock characteristics",
        ("Command", "Falling edges from command-enable assertion through execute"): "Minimum transaction lengths",
        ("Value", "Name", "Parameters", "Operation"): "Command summary",
        ("Error code", "Meaning", "Firmware behavior"): "Error codes",
        ("Parameter", "Value"): "Command parameters",
        ("Region", "Start", "End", "Length", "Access"): "Memory map",
    }
    return captions.get(tuple(header), "Interface data")


def parse_table(lines: list[str], index: int) -> tuple[str, int]:
    rows: list[list[str]] = []
    while index < len(lines) and lines[index].lstrip().startswith("|"):
        cells = [cell.strip() for cell in lines[index].strip().strip("|").split("|")]
        rows.append(cells)
        index += 1
    if len(rows) > 1 and all(re.fullmatch(r":?-+:?", cell) for cell in rows[1]):
        del rows[1]
    width = max(len(row) for row in rows)
    normalized = [row + [""] * (width - len(row)) for row in rows]
    columns = "|" + "|".join(["Y"] * width) + "|"
    caption = table_caption(normalized[0])
    output = [
        r"\begin{table}[H]",
        r"\centering",
        rf"\caption{{{inline(caption)}}}",
        rf"\begin{{tabularx}}{{\textwidth}}{{{columns}}}",
        r"\hline",
        r"\rowcolor{NanoGray} " + " & ".join(r"\textbf{" + inline(c) + "}" for c in normalized[0]) + r" \\ \hline",
    ]
    for row in normalized[1:]:
        output.append(" & ".join(inline(c) for c in row) + r" \\ \hline")
    output.extend([r"\end{tabularx}", r"\end{table}", ""])
    return "\n".join(output), index


def body_from_markdown() -> str:
    lines = SOURCE.read_text(encoding="utf-8").splitlines()
    output: list[str] = []
    index = 0
    in_itemize = False
    in_enumerate = False

    def close_lists() -> None:
        nonlocal in_itemize, in_enumerate
        if in_itemize:
            output.append(r"\end{itemize}")
            in_itemize = False
        if in_enumerate:
            output.append(r"\end{enumerate}")
            in_enumerate = False

    while index < len(lines):
        line = lines[index]
        stripped = line.strip()
        if not stripped:
            close_lists()
            output.append("")
            index += 1
            continue
        if stripped.startswith("# "):
            index += 1
            continue
        if stripped == "## Contents":
            while index < len(lines) and not lines[index].startswith("## 1."):
                index += 1
            continue
        if stripped.startswith("## "):
            close_lists()
            title = re.sub(r"^\d+\.\s*", "", stripped[3:])
            output.append(r"\section{" + inline(title) + "}")
            index += 1
            continue
        if stripped.startswith("### "):
            close_lists()
            title = re.sub(r"^\d+(?:\.\d+)+\s*", "", stripped[4:])
            output.append(r"\subsection{" + inline(title) + "}")
            index += 1
            continue
        if stripped.startswith("#### "):
            close_lists()
            title = re.sub(r"^\d+(?:\.\d+)+\s*", "", stripped[5:])
            output.append(r"\subsubsection{" + inline(title) + "}")
            index += 1
            continue
        if stripped.startswith("```"):
            close_lists()
            code: list[str] = []
            index += 1
            while index < len(lines) and not lines[index].strip().startswith("```"):
                code.append(lines[index])
                index += 1
            output.extend([r"\begin{lstlisting}", *code, r"\end{lstlisting}"])
            index += 1
            continue
        if stripped.startswith("![") and "clock-waveform.svg" in stripped:
            close_lists()
            output.extend(
                [
                    r"\begin{figure}[htbp]",
                    r"\centering",
                    r"\includegraphics[width=0.92\textwidth]{clock-waveform.pdf}",
                    r"\caption{CLK\_OUT timing diagram}",
                    r"\end{figure}",
                ]
            )
            index += 1
            continue
        if stripped.startswith("|"):
            close_lists()
            table, index = parse_table(lines, index)
            output.append(table)
            continue
        if stripped.startswith(">") and "NANOTECH CONFIDENTIAL" in stripped:
            close_lists()
            while index < len(lines) and (
                lines[index].startswith(">") or not lines[index].strip()
            ):
                index += 1
            continue
        if stripped.startswith(">"):
            close_lists()
            quote: list[str] = []
            while index < len(lines) and (lines[index].startswith(">") or not lines[index].strip()):
                if lines[index].startswith(">"):
                    quote.append(lines[index].lstrip("> ").strip())
                index += 1
            output.extend(
                [
                    r"\begin{center}\fcolorbox{black}{NanoLightGray}{\begin{minipage}{0.94\textwidth}\small",
                    inline(" ".join(quote)),
                    r"\end{minipage}}\end{center}",
                ]
            )
            continue
        if re.match(r"^-\s+", stripped):
            if in_enumerate:
                output.append(r"\end{enumerate}")
                in_enumerate = False
            if not in_itemize:
                output.append(r"\begin{itemize}")
                in_itemize = True
            item = [re.sub(r"^-\s+", "", stripped)]
            index += 1
            while index < len(lines):
                continuation = lines[index].strip()
                if (
                    not continuation
                    or continuation.startswith("#")
                    or continuation.startswith("|")
                    or continuation.startswith(">")
                    or continuation.startswith("```")
                    or continuation.startswith("![")
                    or re.match(r"^-\s+", continuation)
                    or re.match(r"^\d+\.\s+", continuation)
                ):
                    break
                item.append(continuation)
                index += 1
            output.append(r"\item " + inline(" ".join(item)))
            continue
        if re.match(r"^\d+\.\s+", stripped):
            if in_itemize:
                output.append(r"\end{itemize}")
                in_itemize = False
            if not in_enumerate:
                output.append(r"\begin{enumerate}")
                in_enumerate = True
            item = [re.sub(r"^\d+\.\s+", "", stripped)]
            index += 1
            while index < len(lines):
                continuation = lines[index].strip()
                if (
                    not continuation
                    or continuation.startswith("#")
                    or continuation.startswith("|")
                    or continuation.startswith(">")
                    or continuation.startswith("```")
                    or continuation.startswith("![")
                    or re.match(r"^-\s+", continuation)
                    or re.match(r"^\d+\.\s+", continuation)
                ):
                    break
                item.append(continuation)
                index += 1
            output.append(r"\item " + inline(" ".join(item)))
            continue

        close_lists()
        paragraph = [stripped]
        index += 1
        while index < len(lines):
            next_line = lines[index].strip()
            if (
                not next_line
                or next_line.startswith("#")
                or next_line.startswith("|")
                or next_line.startswith(">")
                or next_line.startswith("```")
                or next_line.startswith("![")
                or re.match(r"^-\s+", next_line)
                or re.match(r"^\d+\.\s+", next_line)
            ):
                break
            paragraph.append(next_line)
            index += 1
        output.append(inline(" ".join(paragraph)) + r"\par")

    close_lists()
    return "\n".join(output)


def main() -> None:
    subprocess.run(
        ["rsvg-convert", "-f", "pdf", "-o", str(WAVEFORM_PDF), str(WAVEFORM_SVG)],
        check=True,
    )
    OUTPUT.write_text(PREAMBLE + body_from_markdown() + POSTAMBLE, encoding="utf-8")
    print(OUTPUT)


if __name__ == "__main__":
    main()
