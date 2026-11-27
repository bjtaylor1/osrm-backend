# Short high-speed crossings in the paved bicycle profile

`profiles/bicycle_paved.lua` marks otherwise routable ways with parsed `maxspeed`
above 110 km/h as extraction candidates. After coordinates, directions and
segment lengths are resolved, `osrm-extract` retains shortest directed candidate
paths **strictly shorter than 50 metres** between distinct nodes connected to
ordinary routable roads. The entry must have an incoming ordinary-road direction;
the exit must have an outgoing one. Length is accumulated across shape nodes and
OSM way boundaries. Only qualifying sections and directions survive; the rest of
a long OSM way is removed before parallel-edge selection and graph compression.
Dead-end spurs and paths returning to their entry node are not retained.

`bicycle=unsuitable` is excluded independently, including on roundabouts and
surface-whitelisted ways. Other access, surface and direction decisions still
come from the profile. Existing high-speed roundabout and explicit way-whitelist
exceptions remain. The speed check continues to use the profile's existing
`maxspeed` parsing; this change does not add directional or implicit speed-limit
interpretation. No refuge, road classification or dual-carriageway test is used.

Qualifying connections can join together, so 50 metres is a limit on each accepted
connection, not a guaranteed maximum high-speed distance in an entire route.
The filter does not evaluate turn restrictions while identifying candidates;
subsequent extraction applies restrictions if enabled by the profile. This
profile currently has `use_turn_restrictions = false`.

## Inspect a small extract

Build the updated `osrm-extract` and use it with the updated profile:

```sh
build/osrm-extract -p profiles/bicycle_paved.lua small-slice.osm.pbf 2>&1 | tee crossing-extract.log
rg '\[short-crossing\]' crossing-extract.log
```

The slice must contain the full candidate crossing and its ordinary-road
connections. Each accepted directed segment is logged at INFO level, deliberately
visible in release builds without enabling compile-time debug logging:

```text
[short-crossing] accepted way_id=123456 from_osm_node=111 to_osm_node=222 segment_distance=12.4m (path < 50m)
[short-crossing] retained 1 of 15 candidate directed segments (limit < 50m)
```

IDs in this example are illustrative. A path with multiple segments produces
multiple lines; a two-way connection can produce one line per direction. The
reported segment distance is not the total connection length. If there were no
candidate annotations, no crossing summary is emitted.

No routing-file format or contractor/query changes are required. Extraction
creates the node-based graph and then the edge-based graph of allowed movements.
Contraction adds shortcuts to that graph to accelerate queries. Regenerate the
data with extraction and then run the usual downstream preprocessing:

- CH: `osrm-extract`, then `osrm-contract`.
- MLD: `osrm-extract`, then `osrm-partition` and `osrm-customize`.

The filter's focused tests are in
`unit_tests/extractor/short_crossing_filter.cpp`, included in the `extractor-tests`
target through the existing CMake source glob.
