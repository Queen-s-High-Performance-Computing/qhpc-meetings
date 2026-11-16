# Answers: Chapter 1, Why more cores is not more speed

Numbers below were measured on one laptop (Apple M1, Clang). That chip has 4 fast cores and 4 slower ones, which affects the results past 4 threads. Yours will differ; compare the shape of the result, not the digits.

## Main activity

### Steps 1 and 2: add threads until the total stops improving

| Threads | Serial | Parallel | Total | Speedup |
| --- | --- | --- | --- | --- |
| 1 | 0.15 s | 0.59 s | 0.74 s | 1.0 |
| 2 | 0.15 s | 0.30 s | 0.45 s | 1.6 |
| 4 | 0.15 s | 0.16 s | 0.30 s | 2.5 |
| 8 | 0.15 s | 0.10 s | 0.25 s | 3.0 |
| 16 | 0.15 s | 0.11 s | 0.26 s | 2.8 |

The `parallel` time shrinks as threads are added. The `serial` time never changes. By 8 threads the serial part is more than half of the total, so making the parallel part even faster has little left to improve.

### Step 3: compare with Amdahl's law

`f = 0.15 / 0.74 = 0.20`, so the limit is `1 / 0.20 = 5`.

| Threads | Predicted | Measured |
| --- | --- | --- |
| 2 | 1.67 | 1.6 |
| 4 | 2.5 | 2.5 |
| 8 | 3.33 | 3.0 |
| 16 | 4.0 | 2.8 |

**Up to what thread count do they agree?** Up to 4 here. Measured values sit slightly under the prediction even then, because the formula assumes starting and joining threads is free.

**What happens past the core count?** The speedup stops rising and can fall a little. With more threads than cores, the extra threads take turns on the same cores, so no more work gets done per second. On this laptop the gap opens at 8 threads instead of 16, because only 4 of its 8 cores are fast ones.

The two limits are independent. Amdahl's limit of 5 comes from the program. The flattening at the core count comes from the machine, and it arrives first here.

### Step 4: change the size until 4 threads give a speedup of 3

| Size | 1 thread | 4 threads | Speedup |
| --- | --- | --- | --- |
| 4 | 0.74 s | 0.30 s | 2.5 |
| 10 | 1.61 s | 0.54 s | 2.98 |
| 12 | 1.90 s | 0.62 s | 3.06 |

A size of about 12 was needed here. The formula says a speedup of 3 on 4 workers needs `f` of 0.11 or less, which is a size of 8; the measured value needs a bit more because real threads fall slightly short of the formula.

At size 12, `f = 0.15 / 1.90 = 0.08`, down from 0.20. The serial part took the same 0.15 seconds as before. It became a smaller share of a bigger job, and that raised the limit from 5 to about 12. This is Gustafson's point: the serial fraction is a property of the problem size as well as the program.

## Optional: name the kind of parallelism

1. **One core, plain loop: SISD.** One instruction stream handling one value at a time.
2. **16 cores, each using 8-wide instructions: MIMD and SIMD together.** MIMD across the cores, since each runs its own instruction stream on its own data. SIMD inside each core, since each instruction handles 8 numbers. Most modern machines are a mix like this.
3. **Cray-1: SIMD.** One processor, one instruction stream, each instruction applied to a whole vector. It is the classic example.
4. **GPU running one function on thousands of pixels: SIMD.** Every pixel runs the same instruction at the same moment on its own data. GPU makers call their version SIMT (single instruction, multiple threads) because each lane can also take its own branch, at a cost in speed.
5. **Cluster of 100 computers: MIMD.** Many independent instruction streams, each with its own data. Because the computers share no memory, this is the distributed-memory kind of MIMD that MPI is built for; a multicore CPU is the shared-memory kind.

## Optional: two ways to measure scaling

The rule is size = 4 × threads (or any fixed amount per thread):

| Threads | Size | Parallel | Total |
| --- | --- | --- | --- |
| 1 | 4 | 0.59 s | 0.74 s |
| 2 | 8 | 0.60 s | 0.75 s |
| 4 | 16 | 0.63 s | 0.77 s |
| 8 | 32 | 0.83 s | 0.97 s |

Four threads did four times the work of one thread in almost the same time. That is good weak scaling, from the same program whose strong scaling stalled at 2.5.

The rule stops working once the thread count passes the number of equally fast cores: at 8 threads here, where the slower cores take longer to finish their share. On a computer with 8 identical cores it would hold to 8 and break at 16.
