# choose_file — a query chosen by its number in the console

Code: `scripts/choose_file.hpp/.cpp` · Tests: `tests/scripts/choose_file_unit_test.cpp`

## What it is

`choose_file(folder, title, in, out)` lists the `.json` files of a folder, sorted by name and numbered from 1,
then reads the number typed. `main` uses it to ask the query of each script:

```
main processing osm-to-graph
OSM -> Graph query (C:/Geospatial-Navigation-Shared-Research/data/query/osmtograph):
  1. geospatial_region_basic.json
  2. kanto_west.json
Number: 2
```

| Script | Folder of its queries |
| --- | --- |
| `main processing osm-to-graph` | `data/query/osmtograph/` |
| `main processing graph-to-pe` | `data/query/graphtope/`, then `data/query/osmtograph/` (the query that made the tiles: it gives their size) |

To add a query: put its JSON in the folder; it is in the list at the next run.

## Function

| Input | Output |
| --- | --- |
| folder, title, what is typed (`in`), where to print (`out`) | the path of the file chosen; an empty path if the folder has no `.json`, or if the answer is not one of the numbers (then `main` stops with code 2) |

`in` and `out` are `std::cin` and `std::cout` in `main`, and texts in the tests.

## Rules to know

- Only the `.json` files are listed: an image or a note in the folder is left out.
- One try: a wrong answer stops the script (run it again).
