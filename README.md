# db-internals

Building core database and distributed storage infrastructure from first principles in **C++20**.

## Curriculum

1. [`modules/01-wal`](modules/01-wal/README.md) — Write-Ahead Logging & Crash Recovery *(in progress)*
2. `02-lsm-kv` — Storage Engine Internals (LSM-Tree)
3. `03-btree-mvcc` — B+Tree, Buffer Pool & MVCC
4. `04-sharded-kv` — Replication & Partitioning
5. `05-raft` — Consensus & Replicated State Machines (Raft)
6. `06-dist-tx` — Distributed Transactions & Coordination
7. `07-distributed-log` — Partitioned Commit Log & Messaging
8. `08-distributed-cache` — High-Throughput Caching & Tail Latency
9. `09-gossip-membership` — Failure Detection & Cluster Membership
10. `10-rate-limiter-scheduler` — Distributed Rate Limiting & Task Scheduling

## Active Module: `01-wal` Record Format

![WAL Record Format](modules/01-wal/docs/wal-record-format.png)
