# CIS*3110 A2 Memory Allocation

### Full Name: Rajvansh Sandhu
### Student ID: 1353812

## Overview

This project implements two heap memory allocation strategies that mirror what real operating systems and runtimes use to manage dynamic memory.

**Bump Allocator (`bump`):** The simplest possible allocator. A single `cur` pointer tracks the boundary between used and free memory. Each allocation advances `cur` forward by the requested size (rounded up to the nearest 8 bytes). Deallocation resets `cur` to zero, freeing the entire heap at once. This makes allocation O(1) but means individual blocks cannot be freed independently.

**Free List Allocator (`freelist`):** A more realistic allocator that manages a doubly-linked list of blocks, each prefixed with an 8-byte header storing its size, usage status, and pointers to adjacent blocks. Three placement strategies are supported:

- **First-fit:** scans from the start and picks the first block large enough — fastest search
- **Best-fit:** scans all free blocks and picks the smallest sufficient one — minimizes wasted space
- **Worst-fit:** picks the largest available free block — leaves larger remainders for future requests

When a block is freed, the allocator **coalesces** it with any adjacent free neighbours to reduce fragmentation. A free block is only **split** on allocation if the leftover portion is large enough to hold a full header plus at least 8 bytes of usable data. All allocations are 8-byte aligned, with a minimum data size of 8 bytes even for `alloc 0`.

## Installation

Clone the repository and compile on Linux using:

```bash
make
```

This produces two binaries using:

```bash
gcc -Wall -Wextra -std=c11 -O2 bump.c -o bump
gcc -Wall -Wextra -std=c11 -O2 freelist.c -o freelist
```

No external libraries are required. The code targets C11 and has been tested on Linux with GCC.

## Usage

### Bump Allocator

```bash
./bump <input_file>
```

| Argument | Required | Description |
|----------|----------|-------------|
| `input_file` | Yes | Text file containing commands, one per line |

**Commands:**

| Command | Description |
|---------|-------------|
| `alloc <size>` | Allocate `size` bytes (8-byte aligned). Prints `OK ptr=N` or `FAILED ptr=N` |
| `dealloc` | Reset entire heap to empty. Always prints `OK` |
| `mmap` | Print a visual map of current memory state |

**Example input (`bump_test1.txt`):**
```
alloc 1000
alloc 1000
alloc 1000
alloc 1000
alloc 1000
dealloc
mmap
```

**Run:**
```bash
./bump bump_test1.txt
```

**Output:**
```
alloc 1000: OK ptr=1000
alloc 1000: OK ptr=2000
alloc 1000: OK ptr=3000
alloc 1000: OK ptr=4000
alloc 1000: FAILED ptr=4000
dealloc: OK

    0 +---------------+ <-- cur
       | FREE          |
       | 4096       B |
 4096 +---------------+

Summary: 0 used, 4096 free
```

The `ptr` value after `OK` shows the new position of `cur` after the allocation. After `FAILED`, `cur` is unchanged. The `mmap` output shows used and free regions with their sizes in bytes. The `<-- cur` marker shows where the next allocation would begin.

---

### Free List Allocator

```bash
./freelist [options] <input_file>
```

| Argument | Required | Description |
|----------|----------|-------------|
| `input_file` | Yes | Text file containing commands, one per line |
| `-f` | No | First-fit strategy (default if omitted) |
| `-b` | No | Best-fit strategy |
| `-w` | No | Worst-fit strategy |
| `-h` | No | Print help and exit |

The strategy flag can appear before or after the input file name.

**Commands:**

| Command | Description |
|---------|-------------|
| `alloc <size>` | Allocate `size` bytes. Prints `OK id=N data_ptr=P` or `FAILED` |
| `dealloc <id>` | Free block by allocation ID. Prints `OK` or `FAILED` |
| `mmap` | Print a visual map showing every block in the heap |

The `id` returned by `alloc` is used to identify the block in future `dealloc` calls. IDs are assigned sequentially from 0. `dealloc` prints `FAILED` if the ID does not exist or the block is already free.

**Example input (`freelist_test1.txt`):**
```
alloc 100
alloc 100
dealloc 0
dealloc 0
mmap
```

**Run (first-fit):**
```bash
./freelist -f freelist_test1.txt
```

**Output:**
```
Strategy: first-fit
alloc 100: OK id=0 data_ptr=8
alloc 100: OK id=1 data_ptr=120
dealloc 0: OK
dealloc 0: FAILED

    0 +--------------------+
      | Block 0   [FREE]   |
      | header:  8         |
      | data:  104         |
      | prev:  NULL        |
      | next:  112         |
  112 +--------------------+
      | Block 1   [USED]   |
      | header:  8         |
      | data:  104         |
      | prev:  0           |
      | next:  224         |
  224 +--------------------+
      | Block 2   [FREE]   |
      | header:  8         |
      | data:  65303       |
      | prev:  112         |
      | next:  NULL        |
65535 +--------------------+

Summary: 3 blocks, 112 used, 65423 free
```

**Run (best-fit):**
```bash
./freelist -b freelist_test2.txt
```

**Run (worst-fit):**
```bash
./freelist -w freelist_test2.txt
```

The `mmap` output lists every block in the heap with its address, status (`[USED]` or `[FREE]`), header size, data size, and addresses of the previous and next blocks in the linked list. The summary line shows total block count, bytes used, and bytes free.