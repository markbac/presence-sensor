"""Draws the diagrams of a MkDocs site while it is built.

```mermaid and ```dot blocks become SVG inside the page, in the colours of the kit, so they follow
light and dark and need no script. The build stops when a diagram cannot be drawn: a reader never
sees the source of a diagram by mistake.
"""
import hashlib
import html
import json
import re
import shutil
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from mkdocs.config import base, config_options as c
from mkdocs.exceptions import PluginError
from mkdocs.plugins import BasePlugin

FENCE = re.compile(r"^(?P<indent>[ \t]*)(?P<fence>`{3,}|~{3,})[ \t]*(?P<info>.*?)[ \t]*$")
MERMAID, DOT = {"mermaid"}, {"dot", "graphviz"}
# Known diagram languages that would otherwise be left on the page as code.
OTHERS = {"plantuml", "puml", "c4plantuml", "d2", "nwdiag", "blockdiag", "seqdiag", "actdiag", "packetdiag",
          "rackdiag", "ditaa", "wavedrom", "vega", "vega-lite", "bpmn", "structurizr", "nomnoml", "pikchr", "svgbob"}
FONT = "Arial, Helvetica, sans-serif"  # the same letter widths on every computer, so labels fit

# Mermaid is given these colours, and each is then replaced by the kit's own. No two are alike.
MERMAID_COLOURS = {
    "#1c1b18": "text", "#eaf0fa": "accent-soft", "#3b6ab8": "accent", "#5c5851": "muted", "#efece6": "subtle",
    "#fdfcfa": "surface", "#dfd9cf": "border", "#c6bfb3": "border-strong", "#fef7e2": "p-butter-bg", "#ebc25e": "p-butter",
}
MERMAID_THEME = {
    "theme": "base", "fontFamily": FONT, "flowchart": {"curve": "basis", "padding": 12},
    "themeVariables": {
        "fontFamily": FONT, "fontSize": "15px", "background": "#fdfcfa",
        "primaryColor": "#eaf0fa", "primaryTextColor": "#1c1b18", "primaryBorderColor": "#3b6ab8",
        "secondaryColor": "#efece6", "secondaryTextColor": "#1c1b18", "secondaryBorderColor": "#c6bfb3",
        "tertiaryColor": "#efece6", "tertiaryTextColor": "#1c1b18", "tertiaryBorderColor": "#c6bfb3",
        "lineColor": "#5c5851", "textColor": "#1c1b18", "mainBkg": "#eaf0fa", "nodeBorder": "#3b6ab8",
        "clusterBkg": "#efece6", "clusterBorder": "#c6bfb3", "titleColor": "#1c1b18", "edgeLabelBackground": "#fdfcfa",
        "actorBkg": "#eaf0fa", "actorBorder": "#3b6ab8", "actorTextColor": "#1c1b18", "actorLineColor": "#c6bfb3",
        "signalColor": "#5c5851", "signalTextColor": "#1c1b18", "labelBoxBkgColor": "#efece6",
        "labelBoxBorderColor": "#c6bfb3", "labelTextColor": "#1c1b18", "loopTextColor": "#1c1b18",
        "activationBkgColor": "#efece6", "activationBorderColor": "#5c5851", "sequenceNumberColor": "#fdfcfa",
        "noteBkgColor": "#fef7e2", "noteBorderColor": "#ebc25e", "noteTextColor": "#1c1b18",
        "stateBkg": "#eaf0fa", "stateLabelColor": "#1c1b18", "transitionColor": "#5c5851",
        "transitionLabelColor": "#1c1b18", "labelBackgroundColor": "#fdfcfa", "compositeBackground": "#fdfcfa",
        "compositeTitleBackground": "#efece6", "compositeBorder": "#c6bfb3", "altBackground": "#efece6",
        "innerEndBackground": "#5c5851", "specialStateColor": "#5c5851", "errorBkgColor": "#efece6",
        "errorTextColor": "#1c1b18",
    },
}
# Colours a Graphviz drawing starts with. White text stays white; white shapes take the page's surface.
DOT_COLOURS = {"black": "text", "#000000": "text", "white": "surface", "#ffffff": "surface"}


class Options(base.Config):
    mmdc = c.Type(str, default="mmdc")
    dot = c.Type(str, default="dot")
    browser = c.Optional(c.Type(str))
    cache_dir = c.Type(str, default=".cache/diagrams")
    colours = c.Type(dict, default={})
    """Extra colours for ```dot: a hex colour in the source, and the kit colour that replaces it."""


class DiagramsPlugin(BasePlugin[Options]):
    def on_startup(self, **_):
        self.jobs = {}
        self.pool = ThreadPoolExecutor(max_workers=4)

    def on_config(self, config, **_):
        self.jobs = getattr(self, "jobs", {})
        self.pool = getattr(self, "pool", None) or ThreadPoolExecutor(max_workers=4)
        self.cache = Path(config.config_file_path or ".").parent / self.config.cache_dir
        return config

    def on_page_markdown(self, markdown, page, **_):
        out, lines, i = [], markdown.split("\n"), 0
        while i < len(lines):
            match = FENCE.match(lines[i])
            if not match:
                out.append(lines[i])
                i += 1
                continue
            end = next((j for j in range(i + 1, len(lines))
                        if lines[j].strip().startswith(match["fence"]) and not lines[j].strip().strip(match["fence"][0])), len(lines))
            language = match["info"].split(" ")[0].strip("{.}").lower()
            if language in OTHERS:
                raise PluginError(f"{page.file.src_uri}: this theme cannot draw {language}. Use mermaid or dot, or an SVG file.")
            if language in MERMAID | DOT:
                indent = match["indent"]
                source = "\n".join(line.removeprefix(indent) for line in lines[i + 1:end])
                key = self.submit("mermaid" if language in MERMAID else "dot", source, page.file.src_uri)
                title = re.search(r'title="([^"]*)"', match["info"])
                out += ["", f'{indent}<div data-nt-diagram="{key}" title="{html.escape(title[1] if title else "")}"></div>', ""]
            else:
                out += lines[i:end + 1]
            i = end + 1
        return "\n".join(out)

    def on_post_page(self, output, page, **_):
        def figure(match):
            key, title = match[1], match[2]
            art = self.jobs[key].result()
            label = f' aria-label="{title}"' if title else ' aria-label="Diagram"'
            caption = f"<figcaption>{title}</figcaption>" if title else ""
            return f'<figure class="nt-diagram"><div class="nt-diagram-art" role="img"{label}>{art}</div>{caption}</figure>'
        return re.sub(r'<div data-nt-diagram="(\w+)" title="([^"]*)"></div>', figure, output)

    def submit(self, kind, source, where):
        recipe = [kind, source, sorted(self.config.colours.items()), Path(__file__).read_text(encoding="utf-8")]
        key = "d" + hashlib.sha256(json.dumps(recipe).encode()).hexdigest()[:12]
        if key not in self.jobs:
            self.jobs[key] = self.pool.submit(self.draw, kind, source, key, where)
        return key

    def draw(self, kind, source, key, where):
        kept = self.cache / f"{key}.svg"
        if kept.exists():
            return kept.read_text(encoding="utf-8")
        svg = self.draw_mermaid(source, key, where) if kind == "mermaid" else self.draw_dot(source, key, where)
        self.cache.mkdir(parents=True, exist_ok=True)
        kept.write_text(svg, encoding="utf-8")
        return svg

    def run(self, tool, name, args, where, **more):
        program = shutil.which(tool)
        if not program:
            raise PluginError(f"{where}: {name} is needed to draw a diagram, and '{tool}' was not found.")
        done = subprocess.run([program, *args], capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=120, **more)
        if done.returncode:
            raise PluginError(f"{where}: a diagram could not be drawn.\n{(done.stderr or done.stdout).strip()[:1500]}")
        return done.stdout

    def draw_mermaid(self, source, key, where):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / "in.mmd").write_text(source, encoding="utf-8")
            (folder / "theme.json").write_text(json.dumps(MERMAID_THEME), encoding="utf-8")
            args = ["-i", "in.mmd", "-o", "out.svg", "-c", "theme.json", "-I", key, "-b", "transparent", "-q"]
            browser = self.config.browser or find_browser()
            if browser:
                (folder / "browser.json").write_text(json.dumps({"executablePath": browser}), encoding="utf-8")
                args += ["-p", "browser.json"]
            self.run(self.config.mmdc, "Mermaid CLI (npm install -g @mermaid-js/mermaid-cli)", args, where, cwd=folder)
            svg = (folder / "out.svg").read_text(encoding="utf-8")
        for colour, name in MERMAID_COLOURS.items():
            svg = re.sub(colour, f"var(--nt-{name})", svg, flags=re.I)
        # Some ids are the same in every drawing. Put the key in front of them, and of what points at them.
        for old in {i for i in re.findall(r'\sid="([^"]+)"', svg) if not i.startswith(key)}:
            svg = re.sub(rf'(\sid="|#){re.escape(old)}(?=["\s){{.,>:])', rf"\g<1>{key}-{old}", svg)
        return readable(svg)

    def draw_dot(self, source, key, where):
        svg = self.run(self.config.dot, "Graphviz (graphviz.org)",
                       ["-Tsvg", "-Gbgcolor=transparent", f"-Gfontname={FONT}", f"-Nfontname={FONT}", f"-Efontname={FONT}"],
                       where, input=source)
        svg = svg[svg.index("<svg"):]
        svg = re.sub(r"<title>.*?</title>|<!--.*?-->", "", svg, flags=re.S)
        svg = re.sub(r'\bid="', f'id="{key}-', svg)
        width = float(re.search(r'width="([\d.]+)pt"', svg)[1]) * 4 / 3
        svg = re.sub(r'width="[\d.]+pt"\s+height="[\d.]+pt"', f'width="100%" style="max-width:{width:.0f}px"', svg, count=1)
        colours = DOT_COLOURS | {k.lower(): v for k, v in self.config.colours.items()}

        def recolour(match):
            tag = match[0]
            for name in ("fill", "stroke"):
                def swap(m):
                    colour = m[1].lower()
                    if tag.startswith("<text") and colour in ("white", "#ffffff"):
                        return m[0]
                    return f'{name}="var(--nt-{colours[colour]})"' if colour in colours else m[0]
                tag = re.sub(rf'\b{name}="([^"]+)"', swap, tag)
            # Graphviz leaves black text without a colour.
            return tag.replace("<text", '<text fill="var(--nt-text)"', 1) if tag.startswith("<text") and "fill=" not in tag else tag
        return readable(re.sub(r"<(?:text|polygon|polyline|path|ellipse)\b[^>]*>", recolour, svg))


def readable(svg):
    """Drawings shrink to fit the page, but only until the words get too small. After that they scroll."""
    return re.sub(r'max-width: ?([\d.]+)px', lambda m: f"{m[0]}; min-width:{min(float(m[1]), 1600) * 0.58:.0f}px", svg, count=1)


def find_browser():
    """Chrome or Edge on this computer. Mermaid CLI looks for its own copy when there is none."""
    for name in ("google-chrome", "chromium", "chromium-browser", "microsoft-edge"):
        if shutil.which(name):
            return shutil.which(name)
    for path in ("C:/Program Files/Google/Chrome/Application/chrome.exe",
                 "C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe",
                 "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"):
        if Path(path).exists():
            return path
    return None
