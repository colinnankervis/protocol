# Future: designation-based expiry of remembered objects

Remembered cells retain the last-seen object until the cell is revisited.
On large maps this becomes noise for both rendering and pathfinding.

Planned rule (not in the ruleset6 cut):

- Each designation carries an expiry horizon (in sim ticks or wall generations).
- Deer / corpses / loose meat: short horizon.
- Halls, earthworks, terrain modifications: long horizon.
- Living agents: medium, or tied to an explicit “last confirmed” watermark.
- A background or periodic scan drops any remembered object whose watermark is older than its designation’s horizon.
- The scan is optional, rate-limited, and never touches live-window cells.
- Geometry and coordinate system are irrelevant; the test is purely (cell watermark, designation expiry).

The per-cell generation watermark already planned for ruleset6 supplies the recency data this rule will consume.
