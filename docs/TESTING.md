# HOSPITAL-PS2 tests

The CI workflow runs portable checks before the PlayStation 2 SDK build.

Run locally on a host with GCC and Python 3:

```sh
make test
```

- `tests/test_map.c` compiles the production `src/map.c` and tests room anchors,
  large-room geometry, room counts, service/floor queries, direction helpers,
  door traversal, and out-of-bounds floor queries.
- `tests/test_construction.c` exercises the production room-edit validator and verifies invalid edits are rolled back.
- `tests/test_contracts.py` checks production source contracts for FIFO ticket
  ordering, simulation tick order and pause/outage gates, legacy save migration
  branches v1-v16, and binary layout assertions.

The source-contract checks are regression guards, not full simulation unit tests.
A full memory-card fixture test for each historical save binary and an emulator
playthrough are still required before claiming complete runtime compatibility.
