# Cache Simulator

A cache simulator implemented in C for educational purposes. It models a set-associative cache with configurable parameters and uses an LFU (Least Frequently Used) policy.

## Features ✅
- Configurable cache parameters: s (set index bits), t (tag bits), b (block offset bits), E (lines per set)
- Read and write operations with write-through semantics
- LFU replacement on misses
- Human-readable cache dump for inspection

## Build 🔧
Compile the simulator using the included Makefile:

```
make
```

This produces the `./cache` executable.

## Usage 💡
Run the simulator and provide input as prompted:

1. `Size of data:` enter the number of bytes (N).
2. `Input data >>` enter N byte values separated by spaces.
3. `s t b E:` enter four integers for cache configuration.
4. Enter a sequence of addresses (one per line) to read; terminate with `-1`.

Example input (interactive):

```
16
0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15
2 2 2 2
0
4
8
12
-1
```

The simulator prints the cache state (sets, lines, tags, blocks) after processing all input.

## Tests ✅
To build the write-test program, 

- Main test suite: runs multiple scenarios, compiles the simulator and executes checks:

```
python3 test_cache.py
```

- Write byte tests: remove main func from `main.c`, and run:

```
gcc -o write_test write_test.c main.c
```

## Notes ⚠️
- `write_byte` uses write-through semantics and does not allocate a cache line on write miss (writes update main memory only).
- The code is intended for learning and testing; it has simple memory allocation and no bounds checking for user input.
