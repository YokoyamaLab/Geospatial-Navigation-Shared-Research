"""Draws a physical environment of data/area, chosen by its number in the console, as a 2D image next to it.

    python scripts/visualization/draw_environment.py
      1. basic_tokyo_station.json
    Number: 1
    -> data/area/basic_tokyo_station.png

Details: explainations/scripts/visualization/draw_environment.md
Needs matplotlib: pip install matplotlib
"""

import json
import math
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
os.environ["MPLCONFIGDIR"] = str(ROOT / "build" / "matplotlib")  # its cache, inside the project
import matplotlib

matplotlib.use("Agg")  # writes the image without opening a window
import matplotlib.pyplot as plt
from matplotlib.collections import LineCollection
from matplotlib.lines import Line2D

AREA = ROOT / "data" / "area"  # the area folder of the repo

# Road classes, drawn from the thinnest to the widest: (highway values, color, width, legend).
ROADS = [
    ({"footway", "pedestrian", "steps", "path", "cycleway"}, "#27ae60", 0.5, "footway"),
    ({"service"}, "#bdc3c7", 0.5, "service"),
    ({"residential", "unclassified", "living_street"}, "#7f8c8d", 0.7, "residential"),
    ({"tertiary"}, "#2e86c1", 1.0, "tertiary"),
    ({"secondary"}, "#b7950b", 1.2, "secondary"),
    ({"primary"}, "#e67e22", 1.4, "primary"),
    ({"motorway", "trunk"}, "#c0392b", 1.8, "motorway / trunk"),
]
RAILWAY = ("#6c3483", 1.0, "railway")
OTHER = ("#95a5a6", 0.5, "other")
STYLES = [OTHER, RAILWAY] + [(color, width, legend) for _, color, width, legend in ROADS]  # drawing order

# Nodes drawn apart: (tag key, tag value) -> (color, legend).
MARKED_NODES = {
    ("amenity", "parking"): ("#2471a3", "parking"),
    ("amenity", "bicycle_parking"): ("#28b463", "bicycle parking"),
}


# Returns the real path of `path` (".." and links resolved); stops if it is outside the project.
def inside_project(path):
    real = Path(path).resolve()
    if not real.is_relative_to(ROOT):
        raise SystemExit(f"{path}: outside the project")
    return real


# Returns (color, width, legend) of an edge from its tags: its road class, railway, or other.
def edge_style(tags):
    if "railway" in tags:
        return RAILWAY
    highway = tags.get("highway", "").removesuffix("_link")
    for values, color, width, legend in ROADS:
        if highway in values:
            return color, width, legend
    return OTHER


# Returns (color, legend) of a node to draw apart, or None for a plain node.
def node_style(tags):
    for (key, value), style in MARKED_NODES.items():
        if tags.get(key) == value:
            return style
    return None


# Lists the .json files of `folder` (sorted by name), then asks the number of one in the console; returns its
# path, or None if there is none or the answer is not one of the numbers.
def choose(folder):
    inside_project(folder)
    files = sorted(Path(folder).glob("*.json"))
    if not files:
        print(f"No physical environment in {folder}")
        return None
    print(f"Physical environment to draw ({folder}):")
    for number, file in enumerate(files, start=1):
        print(f"  {number}. {file.name}")
    answer = input("Number: ").strip()
    if not answer.isdigit() or not 1 <= int(answer) <= len(files):
        print("Not a number of the list")
        return None
    return files[int(answer) - 1]


# Returns the content of a physical environment JSON: nodes {id: (lat, lon, tags)}, edges [(source, target, tags)],
# title <experiment>_<region>, area box (min_lat, min_lon, max_lat, max_lon).
def load(path):
    data = json.loads(inside_project(path).read_text(encoding="utf-8"))
    nodes = {n["id"]: (n["lat"], n["lon"], n["tags"]) for n in data["nodes"]}
    edges = [(e["source"], e["target"], e["tags"]) for e in data["edges"]]  # an edge carries the tags of its way
    area = data["area"]
    box = (area["min_lat"], area["min_lon"], area["max_lat"], area["max_lon"])
    return nodes, edges, f"{area['experiment']}_{area['region']}", box


# Draws the nodes and edges into the image `output`: edges colored by road class, the nodes of the edges as
# small dots, marked nodes apart, the area box dashed; north up, distances true at the center.
def draw(nodes, edges, title, box, output):
    if not nodes or all(lat == 0 and lon == 0 for lat, lon, _ in nodes.values()):
        raise SystemExit(f"{title}: no node position to draw (node_position false, or empty)")
    figure, axes = plt.subplots(figsize=(12, 12))
    lats = [lat for lat, _, _ in nodes.values()]
    axes.set_aspect(1 / math.cos(math.radians((min(lats) + max(lats)) / 2)))  # 1 degree of longitude is shorter

    by_style = {}
    for source, target, tags in edges:
        (lat_a, lon_a, _), (lat_b, lon_b, _) = nodes[source], nodes[target]
        by_style.setdefault(edge_style(tags), []).append([(lon_a, lat_a), (lon_b, lat_b)])
    drawn = sorted(by_style, key=STYLES.index)  # wide roads on top
    for color, width, legend in drawn:
        axes.add_collection(LineCollection(by_style[(color, width, legend)], colors=color, linewidths=width, zorder=1))

    on_edges = {key for source, target, _ in edges for key in (source, target)}
    plain = [(nodes[key][1], nodes[key][0]) for key in on_edges if node_style(nodes[key][2]) is None]
    if plain:
        axes.scatter(*zip(*plain), s=1.5, color="black", linewidths=0, zorder=2)
    legend = [Line2D([], [], color=color, linewidth=width * 2, label=label) for color, width, label in reversed(drawn)]
    for color, label in MARKED_NODES.values():
        marked = [(lon, lat) for lat, lon, tags in nodes.values() if node_style(tags) == (color, label)]
        if marked:
            axes.scatter(*zip(*marked), s=30, color=color, edgecolors="white", linewidths=0.8, zorder=3)
            legend.append(Line2D([], [], marker="o", linestyle="", color=color, markersize=7, label=label))

    min_lat, min_lon, max_lat, max_lon = box
    axes.plot([min_lon, max_lon, max_lon, min_lon, min_lon], [min_lat, min_lat, max_lat, max_lat, min_lat],
              color="#555555", linestyle="--", linewidth=0.8, zorder=0)
    axes.autoscale()
    axes.set_title(f"{title}: {len(nodes)} nodes, {len(edges)} edges")
    axes.set_xlabel("longitude")
    axes.set_ylabel("latitude")
    axes.legend(handles=legend, loc="upper left", bbox_to_anchor=(1.01, 1), fontsize=8, frameon=False)
    figure.savefig(inside_project(output), dpi=200, bbox_inches="tight", facecolor="white")
    plt.close(figure)


# Asks a physical environment of `folder` (data/area by default) and draws it into <same name>.png.
def main(folder=AREA):
    chosen = choose(folder)
    if chosen is None:
        raise SystemExit(2)
    output = chosen.with_suffix(".png")
    draw(*load(chosen), output)
    print(f"image saved in {output}")


if __name__ == "__main__":
    main()
