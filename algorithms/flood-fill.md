# Flood-fill navigation

[Project home](../README.md) · [Motion control](motion-control.md) · [Wall detection](wall-detection.md)

Source: [`Micromouse.ino`](../firmware/Micromouse/Micromouse.ino), `mazeReset`, `setWall`, `floodFill`, `bestMove`, `moveCell`, `exploreStep`.

## Representation

The archived implementation uses a 16 × 16 grid, 180 mm cell pitch, start (0,0), and four goal cells (7,7), (8,7), (7,8), (8,8). Coordinates increase east and south. Heading 0/1/2/3 denotes north/east/south/west. `walls[y][x]` stores N/E/S/W as bits 1/2/4/8; `setWall` also sets the opposite bit in the adjacent cell. Outer boundaries are initialized as walls. Unknown edges are initially treated as open.

## Breadth-first search

```mermaid
flowchart TD
 A[Reset distance map to 255] --> B[Enqueue four goals with distance zero]
 B --> C{Queue empty?}
 C -- No --> D[Pop cell and inspect four neighbors]
 D --> E[Enqueue unvisited neighbors across open edges]
 E --> C
 C -- Yes --> F[Choose lowest-distance accessible neighbor]
 F --> G[Turn and scan while moving]
 G --> H[Update wall map and position]
 H --> I{Goal reached?}
 I -- No --> A
 I -- Yes --> J[Stop]
```

Each discovered neighbor receives its parent's distance plus one. BFS computes minimum cell count on the current assumed graph, not minimum travel time. `bestMove` breaks ties in forward, right, left, back order. The planner recomputes before each exploration step.

Example: in an empty grid, a goal at (2,2) has distance zero; (2,1) has distance one and (1,1) has distance two. Adding a wall can increase the distance after recomputation. This is an illustrative example, not a recorded run.

## Resource use

Two 256-byte maps and a 256-entry queue of two-byte cells use 1024 bytes of array payload. BFS time and space are O(V+E) and O(V) respectively for V cells and E adjacency edges.

## Archived limitations

- Unknown and confirmed-open edges are not distinguished; wall bits are only added.
- The byte value 255 is reserved for unvisited; a path of length 255 cannot be represented distinctly. A wider distance type is recommended.
- `moveCell` updates heading after a turn even if it timed out; a forward timeout can also be treated as successful motion.
- `speedRunStep` exists but the archived command interface does not activate it; return-to-start is not implemented in the shown state dispatch. No optimized speed run is claimed.
- Successful maze solving is developer-reported for the final prototype; exact firmware revision is unverified.
