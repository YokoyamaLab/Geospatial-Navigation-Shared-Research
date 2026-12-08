"""Tests of scripts/visualization/draw_environment.py: one test per function.

    python tests/scripts/visualization/draw_environment_test.py
"""

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "scripts" / "visualization"))
import draw_environment as draw  # noqa: E402

tempfile.tempdir = str(draw.ROOT / "build")  # the test files stay inside the project

# Physical environment of the tests: a primary road 1 <-> 2, a footway 2 -> 3, a parking (node 3).
ENVIRONMENT = {
    "area": {"experiment": "basic", "region": "test", "min_lat": 35.67, "min_lon": 139.75, "max_lat": 35.69, "max_lon": 139.78},
    "nodes": [{"id": 1, "lat": 35.68, "lon": 139.76, "osm_id": 101, "tags": {}, "relations": []},
              {"id": 2, "lat": 35.681, "lon": 139.761, "osm_id": 102, "tags": {}, "relations": []},
              {"id": 3, "lat": 35.682, "lon": 139.762, "osm_id": 103, "tags": {"amenity": "parking"}, "relations": []}],
    "edges": [{"id": 10, "source": 1, "target": 2, "length_m": 140.0, "osm_way_id": 900, "tags": {"highway": "primary"}, "relations": []},
              {"id": 11, "source": 2, "target": 1, "length_m": 140.0, "osm_way_id": 900, "tags": {"highway": "primary"}, "relations": []},
              {"id": 12, "source": 2, "target": 3, "length_m": 140.0, "osm_way_id": 901, "tags": {"highway": "footway"}, "relations": []}],
}


# Writes `content` as JSON into `folder`/`name` and returns its path.
def write(folder, name, content):
    path = Path(folder) / name
    path.write_text(json.dumps(content), encoding="utf-8")
    return path


class DrawEnvironmentTest(unittest.TestCase):
    # inside_project(): gives the real path inside the project, refuses the others; so do choose, load and draw.
    def test_inside_project(self):
        self.assertEqual(draw.inside_project(draw.ROOT / "data" / ".." / "main.cpp"), draw.ROOT / "main.cpp")
        outside = draw.ROOT / ".." / "outside.json"
        for path in (outside, draw.ROOT.parent, str(draw.ROOT) + "-other"):
            with self.assertRaises(SystemExit):
                draw.inside_project(path)
        for call in (lambda: draw.choose(draw.ROOT.parent), lambda: draw.load(outside),
                     lambda: draw.draw({1: (1.0, 1.0, {})}, [], "t", (0, 0, 2, 2), outside.with_suffix(".png"))):
            with self.assertRaisesRegex(SystemExit, "outside the project"):
                call()
        self.assertFalse(outside.with_suffix(".png").exists())

    # edge_style(): railway first, highway values by class ("_link" as its road), other for the rest.
    def test_edge_style(self):
        self.assertEqual(draw.edge_style({"railway": "rail", "highway": "primary"}), draw.RAILWAY)
        self.assertEqual(draw.edge_style({"highway": "primary"})[2], "primary")
        self.assertEqual(draw.edge_style({"highway": "primary_link"})[2], "primary")
        self.assertEqual(draw.edge_style({"highway": "trunk"})[2], "motorway / trunk")
        self.assertEqual(draw.edge_style({"highway": "steps"})[2], "footway")
        self.assertEqual(draw.edge_style({"highway": "bus_guideway"}), draw.OTHER)
        self.assertEqual(draw.edge_style({}), draw.OTHER)

    # node_style(): parkings and bicycle parkings apart, None for the other nodes.
    def test_node_style(self):
        self.assertEqual(draw.node_style({"amenity": "parking"})[1], "parking")
        self.assertEqual(draw.node_style({"amenity": "bicycle_parking"})[1], "bicycle parking")
        self.assertIsNone(draw.node_style({"amenity": "cafe"}))
        self.assertIsNone(draw.node_style({}))

    # choose(): lists the .json files sorted by name, numbered from 1, and returns the one typed; refuses 0, a number
    # past the list, a word, nothing typed; says so when the folder holds no .json.
    def test_choose(self):
        with tempfile.TemporaryDirectory() as folder:
            for name in ("b.json", "a.json", "a.png"):
                (Path(folder) / name).write_text("{}")
            with mock.patch("builtins.input", return_value="2"), mock.patch("builtins.print") as printed:
                self.assertEqual(draw.choose(folder), Path(folder) / "b.json")
            lines = [call.args[0] for call in printed.call_args_list]
            self.assertEqual(lines[1:], ["  1. a.json", "  2. b.json"])
            for typed in ("0", "3", "x", "", "-1"):
                with mock.patch("builtins.input", return_value=typed), mock.patch("builtins.print"):
                    self.assertIsNone(draw.choose(folder))
        with tempfile.TemporaryDirectory() as empty, mock.patch("builtins.print") as printed:
            self.assertIsNone(draw.choose(empty))
            self.assertTrue(printed.call_args.args[0].startswith("No physical environment"))

    # load(): a physical environment gives its ids, its edges with their tags, its name and its area.
    def test_load(self):
        with tempfile.TemporaryDirectory() as folder:
            nodes, edges, title, box = draw.load(write(folder, "basic_test.json", ENVIRONMENT))
        self.assertEqual(nodes[3], (35.682, 139.762, {"amenity": "parking"}))
        self.assertEqual(len(edges), 3)
        self.assertEqual(edges[2], (2, 3, {"highway": "footway"}))
        self.assertEqual(title, "basic_test")
        self.assertEqual(box, (35.67, 139.75, 35.69, 139.78))

    # draw(): writes a PNG image; refuses an environment whose nodes have no position.
    def test_draw(self):
        with tempfile.TemporaryDirectory() as folder:
            with tempfile.TemporaryDirectory() as data:
                loaded = draw.load(write(data, "basic_test.json", ENVIRONMENT))
            image = Path(folder) / "basic_test.png"
            draw.draw(*loaded, image)
            self.assertTrue(image.read_bytes().startswith(b"\x89PNG"))
            no_position = {1: (0.0, 0.0, {}), 2: (0.0, 0.0, {})}
            with self.assertRaises(SystemExit):
                draw.draw(no_position, [(1, 2, {})], "no_position", loaded[3], Path(folder) / "no_position.png")

    # main(): draws the physical environment chosen next to its JSON; stops when nothing is chosen.
    def test_main(self):
        with tempfile.TemporaryDirectory() as folder:
            write(folder, "basic_test.json", ENVIRONMENT)
            with mock.patch("builtins.input", return_value="1"), mock.patch("builtins.print"):
                draw.main(folder)
            self.assertTrue((Path(folder) / "basic_test.png").exists())
            with mock.patch("builtins.input", return_value="9"), mock.patch("builtins.print"):
                with self.assertRaises(SystemExit):
                    draw.main(folder)


if __name__ == "__main__":
    unittest.main()
