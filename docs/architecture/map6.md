# MAP6

Immediate map cut. Fields below are additions to the current snapshot.
They do not exist yet.

## World and window

- World grows to 100×100.
- Every snapshot is a centered 9×9 (entity at local 4,4).
- Chunked with the existing PROTO_VIEW_MORE flag. A multi-chunk view
  keeps MORE set until the final frame.

## New snapshot header fields

- origin / offset (world coordinates of local 0,0)
- publisher tag (who produced this view)
- geometry id (which map layout)
- per-cell generation watermark

## Deltas

A delta still names base_world_version. It applies only inside the
geometry the receiver holds. A mismatch requests a full snapshot.

## Caches

Private on-disk caches are consumer-side. Not in this header.
Loaded at login when geometry matches. Flushed by a background thread
only when the server says flush=on.
