# MemWatch

> Linux heap tracker — monitors allocations per-process and dumps a flamegraph-style report

## What it does
Intercepts `malloc`, `calloc`, `realloc`, and `free` via `LD_PRELOAD`, tracks every allocation with its call stack, and at program exit dumps a report showing: total bytes allocated, live bytes, allocation call sites ranked by frequency and size, and a flamegraph-compatible folded stack output.

## Quick Start
```bash
git clone https://github.com/MrHassan2027/MemWatch
cd MemWatch
make

# Wrap any program:
LD_PRELOAD=./libmemwatch.so ./my_program

# View report:
cat memwatch.log
memwatch-report memwatch.log          # pretty table
memwatch-report --flamegraph memwatch.log | flamegraph.pl > out.svg
```

## Features
- Zero changes to target binary — `LD_PRELOAD` injection
- Tracks: allocation size, call stack (via `backtrace()`), timestamp
- Live bytes vs total allocated (catches leaks)
- Ranks call sites by: most allocations, most bytes, most leaks
- Flamegraph folded output compatible with `flamegraph.pl`
- Thread-safe (mutex-protected allocation map)
- `MEMWATCH_THRESHOLD` env var: only log allocations over N bytes

## Tech Stack
| Tool | Why |
|------|-----|
| C (GNU11) | `LD_PRELOAD` shared library |
| `dlsym(RTLD_NEXT, "malloc")` | Hook real malloc |
| `backtrace()` / `backtrace_symbols()` | Call stack capture |
| `make` | Build |

## Architecture
```
MemWatch/
├── src/
│   ├── intercept.c    # malloc/free hooks via LD_PRELOAD
│   ├── tracker.c      # Allocation map + stack recording
│   └── report.c       # Log writer + report generator
├── tools/
│   └── memwatch-report  # Python report viewer
└── Makefile
```
