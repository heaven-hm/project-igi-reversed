"""Differential test for AIGraph_LoadRoutes (US retail VA 0x00509450).

Retail dereferences the GraphStream pointer argument, then calls
GraphStream_ReadBlob(stream, routes, capacity*capacity*8). The FileOps vtable
seeds make the stream read a no-op on both sides, so the route table and the
stream record stay byte-identical while the size and pointer chain are exercised.
"""
from __future__ import annotations

import struct

from tests.graphstream_stream_fixture import file_ops_memory, stream_record

GRAPH_SIZE = 0xC0
CAPACITY_OFFSET = 0x58
ROUTES_OFFSET = 0xB8


def _setup(capacity: int, route_seed: bytes):
    def setup(harness):
        graph = harness.alloc(bytes(GRAPH_SIZE))
        routes = harness.alloc(route_seed)
        harness.write(graph + CAPACITY_OFFSET, struct.pack("<i", capacity))
        harness.write(graph + ROUTES_OFFSET, struct.pack("<I", routes))
        stream = stream_record(harness)
        stream_slot = harness.alloc(struct.pack("<I", stream))
        return [graph, stream_slot]

    return setup


def test_AIGraph_LoadRoutes_empty_table(h) -> None:
    h.check("AIGraph_LoadRoutes", setup=_setup(0, b""), mem=file_ops_memory())


def test_AIGraph_LoadRoutes_loads_the_route_table(h) -> None:
    for capacity in (1, 2, 4):
        seed = bytes((index * 7) & 0xFF for index in range(capacity * capacity * 8))
        h.check("AIGraph_LoadRoutes", setup=_setup(capacity, seed), mem=file_ops_memory())
