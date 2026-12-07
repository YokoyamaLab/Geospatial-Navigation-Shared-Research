# draw_environment — image 2D of a physical environment

Code: `scripts/visualization/draw_environment.py` · Tests: `tests/scripts/visualization/draw_environment_test.py`

## What it is

A quick look at a physical environment written by the script [Graph → physical environment](../GIS/graph_to_physical_environment.md):
it lists the JSON of `data/area/`, asks the number of one in the console, and draws it as a PNG image next to
it. Python with matplotlib, as the plots of ConflictualMAS.

```
pip install matplotlib
python scripts/visualization/draw_environment.py
Physical environment to draw (C:\Geospatial-Navigation-Shared-Research\data\area):
  1. basic_tokyo_station.json
Number: 1
image saved in C:\Geospatial-Navigation-Shared-Research\data\area\basic_tokyo_station.png
```

It finds `data/area/` from its own place in the repo: it runs from any folder.

```mermaid
flowchart LR
  A["data/area/<br/>*.json"] --> C["choose<br/>number typed"]
  C --> L["load<br/>nodes, edges, title, area"]
  L --> D["draw<br/>edge_style, node_style"]
  D --> P["PNG next to the JSON"]
```

## What the image shows

- **Edges** colored by road class (from the `highway` tag, or `railway`): motorway / trunk red, primary orange,
  secondary dark yellow, tertiary blue, residential grey, service light grey, footway green, railway purple,
  other light grey. Wide roads on top.
- **Nodes** of the edges as small black dots; parkings (blue) and bicycle parkings (green) apart.
- **Area** of the physical environment dashed (its header `area`); the title gives its name and its counts.
- North up; the scale of the longitude is corrected by the latitude, so the distances are true.

## Functions

| Function | Input | Output |
| --- | --- | --- |
| `edge_style` | tags of an edge (those of its way) | color, width, legend |
| `node_style` | tags of a node | color and legend of a node drawn apart, or `None` |
| `choose` | folder | the JSON whose number is typed, or `None` (no JSON, or not a number of the list) |
| `load` | path of a physical environment JSON | nodes `{id: (lat, lon, tags)}`, edges `[(source, target, tags)]`, title, area |
| `draw` | what `load` gives, image path | the PNG; stops if no node has a position |
| `main` | folder (`data/area` by default) | asks a JSON, draws it into `<same name>.png`; stops with code 2 if nothing is chosen |

## Rules to know

- **The physical environment needs `node_position: true`** in its query: without positions, there is nothing to draw.
- **The edge colors need the `highway` key** in `edge_tags` of the query (it is there in the basic query);
  without it, every edge is "other".
- The tests are not in CTest, so that building the C++ never needs Python:
  `python tests/scripts/visualization/draw_environment_test.py`.
- Needs Python 3.9 or later.
