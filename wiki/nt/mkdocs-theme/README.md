# Neutralino theme for MkDocs

A theme of its own, not a restyled Material: the Neutralino header, menu, colours, Appearance button and About, with search, light and dark, and phone layouts. It loads nothing from the internet.

## Install

```bash
pip install "neutralino-mkdocs @ git+https://github.com/markbac/neutralino-ui#subdirectory=dist/mkdocs-theme"
```

You need access to that repository. To keep a copy inside your own project instead, run `python tools/sync.py add <your docs project> --set mkdocs-theme` in the kit, then `pip install ./nt/mkdocs-theme` in the project.

## Use

```yaml
site_name: My project
site_description: One sentence. About shows it.
repo_url: https://github.com/me/my-project     # optional
theme:
  name: neutralino
  logo: assets/logo.svg    # optional. Without it, the first letter of the name
  version: 1.2.0           # optional. About shows it
  scheme: seafoam          # optional: blue, lavender, seafoam or chalk (the default)
plugins:
  - search
  - neutralino-diagrams
markdown_extensions:
  - admonition
  - attr_list
  - md_in_html
  - toc: {permalink: "#"}
  - pymdownx.details
  - pymdownx.highlight
  - pymdownx.superfences
  - pymdownx.tabbed: {alternate_style: true}
```

Sections of the navigation become headings in the menu. A section inside a section folds.

| At the top of a page | Does |
|---|---|
| `layout: home` | No frame round the text and no "On this page". For a front page, with `nt-docs-hero` and `nt-docs-cards` |
| `layout: wide` | The text uses the full width. For pages of large drawings |
| `hide_toc: true` | No "On this page" |

`templates/docs-site/` in the kit is a small site that shows everything.

## Diagrams

The `neutralino-diagrams` plugin draws every `mermaid` and `dot` block while the site is built. They become SVG in the kit's colours, follow light and dark, and can be enlarged. Give one a caption with `title`:

````markdown
```mermaid title="How a reading travels"
flowchart LR
  sensor --> hub --> phone
```
````

- **The build stops if a diagram cannot be drawn**, and names the page. This includes diagram languages it does not know, such as PlantUML, so no diagram is left on a page as code.
- It needs [Graphviz](https://graphviz.org) for `dot`, and Mermaid CLI (`npm install -g @mermaid-js/mermaid-cli`) with Chrome or Edge for `mermaid`.
- Drawn diagrams are kept in `.cache/diagrams`. Add `.cache/` to `.gitignore`.

| Option | Default | Meaning |
|---|---|---|
| `colours` | none | Colours in `dot` sources and the kit colour that replaces each, such as `"#85bbf0": accent-border` |
| `browser` | Chrome or Edge, if found | The browser that Mermaid CLI uses |
| `mmdc`, `dot` | `mmdc`, `dot` | Where the programs are |
| `cache_dir` | `.cache/diagrams` | Where drawn diagrams are kept |

## Limits

- Search needs the site to be served. It does not work on pages opened straight from a folder.
- It works with MkDocs 1.6. Material's own extras, such as its icons and blog, are not part of it.
