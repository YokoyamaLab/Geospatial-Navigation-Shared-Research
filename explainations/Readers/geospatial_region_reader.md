# geospatial_region_reader — settings of the geospatial region script

Code: `src/Readers/geospatial_region_reader.hpp/.cpp` · Tests: `tests/Readers/geospatial_region_reader/geospatial_region_reader_unit_test.cpp`

## What it is

Reads the settings of the geospatial region script, which cuts the `.pbf` files of `data/OSM/` into
the tiles of `data/regions/` (the script is not written yet). Inherits from
[GenericReader](generic_reader.md).

## JSON

```json
{
  "script": "geospatial_region",
  "version": 1,
  "tile_lat_minutes": 40,
  "tile_lon_minutes": 60
}
```

| Key | Type | Rule |
| --- | --- | --- |
| `tile_lat_minutes` | number | tile height, from 0.5 to 10800 (180°) |
| `tile_lon_minutes` | number | tile width, from 0.5 to 21600 (360°) |

40 × 60 minutes is the JIS 1st mesh (about 80 km): Tokyo's 23 wards fit in one tile (mesh 5339).

## Not in the JSON

- **Which `.pbf` to use**: the script finds it. The header of a `.pbf` gives its bounding box and
  its date without reading the data, so each file costs O(1) whatever its size.
- **Where to write**: always `data/regions/`.
- **Tile names**: computed from the tile size, so a name always means the same rectangle
  (rule in [region_saver.md](../Savers/region_saver.md)): with 40 x 60, Tokyo is `40x60/53_139.json`.

## Output

`GeospatialRegionReader(file).read()` returns a `GeospatialRegionSettings` (same fields), in memory.
The [region saver](../Savers/region_saver.md) and the [region loader](../Loaders/region_loader.md)
take it, so the tiles are written and read with the same size.
