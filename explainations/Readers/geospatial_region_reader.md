# geospatial_region_reader — query of the script OSM → Graph

Code: `src/Readers/geospatial_region_reader.hpp/.cpp` · Tests: `tests/Readers/geospatial_region_reader_unit_test.cpp`

## What it is

Reads the geospatial region query (in `data/query/`) of the script [OSM → Graph](../scripts/GIS/osm_to_graph.md):
which `.pbf` of `data/OSM/` to translate, the box whose nodes are kept, and the size of the tiles of
`data/regions/`. Inherits from [GenericReader](generic_reader.md).

## JSON

`data/query/geospatial_region_basic.json`:

```json
{
  "script": "geospatial_region",
  "version": 1,
  "osm_file": "kanto-261203.osm.pbf",
  "min_lat": 35.672,
  "min_lon": 139.757,
  "max_lat": 35.692,
  "max_lon": 139.777,
  "tile_lat_minutes": 40,
  "tile_lon_minutes": 60
}
```

| Key | Type | Rule |
| --- | --- | --- |
| `osm_file` | text | a file of `data/OSM/`, not empty |
| `min_lat`, `max_lat` | number in [-90, 90], min < max | box translated: only the nodes inside it are kept |
| `min_lon`, `max_lon` | number in [-180, 180], min < max | |
| `tile_lat_minutes` | number | tile height, from 0.5 to 10800 (180°) |
| `tile_lon_minutes` | number | tile width, from 0.5 to 21600 (360°) |

- The box above is about 2 km around Tokyo Station. The whole Earth (`-90, -180, 90, 180`) translates the
  whole file, but saving needs about 4 KB of memory per node: the whole Kanto (about 50 million nodes)
  does not fit in a PC.
- 40 × 60 minutes is the JIS 1st mesh (about 80 km): Tokyo's 23 wards fit in one tile (mesh 5339).
- A tile written with a box holds only what was inside the box; a later run replaces the tiles it writes.

## Not in the JSON

- **Where to read and write**: always `data/OSM/` and `data/regions/`.
- **Tile names**: computed from the tile size, so a name always means the same rectangle
  (rule in [region_saver.md](../Savers/region_saver.md)): with 40 x 60, Tokyo is `40x60/53_139.json`.

## Output

`GeospatialRegionReader(file).read()` returns a `GeospatialRegionSettings` (same fields), in memory.
The [OSM translator](../GIS/osm_translator.md) takes the file and the box; the
[region saver](../Savers/region_saver.md), the [region loader](../Loaders/region_loader.md) and the
[physical environment loader](../Loaders/physical_environment_loader.md) take the tile size, so the tiles are
written and read with the same size.
