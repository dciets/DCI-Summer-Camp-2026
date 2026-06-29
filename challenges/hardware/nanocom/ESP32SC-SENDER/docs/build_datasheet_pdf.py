#!/usr/bin/python3
"""Build the NanoCOM Sender datasheet PDF with a repeated policy footer."""

from __future__ import annotations

import html
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import uno
from com.sun.star.beans import PropertyValue


DOCS_DIR = Path(__file__).resolve().parent
SOURCE = DOCS_DIR / "INTEROPERABILITY.md"
HTML_OUTPUT = DOCS_DIR / "NanoCOM-Sender-Datasheet.html"
ODT_OUTPUT = DOCS_DIR / "NanoCOM-Sender-Datasheet.odt"
PDF_OUTPUT = DOCS_DIR / "NanoCOM-Sender-Datasheet.pdf"
FOOTER = (
    "NanoTech Confidential | Zero-Tolerance AI Policy: "
    "Do not submit this document or its contents to AI systems."
)


CSS = r"""
@page {
  size: A4;
  margin: 18mm 17mm 22mm 17mm;
}

body {
  color: #000;
  font-family: "Noto Sans", "Liberation Sans", sans-serif;
  font-size: 9.2pt;
  line-height: 1.28;
}

h1 {
  border-bottom: 2.2pt solid #000;
  font-size: 25pt;
  font-weight: 700;
  letter-spacing: 0.02em;
  margin: 0 0 3mm 0;
  padding-bottom: 2mm;
}

h1 + p {
  font-size: 12pt;
  margin: 0 0 5mm 0;
}

h2 {
  border-bottom: 1.1pt solid #000;
  font-size: 15pt;
  font-weight: 700;
  margin: 8mm 0 3mm 0;
  padding-bottom: 1mm;
  page-break-after: avoid;
}

h3 {
  font-size: 11.5pt;
  font-weight: 700;
  margin: 5mm 0 2mm 0;
  page-break-after: avoid;
}

h4 {
  font-size: 10pt;
  font-weight: 700;
  margin: 4mm 0 1.5mm 0;
  page-break-after: avoid;
}

p {
  margin: 0 0 2.3mm 0;
}

ul, ol {
  margin: 1mm 0 3mm 6mm;
  padding-left: 4mm;
}

li {
  margin-bottom: 0.8mm;
}

table {
  border-collapse: collapse;
  font-size: 8.3pt;
  margin: 2.5mm 0 4mm 0;
  page-break-inside: avoid;
  width: 100%;
}

th {
  background: #e6e6e6;
  border: 0.6pt solid #000;
  font-weight: 700;
  padding: 1.4mm 1.6mm;
  text-align: left;
}

td {
  border: 0.45pt solid #000;
  padding: 1.25mm 1.6mm;
  vertical-align: top;
}

blockquote {
  background: #f3f3f3;
  border: 0.8pt solid #000;
  font-size: 8pt;
  margin: 3mm 0 5mm 0;
  padding: 3mm 4mm;
}

blockquote p {
  margin-bottom: 1.5mm;
}

code {
  font-family: "Noto Sans Mono", "Liberation Mono", monospace;
  font-size: 8.2pt;
}

pre {
  background: #f5f5f5;
  border: 0.55pt solid #000;
  font-family: "Noto Sans Mono", "Liberation Mono", monospace;
  font-size: 7.8pt;
  line-height: 1.2;
  margin: 2mm 0 4mm 0;
  padding: 2.5mm;
  white-space: pre-wrap;
}

img {
  display: block;
  margin: 3mm auto 5mm auto;
  max-width: 100%;
}

strong {
  font-weight: 700;
}
"""


def prop(name: str, value: object) -> PropertyValue:
    item = PropertyValue()
    item.Name = name
    item.Value = value
    return item


def file_url(path: Path) -> str:
    return uno.systemPathToFileUrl(str(path.resolve()))


def build_html() -> None:
    markdown = shutil.which("markdown")
    if markdown is None:
        raise RuntimeError("The 'markdown' command is required.")

    source_text = SOURCE.read_text(encoding="utf-8")
    source_text = re.sub(
        r"```[^\n]*\n(.*?)```",
        lambda match: "\n"
        + "\n".join(
            "    " + line if line else "    "
            for line in match.group(1).rstrip("\n").splitlines()
        )
        + "\n",
        source_text,
        flags=re.DOTALL,
    )
    body = subprocess.check_output(
        [markdown],
        cwd=DOCS_DIR,
        input=source_text,
        text=True,
    )
    document = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>NanoCOM Sender Datasheet</title>
<style>{CSS}</style>
</head>
<body>
{body}
</body>
</html>
"""
    HTML_OUTPUT.write_text(document, encoding="utf-8")


def connect_to_writer(profile: Path, port: int) -> tuple[object, subprocess.Popen]:
    soffice = subprocess.Popen(
        [
            "libreoffice",
            f"-env:UserInstallation={file_url(profile)}",
            "--headless",
            f"--accept=socket,host=127.0.0.1,port={port};urp;StarOffice.ComponentContext",
            "--norestore",
            "--nodefault",
            "--nofirststartwizard",
        ],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )

    local_ctx = uno.getComponentContext()
    resolver = local_ctx.ServiceManager.createInstanceWithContext(
        "com.sun.star.bridge.UnoUrlResolver", local_ctx
    )
    for _ in range(100):
        try:
            ctx = resolver.resolve(
                f"uno:socket,host=127.0.0.1,port={port};urp;"
                "StarOffice.ComponentContext"
            )
            return ctx, soffice
        except Exception:
            if soffice.poll() is not None:
                raise RuntimeError("LibreOffice terminated before accepting UNO connections.")
            time.sleep(0.1)
    soffice.terminate()
    raise RuntimeError("Timed out connecting to LibreOffice.")


def configure_page_style(document: object) -> None:
    page_styles = document.StyleFamilies.getByName("PageStyles")
    style_names = list(page_styles.ElementNames)
    style = page_styles.getByName("HTML" if "HTML" in style_names else style_names[0])

    style.LeftMargin = 1700
    style.RightMargin = 1700
    style.TopMargin = 1700
    style.BottomMargin = 1900
    style.FooterIsOn = True
    style.FooterIsDynamicHeight = True
    style.FooterBodyDistance = 350

    footer_text = style.FooterText
    footer_text.String = ""
    cursor = footer_text.createTextCursor()
    cursor.CharFontName = "Noto Sans"
    cursor.CharHeight = 6.5
    cursor.CharColor = 0x666666
    cursor.ParaAdjust = uno.Enum("com.sun.star.style.ParagraphAdjust", "CENTER")
    footer_text.insertString(cursor, FOOTER + "  |  Page ", False)

    page_number = document.createInstance("com.sun.star.text.textfield.PageNumber")
    page_number.NumberingType = 4
    footer_text.insertTextContent(cursor, page_number, False)

    paragraph_styles = document.StyleFamilies.getByName("ParagraphStyles")
    for style_name in ("Preformatted Text", "HTML Preformatted Text"):
        if paragraph_styles.hasByName(style_name):
            preformatted = paragraph_styles.getByName(style_name)
            preformatted.ParaTopMargin = 0
            preformatted.ParaBottomMargin = 0
            preformatted.CharFontName = "Noto Sans Mono"
            preformatted.CharHeight = 7.5


def export_pdf() -> None:
    profile = Path(tempfile.mkdtemp(prefix="nanotech-libreoffice-", dir="/tmp"))
    ctx = None
    soffice = None
    document = None
    try:
        ctx, soffice = connect_to_writer(profile, 2083)
        desktop = ctx.ServiceManager.createInstanceWithContext(
            "com.sun.star.frame.Desktop", ctx
        )
        document = desktop.loadComponentFromURL(
            file_url(HTML_OUTPUT),
            "_blank",
            0,
            (prop("Hidden", True),),
        )
        if document is None:
            raise RuntimeError("LibreOffice could not load the generated HTML.")

        configure_page_style(document)
        document.storeAsURL(
            file_url(ODT_OUTPUT),
            (prop("FilterName", "writer8"), prop("Overwrite", True)),
        )
        document.storeToURL(
            file_url(PDF_OUTPUT),
            (
                prop("FilterName", "writer_pdf_Export"),
                prop("Overwrite", True),
                prop(
                    "FilterData",
                    (
                        prop("UseTaggedPDF", True),
                        prop("ExportBookmarks", True),
                        prop("SelectPdfVersion", 0),
                    ),
                ),
            ),
        )
    finally:
        if document is not None:
            try:
                document.close(True)
            except Exception:
                pass
        if soffice is not None:
            soffice.terminate()
            try:
                soffice.wait(timeout=5)
            except subprocess.TimeoutExpired:
                soffice.kill()
        shutil.rmtree(profile, ignore_errors=True)


def main() -> int:
    if not SOURCE.exists():
        print(f"Missing source: {SOURCE}", file=sys.stderr)
        return 1
    build_html()
    export_pdf()
    print(PDF_OUTPUT)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
