# Readers-Writers Problem (CSE 210: Operating Systems)

A C++20 multithreaded simulation of the classic **Readers-Writers problem**.
Many reader threads and writer threads share one piece of data. The program shows,
live, who is reading, who is writing, who is waiting, and how many readers are inside.

## Which policy is implemented?

The **default policy is READERS-PREFERENCE** (the *first readers-writers problem*).
Two more policies can be selected with `-p`:

| `-p` | Policy | Who can starve |
|---|---|---|
| `reader` (default) | Readers-preference: a new reader enters right away if other readers are already reading | **Writers** |
| `writer` | Writers-preference: once a writer is waiting, new readers must wait | **Readers** |
| `fair` | Fair / FIFO: everyone passes one queue in arrival order | Nobody |
| `none` | No synchronization at all (only to show the race condition) | n/a, data gets corrupted |

## Synchronization used

| Object | Type | Purpose |
|---|---|---|
| `read_count` | `int` | number of readers currently inside |
| `rc_mutex` | `std::mutex` | protects `read_count` (mutual exclusion) |
| `rw_sem` | `std::binary_semaphore` (initial 1) | writer exclusivity; held by one writer **or** by the whole group of readers |
| `write_count`, `wc_mutex`, `read_try` | int, mutex, semaphore | writers-preference only |
| `service_queue` | `std::binary_semaphore` | fair policy only (turnstile) |

Reader (readers-preference):
```
lock(rc_mutex); read_count++; if (read_count == 1) wait(rw_sem); unlock(rc_mutex);
    ... READ ...
lock(rc_mutex); read_count--; if (read_count == 0) signal(rw_sem); unlock(rc_mutex);
```
Writer:
```
wait(rw_sem);   ... WRITE ...   signal(rw_sem);
```

## Requirements checklist

| Requirement | Where |
|---|---|
| Multiple reader and writer threads | `main()`, `-r` and `-w` options |
| Reader counter protected by a mutex | `read_count` + `rc_mutex`, `first_reader_lock()` / `last_reader_unlock()` |
| Semaphore for writer exclusivity | `rw_sem` |
| Multiple readers read simultaneously | live `Reading(n)` column; summary "Max readers reading at the same time" |
| Only one writer at a time, no reading while writing | `Writing:` column never shows two writers or readers + writer; summary "violations: 0" |
| Display access status and reader count | every output line |
| Starvation and its solution | `make starve` (writers starve) then `make fair` (solved); `make writer` (readers starve) |
| Race condition without sync | `make race` |

## Build and run

Needs `g++` 10 or newer (C++20) on Linux, macOS, or WSL.

```bash
make            # build ./rw
make run        # normal run, readers-preference (3 readers, 2 writers)
make starve     # 6 readers keep reading -> writers STARVE
make fair       # same load with the fair policy -> no starvation
make writer     # writers-preference with 4 writers -> readers starve
make race       # no synchronization -> violations, dirty reads, lost updates
./rw -h         # all options
```

Options: `-p reader|writer|fair|none`, `-r <readers>`, `-w <writers>`, `-t <seconds>`,
`-s <seed>` (repeatable runs), `-q` (hide "wants to ..." lines), `-n` (no colors).

## Reading the output

```
[  0.36s] R5  START reading value=0 (waited 0.00s) | Reading(6): R1 R2 R3 R4 R5 R6 | Writing: - | Waiting: W1
```
time, thread, event | readers inside now (the reader count) | writer inside now | threads waiting.

At the end a summary prints each thread's completed operations, average and maximum
waiting time (`STARVATION` is flagged when a thread waited more than half the run),
and correctness checks: mutual-exclusion violations, dirty (half-written) reads and
lost updates. Sample runs are in `sample_output/`.

## Files

- `Reader_Writer.cpp` – the program
- `Makefile` – build and demo targets
- `sample_output/` – recorded runs of every demo
- `explanation_bn.md` – full explanation in Bengali (concepts, line-by-line walkthrough, viva tips)
