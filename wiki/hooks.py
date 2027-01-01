"""Brings the project's own documents into the wiki, so that each fact is written once.

The design and reference pages are read from docs/ and hardware/ at every build. Links between them
are pointed at the wiki page, or at the file on GitHub when the wiki does not hold it.
"""
import hashlib
import posixpath
import re
from pathlib import Path

import yaml
from mkdocs.exceptions import PluginError
from mkdocs.structure.files import File

REPO = Path(__file__).resolve().parent.parent
GITHUB = "https://github.com/markbac/presence-sensor/blob/breadboard/"
GITHUB_FOLDER = GITHUB.replace("/blob/", "/tree/")

PAGES = {
    "docs/architecture/00_introduction.md": "design/index.md",
    "docs/architecture/02_hardware.md": "design/hardware.md",
    "docs/architecture/03_enclosures.md": "design/enclosures.md",
    "docs/architecture/04_firmware.md": "design/firmware.md",
    "docs/architecture/05_decisions.md": "design/decisions/index.md",
    "docs/api/00_interfaces.md": "reference/index.md",
    "docs/testing/test_cases.md": "reference/test-cases.md",
    "docs/glossary.yml": "reference/glossary.md",
    "requirements": "reference/requirements.md",
    "hardware/parts.md": "build/parts.md",
    "hardware/pcb/README.md": "build/board.md",
    "hardware/enclosure/README.md": "build/case.md",
    "hardware/pcb": "build/board.md",
    "hardware/enclosure": "build/case.md",
}
DECISIONS = sorted((REPO / "docs/architecture/decisions").glob("*.md"))
PAGES |= {f"docs/architecture/decisions/{f.name}": f"design/decisions/{f.name}" for f in DECISIONS}
PICTURES = {f"docs/architecture/images/{f.name}": f"images/{f.name}" for f in (REPO / "docs/architecture/images").iterdir()}
PICTURES |= {"hardware/pcb/images/board-top.png": "images/board-front.png",
             "hardware/pcb/images/board-bottom.png": "images/board-back.png",
             "hardware/pcb/images/schematic.svg": "images/schematic.svg"}
# The interface document is one file with a chapter for each interface. The wiki gives each a page.
CHAPTERS = {
    "Interfaces": "index", "Matter": "matter", "Serial console": "commands", "Web page and API": "web-api",
    "LD2412 messages": "ld2412", "LD2420 messages": "ld2420", "LD2450 messages": "ld2450", "Home Assistant rules": "rules",
}
# Sentences that make sense in the printed document only.
REPLACE = {
    "docs/architecture/00_introduction.md": [
        ("The serial, web, radar and Matter interfaces are in the interface specification, `docs/api`. ",
         "The serial, web, radar and Matter interfaces are in the [reference](../reference/index.md). "),
        ("The design as first agreed is in `docs/superpowers/specs/2026-12-28-presence-sensor-design.md`.",
         f"The design as first agreed is in the [design specification]({GITHUB}docs/superpowers/specs/2026-12-28-presence-sensor-design.md)."),
        ("The C4 chapters that follow are generated from `docs/architecture/workspace.dsl`. Change the model, not those chapters.\n",
         "The [C4 model](c4.md) shows the parts and how they talk to each other.\n"),
    ],
}
C4_VIEWS = [
    ("SystemContext", "The sensor and what is around it", "People, Home Assistant, the Thread network and the lights. The grey boxes are not part of this project."),
    ("Containers", "Inside one unit", "The firmware, its saved settings and the modules plugged into the board. Modules that say Optional can be left out."),
    ("Components", "Inside the firmware", "Each box is a part of the program with one job."),
    ("Startup", "From power-on to the first report", "The numbers give the order."),
    ("MirrorSit", "Someone sits down at the mirror", "The numbers give the order."),
    ("Deployment", "Two example units in a home", "Both units run the same firmware on the same board."),
]


def read(name):
    text = (REPO / name).read_text(encoding="utf-8")
    for old, new in REPLACE.get(name, []):
        if old not in text:
            raise PluginError(f"wiki/hooks.py: {name} no longer has the sentence: {old[:60]}")
        text = text.replace(old, new)
    return text


def body(text):
    return re.sub(r"\A---\n.*?\n---\n", "", text, flags=re.S).lstrip("\n")


def link(target, source, page):
    """Where a link in a repository file should go from a wiki page."""
    for start in (GITHUB, GITHUB_FOLDER):
        if target.startswith(start):
            path, _, anchor = target[len(start):].partition("#")
            break
    else:
        if re.match(r"[a-z]+:|#", target) or target.endswith("reference/index.md") or target == "c4.md":
            return target
        path, _, anchor = target.partition("#")
        path = posixpath.normpath(posixpath.join(posixpath.dirname(source), path))
    path = path.rstrip("/")
    inside = PAGES.get(path) or PICTURES.get(path)
    if not inside:
        if not (REPO / path).exists():
            raise PluginError(f"wiki: {source} links to {path}, which does not exist")
        return (GITHUB_FOLDER if (REPO / path).is_dir() else GITHUB) + path + (f"#{anchor}" if anchor else "")
    return posixpath.relpath(inside, posixpath.dirname(page) or ".") + (f"#{anchor}" if anchor else "")


def relink(text, source, page):
    return re.sub(r"(\]\()([^)\s]+)(\))", lambda m: m[1] + link(m[2], source, page) + m[3], text)


def chapters(name):
    """Splits a document at its level 1 headings, leaving code blocks alone."""
    parts, title, inside = {}, None, False
    for line in body(read(name)).split("\n"):
        inside ^= line.startswith("```")
        if line.startswith("# ") and not inside:
            title = line[2:]
            parts[title] = []
        parts[title].append(line)
    return {t: "\n".join(lines) for t, lines in parts.items()}


def c4_page():
    now = hashlib.sha256((REPO / "docs/architecture/workspace.dsl").read_bytes().replace(b"\r\n", b"\n")).hexdigest()
    if (REPO / "wiki/c4/source.sha256").read_text().strip() != now:
        raise PluginError("The C4 model has changed. Run: bash wiki/c4.sh")
    out = ["---", "layout: wide", "hide_toc: true", "---", "", "# C4 model", "", "The same design at four distances, from the room down to the parts of the firmware. Choose Enlarge on a drawing to read the small print.", ""]
    for view, title, words in C4_VIEWS:
        dot = (REPO / f"wiki/c4/{view}.dot").read_text(encoding="utf-8")
        dot = re.sub(r"\n\s*label=<<br />.*?>>\n", "\n", dot, count=1, flags=re.S)  # the caption says this
        dot = re.sub(r'point-size="(\d+)"', lambda m: f'point-size="{round(int(m[1]) * 0.55)}"', dot)
        dot = dot.replace("ranksep=1.0, nodesep=1.0", "ranksep=0.55, nodesep=0.35").replace('margin="0.4,0.3"', 'margin="0.26,0.16"')
        # Room round the words on an arrow, so that the line does not run through them.
        dot = re.sub(r"(-> \S+ \[[^\n]*?label=<)(.*?)(>, style=)",
                     r'\1<table border="0" cellborder="0" cellpadding="9"><tr><td>\2</td></tr></table>\3', dot)
        dot = dot.replace("graph [", "graph [labeljust=l, ", 1)  # names of the frames in a corner, clear of the arrows
        # These two carry white words, so they stay as they are instead of following light and dark.
        dot = dot.replace("#2e7d5b", "#2e7d5a").replace("#1168bd", "#1168bc")
        if view != "SystemContext":
            dot = dot.replace("rankdir=LR", "rankdir=TB")
        out += [f"## {title}", "", words, "", f'```dot title="{title}"', dot.strip(), "```", ""]
    source = f"{GITHUB}docs/architecture/workspace.dsl"
    return "\n".join(out + [f"The model is one text file, [workspace.dsl]({source}), in the Structurizr language."])


def decision(path):
    text = path.read_text(encoding="utf-8")
    status, date = (re.search(rf"^{key}: *(.+)$", text, re.M)[1] for key in ("status", "date"))
    title, rest = body(text).split("\n", 1)
    return f"{title}\n\n*{status} on {date}*\n{rest}"


def decision_index():
    rows = ["| Decision | Status |", "|---|---|"]
    for path in DECISIONS:
        text = path.read_text(encoding="utf-8")
        title = re.search(r"^# (.+)$", text, re.M)[1]
        rows.append(f"| [{title}]({path.name}) | {re.search(r'^status: *(.+)$', text, re.M)[1]} |")
    return ("# Decisions\n\nEach choice that shaped the sensor has a short record: the context, the options, the decision and what follows from it. "
            "Accepted means chosen, not proven: nothing has been built yet.\n\n" + "\n".join(rows))


def glossary():
    words = re.findall(r'^"([^"]+)": "([^"]+)"$', (REPO / "docs/glossary.yml").read_text(encoding="utf-8"), re.M)
    return "# Glossary\n\n| Term | Meaning |\n|---|---|\n" + "\n".join(f"| {term} | {meaning} |" for term, meaning in words)


def requirements():
    """One page from the Groma files in requirements/, each need followed by the requirements under it."""
    items = [yaml.safe_load(f.read_text(encoding="utf-8")) for f in (REPO / "requirements").glob("*.yaml")]
    items = sorted((i for i in items if not i.get("deleted")), key=lambda i: i["id"])
    passed = sum(i["verification"]["status"] == "passed" for i in items)
    needs = [i for i in items if i["req_type"] == "stakeholder_need"]
    lost = [i["id"] for i in items if i not in needs and i.get("parentId") not in {n["uid"] for n in needs}]
    if lost:
        raise PluginError(f"wiki/hooks.py: these requirements are not under a need: {lost}")
    out = ["# Requirements", "", f"What the sensor must do: {len(needs)} needs, and {len(items) - len(needs)} requirements that meet them. "
           f"{passed} are covered by tests that pass on a PC. The others have not been checked yet.", "",
           "This page is made from the [Groma](https://github.com/markbac/groma) files in the project, so change them there. "
           "The numbers such as AC-01 are [test cases](test-cases.md).", ""]
    for need in needs:
        out += [f"## {need['id']}: {need['title']}", "", need["content"]["description"], "", f"*Why:* {need['content']['rationale']}", ""]
        for item in (i for i in items if i["parentId"] == need["uid"]):
            state = "passed on a PC" if item["verification"]["status"] == "passed" else item["verification"]["status"].replace("_", " ")
            out += [f"### {item['id']}: {item['title']}", "", item["content"]["description"], "", f"*Why:* {item['content']['rationale']}", ""]
            for rule in item["acceptance_criteria"]:
                cases = ", ".join(link["ref"] for link in rule["links"])
                out.append(f"- {rule['text']}" + (f" ({cases})" if cases else ""))
            out += ["", f"Priority: {item['priority']}. Checked by: {item['verification_method']}, {state}.", ""]
    return "\n".join(out)


def on_files(files, config):
    def add(page, text, source=None):
        made = File.generated(config, page, content=relink(text, source, page) if source else text)
        if source:
            made.edit_uri = GITHUB.replace("/blob/", "/edit/") + source
        files.append(made)

    api = "docs/api/00_interfaces.md"
    split = chapters(api)
    if set(split) != set(CHAPTERS):
        raise PluginError(f"wiki/hooks.py: the chapters of {api} have changed: {sorted(set(split) ^ set(CHAPTERS))}")
    for title, name in CHAPTERS.items():
        add(f"reference/{name}.md", split[title], api)
    for source, page in PAGES.items():
        if source.endswith(".md") and source != api and "decisions" not in page:
            add(page, body(read(source)), source)
    for path in DECISIONS:
        source = f"docs/architecture/decisions/{path.name}"
        add(f"design/decisions/{path.name}", decision(path), source)
    add("design/decisions/index.md", decision_index())
    add("reference/glossary.md", glossary())
    add("reference/requirements.md", requirements())
    add("design/c4.md", c4_page())
    for source, picture in PICTURES.items():
        if source.startswith("docs/"):
            files.append(File.generated(config, picture, abs_src_path=str(REPO / source)))
    # The settings page is published as it is, beside the wiki.
    files.append(File.generated(config, "settings/index.html", abs_src_path=str(REPO / "web/index.html")))
    return files


def on_page_context(context, page, config, nav):
    # Pages made from another file have no useful edit link of their own.
    page.edit_url = getattr(page.file, "edit_uri", None)
    if page.edit_url and not page.edit_url.startswith("http"):
        page.edit_url = GITHUB.replace("/blob/", "/edit/") + "wiki/docs/" + page.file.src_uri
    return context
