---
layout: home
---

<div class="nt-docs-hero" markdown>
<div markdown>

# Know when someone is really there

A small sensor you build yourself. Its radar notices breathing, so the lights are designed to stay on when you sit still. It also measures temperature and humidity.
{ .nt-docs-lead }

[Choose a build](build/index.md){ .nt-btn .nt-btn-primary } [Open the settings page](settings/index.html){ .nt-btn }
{ .nt-docs-buttons }

</div>
![Two grey cases, one small and one large, each on a weighted foot](images/enclosures.png){ .nt-docs-plain }
</div>

!!! warning "This is a design, not a finished product"
    The firmware compiles and its logic passes its tests on a PC. No board has been made, no case has been printed, and nothing has run on real hardware. Do not order a board until the [breadboard checks](build/breadboard.md) pass.

<div class="facts">
<div><strong>24 GHz radar</strong><span>Moving and still people, with distance</span></div>
<div><strong>Matter or Wi-Fi</strong><span>Matter over Thread, or a web page and API</span></div>
<div><strong>One USB cable</strong><span>5 V, no battery and no mains wiring</span></div>
<div><strong>One board, two cases</strong><span>Add only the modules a room needs</span></div>
</div>

## How it works

```mermaid title="From a person to a light"
flowchart LR
  person(["Someone sits down"]) --> radar["Radar<br/>present? how far?"]
  radar --> unit["Sensor<br/>waits, then decides"]
  air["Room air"] --> unit
  unit -->|"Matter or Wi-Fi"| ha["Home Assistant<br/>your light rules"]
  ha --> room["Room lights"]
  ha --> mirror["Mirror light"]
```

The sensor reports what it sees. Home Assistant decides what to do about it. A second signal, *close*, turns on when someone stays within a distance you set, such as in the seat at a mirror.

## Find your way

<div class="nt-docs-cards">
<a class="nt-docs-card" href="build/"><strong>Build one</strong><span>Which case and modules, what to buy, the board and the print files.</span></a>
<a class="nt-docs-card" href="setup/"><strong>Set it up</strong><span>Load the firmware, then join Thread or Wi-Fi.</span></a>
<a class="nt-docs-card" href="use/"><strong>Use it</strong><span>Where it should stand, what the button does, and light rules.</span></a>
<a class="nt-docs-card" href="use/problems/"><strong>Fix a problem</strong><span>Lights that go off too soon, or stay on in an empty room.</span></a>
<a class="nt-docs-card" href="reference/"><strong>Look something up</strong><span>Every setting, command, API request and message.</span></a>
<a class="nt-docs-card" href="design/"><strong>See how it is designed</strong><span>Drawings, the C4 model and the reasons behind each choice.</span></a>
</div>
