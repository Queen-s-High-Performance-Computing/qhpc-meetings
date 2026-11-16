# Answers: Chapter 3, Cache and memory

Numbers below were measured on one laptop (Apple M1, Clang). Yours will differ; compare the shape of the result, not the digits.

## Main activity

### Steps 1 and 2

| Command | Seconds |
| --- | --- |
| `./sharing 1 8` | 0.10 |
| `./sharing 4 8` | 0.32 |

Four threads on four cores did four times the work in three times the time. Almost nothing was gained from the extra cores. The result is still `CORRECT`, so a test suite would not notice.

### Step 3: change the spacing

| Spacing | Seconds with 4 threads |
| --- | --- |
| 8 | 0.32 |
| 16 | 0.32 |
| 32 | 0.32 |
| 56 | 0.31 |
| 64 | 0.07 |
| 128 | 0.07 |
| 256 | 0.08 |

The change is sudden, not gradual. At 56 bytes two neighbouring counters can still land on the same line; at 64 they cannot. The smallest spacing that works was 64.

### Step 4: compare with the hardware

On most Intel and AMD computers the toolbox command reports 64, and the smallest working spacing is 64.

The test laptop is a useful exception. `sysctl -n hw.cachelinesize` reports 128, but the measured threshold was 64. The reported value is what the operating system advises programs to assume; the measurement shows how the cores in use actually behaved. When the two disagree, padding to the larger number is the safe choice, since it costs only a little memory.

Why a spacing equal to the line size is always enough: two addresses exactly one line apart can never fall inside the same line, wherever the lines happen to start.

## Optional: find where your caches end

| Megabytes | Nanoseconds per access |
| --- | --- |
| 1 | 7 |
| 4 | 6 |
| 8 | 8 |
| 16 | 21 |
| 32 | 57 |
| 64 | 83 |
| 128 | 96 |
| 256 | 100 |
| 1024 | 118 |

The time is flat up to 8 MB, climbs steeply from 16 MB, and levels off near 100 ns. This laptop's fast cores have a 12 MB second-level cache, which is where the climb starts: below it, every hop finds its data in cache, and well above it, almost every hop goes to main memory. Main memory is about 15 times slower than the cache here.

On a computer with three cache levels, you may see two or three separate steps. The jump is not a sharp cliff because a block slightly bigger than the cache still finds some of its hops in cache.

## Optional: make a matrix multiply fit in the cache

| Block | Seconds for `n = 1000` |
| --- | --- |
| 1000 | 1.19 |
| 500 | 1.12 |
| 250 | 0.90 |
| 125 | 0.75 |
| 64 | 0.54 |
| 32 | 0.43 |
| 16 | 0.40 |
| 8 | 0.48 |
| 4 | 0.64 |
| 2 | 0.81 |

The best block was 16 to 32, about three times faster than the plain loop, with the same checksum throughout.

**How does the best block compare with the cache?** A block of side 32 covers `8 * 32 * 32` bytes, about 8 KB, in each matrix. That is far smaller than the 128 KB first-level cache. The best block is usually well under the cache size, because the cache also has to hold the matching pieces of the other two matrices, and because a block's rows are not next to each other in memory: each row of the block sits on its own cache lines, a full matrix row apart.

**Why are very small blocks slow?** The cache is no longer the limit, and the extra loops are. With a block of 2, the program spends most of its time starting and finishing tiny inner loops and re-reading the same output element, and each block does almost no arithmetic.

## Bonus on the CAC: memory that belongs to another processor

This has not been run on Frontenac, so there are no measured numbers. What to expect:

- `numactl --hardware` lists two or more regions on a node with more than one processor chip, each with its own cores and memory. If it lists only one, that node has nothing to compare.
- The run with cores and memory in the same region should show a lower time per access than the run with them in different regions. The extra time is the trip between the two chips; how large it is depends on the node.

One job that runs both:

```bash
sbatch --time=00:05:00 --mem=6G --output=numa-%j.out \
  --wrap="numactl --hardware; numactl --cpunodebind=0 --membind=0 ./latency 2048; numactl --cpunodebind=0 --membind=1 ./latency 2048"
```

If both runs give the same time, check the `numactl --hardware` output first. If `numactl` reports an error about memory binding, the job was probably given cores and memory in a single region only, and the job needs to be allowed to use both.
