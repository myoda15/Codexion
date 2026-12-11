*This project has been created as part of the 42 curriculum by mande-so.*

# Codexion

## Description

Codexion is a concurrency simulation in C, built on the classic *dining
philosophers* problem. `number_of_coders` **coders** sit around a round table.
Between every two coders there is one **USB dongle** (so there are as many
dongles as coders). To **compile**, a coder needs both the dongle on its left
and the one on its right. Each coder is a POSIX thread that repeats:

1. take its 2 dongles → `has taken a dongle` (×2) and `is compiling`
2. compile for `time_to_compile` ms, then put the dongles back
3. `is debugging` for `time_to_debug` ms
4. `is refactoring` for `time_to_refactor` ms, then go back to 1

Rules that make it harder than the original problem:

- **Cooldown**: a released dongle cannot be taken again before
  `dongle_cooldown` ms.
- **Fair arbitration**: when both neighbours want the same dongle, the dongle
  serves them in the order given by the `scheduler`: `fifo` (first request
  first) or `edf` (*Earliest Deadline First*: the coder that will burn out first
  is served first, deadline = `last_compile_start + time_to_burnout`).
- **Burnout**: a coder that does not *start* compiling within
  `time_to_burnout` ms since the start of its last compile (or since the
  beginning) burns out. A separate **monitor** thread detects it and prints
  `burned out` (within 10 ms, in practice within 1 ms).

The simulation stops when a coder burns out, or when every coder has compiled
at least `number_of_compiles_required` times.

## Instructions

Compile (the binary is `codexion`):

```sh
make          # also: make clean, make fclean, make re
```

Run (all 8 arguments are mandatory, times are in milliseconds):

```sh
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

- every number must be a non-negative integer (≤ INT_MAX), and there must be
  at least 1 coder;
- `scheduler` must be exactly `fifo` or `edf`;
- invalid input prints `Error: ...` and the usage on stderr and returns 1.

Output format: `timestamp_in_ms coder_id action`, for example:

```
0 1 has taken a dongle
0 1 has taken a dongle
0 1 is compiling
200 1 is debugging
400 1 is refactoring
```

Examples (results measured on our machine):

| Command | Result |
|---|---|
| `./codexion 1 800 200 200 200 10 0 fifo` | 1 coder has only 1 dongle → `800 1 burned out` |
| `./codexion 5 2000 200 200 200 10 0 fifo` | no burnout, stops after 10 compiles each |
| `./codexion 5 2000 200 200 200 7 0 edf` | no burnout, stops after 7 compiles each |
| `./codexion 5 500 200 200 200 10 0 fifo` | infeasible (cycle 600 > 500) → `500 1 burned out` |
| `./codexion 5 3000 200 200 200 10 400 fifo` | no burnout, cooldown respected |
| `./codexion 4 410 200 100 100 10 0 edf` | very tight but feasible → no burnout |

About `./codexion 5 3000 200 200 200 10 800 fifo|edf`: with an 800 ms cooldown
a dongle can only be used once every 1000 ms (200 compile + 800 cooldown).
At 0 ms two coders start compiling (for example 1 and 3: their dongles are
free and requested, and 2 is the maximum with 5 coders). After that, all 5
coders must start a compile in [1000, 3000[ (1 and 3 again, the 3 others for
the first time). A dongle used at time t is unavailable until t + 1000, so it
can serve at most one compile in [1000, 2000[ and one in [2000, 3000[: two
neighbours (who share a dongle) always need different halves, which is
impossible around a table of 5 (an odd number). So a burnout at 3000 ms is the
expected result, with `fifo` and with `edf` (with `time_to_burnout` 3100 the
same run finishes without burnout, the longest wait being exactly 3000 ms).

About `fifo` vs `edf` on these benchmarks: every coder has the same times, so
the coder whose request arrived first is also the one whose last compile
started first, i.e. the one with the earliest deadline. That is why, with these
parameters, `edf` serves the waiting coders in the same order as `fifo` (equal
deadlines are broken by arrival order). The two policies only differ when the
arrival order and the deadline order disagree. In the code, the only
difference is the key of the queue (`add_request()` in `src/scheduler.c`).

To check for data races, compile with ThreadSanitizer, or use valgrind on Linux:

```sh
make re CFLAGS="-Wall -Wextra -Werror -pthread -g -fsanitize=thread"
valgrind --tool=helgrind ./codexion 5 2000 200 200 200 3 0 fifo
valgrind --tool=drd ./codexion 5 2000 200 200 200 3 0 edf
```

## Resources

- POSIX threads manual pages: `pthread_create`, `pthread_join`,
  `pthread_mutex_lock`, `pthread_cond_wait`, `pthread_cond_timedwait`,
  `pthread_cond_broadcast`, `gettimeofday`, `usleep`.
- E. W. Dijkstra, *Hierarchical ordering of sequential processes* (1971) — the
  dining philosophers problem.
- E. G. Coffman, M. J. Elphick, A. Shoshani, *System Deadlocks* (1971) — the
  four necessary conditions for a deadlock.
- C. L. Liu, J. W. Layland, *Scheduling Algorithms for Multiprogramming in a
  Hard-Real-Time Environment* (1973) — Earliest Deadline First.
- R. & A. Arpaci-Dusseau, *Operating Systems: Three Easy Pieces*, chapters on
  locks, condition variables and concurrency bugs (free online).
- Cormen et al., *Introduction to Algorithms*, chapter 6 — binary heaps and
  priority queues.

**How AI was used.** An AI assistant (Claude) was used as a support tool:
to explain and discuss concurrency concepts (Coffman conditions, starvation,
lost wake-ups, condition variables), to compare different arbitration rules
experimentally, to review the code looking for data races and norm issues,
to write the scripts that check the logs automatically (format, two dongles
before each compile, no duplicated dongle, cooldown, burnout timing), and to
help write this README. Every part of the code was reviewed, tested (including
ThreadSanitizer, AddressSanitizer and leak checks) and understood before
submission.

## Blocking cases handled

- **Deadlock (Coffman's conditions).** A deadlock needs four conditions at the
  same time: mutual exclusion, hold and wait, no preemption and circular wait.
  Here a coder **never holds one dongle while waiting for the other**: it
  checks and takes **both dongles in one single critical section**. So *hold
  and wait* can never happen, and without it there is no circular wait either.
- **Starvation.** Each dongle has a waiting queue (a binary heap) ordered by
  the scheduler (`fifo`: arrival order, `edf`: earliest deadline). The dongle
  goes to the first coder of its queue. The second coder may only *borrow* it
  when the first one is stuck (its other dongle is being used by someone) **and**
  the dongle will be back, cooldown included, before the first coder burns out.
  This keeps dongles from staying idle without ever making the first coder of a
  queue burn out. Ties (same deadline in `edf`) are broken by arrival order, so
  the order is always fully defined.
- **Cooldown.** When dongles are released, they get `free_at = now +
  dongle_cooldown` and nobody can take them before that time. A waiting coder
  wakes up by itself when the cooldown of its dongles ends (no other thread
  announces it).
- **Precise burnout detection.** The monitor checks every coder every 0.5 ms
  and prints `burned out` immediately (measured: 0–1 ms after the deadline).
  A coder that already passed its deadline is not allowed to start compiling,
  so the monitor and the coders always agree on who burned out.
- **Log serialization.** Every `printf` is done with the mutex locked, so two
  lines can never be mixed. The 3 lines of a compile start (`has taken a
  dongle` ×2 + `is compiling`) are printed in the same critical section, so
  they are always consecutive. The monitor prints `burned out` and sets
  `stop = 1` in the same critical section, and nothing is printed once `stop`
  is set: `burned out` is always the last line.
- **Precise sleeping.** A long `usleep` can wake up several ms late (the OS
  groups timers). Sleeps are done in steps (half of the remaining time, at most
  10 ms), which keeps every phase within ~1 ms and lets a thread notice the end
  of the simulation quickly.
- **Edge cases.** 1 coder: there is only 1 dongle, the coder takes it and burns
  out at `time_to_burnout`. `number_of_compiles_required = 0`: everybody has
  already compiled 0 times, the simulation ends immediately. If a thread cannot
  be created, the threads already started are stopped and joined, and all the
  memory is freed.

## Thread synchronization mechanisms

- **Threads**: one thread per coder (`coder_routine`) and one monitor thread
  (`monitor_routine`), all created with `pthread_create` and joined with
  `pthread_join` before freeing the memory.
- **One `pthread_mutex_t` (`sim->mutex`)** protects *all* shared data: the
  state of each dongle (`taken`, `free_at`, waiting queue), each coder's
  `last_compile` and `compiles`, the `stop` flag, the arrival counter and
  stdout. With a single mutex there is no lock-ordering problem at all.
  Examples of races it prevents:
  - two neighbours seeing the same free dongle and both taking it: checking
    and taking happen in the same critical section, so only one can win;
  - the monitor reading `last_compile` while a coder writes it: both happen
    with the mutex locked, so the monitor sees either the old or the new value,
    never a half-written one, and never declares a burnout after a compile has
    started;
  - a coder printing after the burnout: `stop` is read under the same mutex.
- **One `pthread_cond_t` (`sim->cond`)** is used to wait without busy-looping.
  A waiting coder calls `pthread_cond_timedwait`, which releases the mutex
  while sleeping and locks it again before returning; the coder then checks its
  condition again in a `while` loop (no lost wake-up, spurious wake-ups are
  harmless). `pthread_cond_broadcast` is called, with the mutex locked, when a
  coder takes or releases dongles and when the monitor stops the simulation.
  The timeout is used for what nobody announces: the end of a cooldown.
- **Coders ↔ monitor communication** happens only through shared data under
  the mutex: coders write `last_compile` and `compiles`; the monitor reads them,
  and writes `stop = 1` + broadcast to end the simulation. Every coder checks
  `stop` before printing, while waiting and while sleeping, then returns.
- **Priority queue**: each dongle owns a binary min-heap (array of 2 requests,
  since only its 2 neighbours can ask for it). A request is
  `{coder id, key, arrival number}`; `key` is the arrival number for `fifo` and
  the burnout deadline for `edf`; the smallest key is on top, ties are broken
  by arrival number.
