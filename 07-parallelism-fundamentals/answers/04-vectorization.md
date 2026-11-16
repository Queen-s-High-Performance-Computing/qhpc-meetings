# Answers: Chapter 4, Vectorization

Numbers and report lines below come from one laptop (Apple M1, Clang). GCC words its report differently, and the steps have not been run with GCC, so use the line numbers to match loops, not the exact text. Compare the shape of the result, not the digits.

## Main activity

### Steps 1 and 2: baseline and report

```text
loop 1 (change each)    seconds=0.81  check=0.2815
loop 2 (add up)         seconds=0.76  check=195.7832
loop 3 (running total)  seconds=0.76  check=195.7832
```

Clang flags: `-Rpass=loop-vectorize -Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize`. GCC flags: `-fopt-info-vec -fopt-info-vec-missed`.

Clang's report for the three loops (lines 30, 36, and 43 of the unedited file):

```text
vectorize.c:30:42: remark: loop not vectorized: call instruction cannot be vectorized
vectorize.c:36:5: remark: the cost-model indicates that vectorization is not beneficial
vectorize.c:43:42: remark: loop not vectorized: value that could not be identified as reduction is used outside the loop
```

### Step 3: match and fix

| Loop | Reason | Fix | Before | After |
| --- | --- | --- | --- | --- |
| `loop1` | Calls a function the compiler cannot see inside | Delete `__attribute__((noinline))` from `brighten` | 0.81 s | 0.08 s |
| `loop2` | Adds floating-point numbers into one total | Build with `-ffast-math` | 0.76 s | 0.05 s |
| `loop3` | Each step needs the one before | None | 0.76 s | 0.76 s |

After both fixes the report says `vectorized loop (vectorization width: 4, interleaved count: 4)` for `loop1` and `loop2`, and still says `loop not vectorized` for `loop3`.

For `loop1`, writing the arithmetic directly in the loop (`out[i] = in[i] * 1.5f + 0.25f;`) works just as well as deleting the attribute. Either way the compiler can now see what the loop body does.

**How much faster, compared with the number of lanes?** About 10 and 15 times here, with 4 lanes. More than 4, for two reasons. The report's `interleaved count: 4` means the compiler also processes four vectors per trip around the loop, which lets the CPU overlap their work. And for `loop1`, the unvectorized version paid for a function call on every element. On other machines you may see less than the lane count instead, most often when the arrays are too big for the cache and memory becomes the limit.

**Which `check` value changed, and why?** `loop2` went from `195.7832` to `195.7830`. The original adds the numbers one after another, rounding after each addition. The vectorized version keeps several partial totals, one per lane, and combines them at the end. The same numbers are added in a different order, so the rounding falls differently. Neither answer is exact. This is why the compiler would not make the change without permission, and why you should compare results whenever you turn on `-ffast-math`.

`-ffast-math` applies to the whole program and allows other shortcuts too. Next week's OpenMP offers a way to give this permission for one loop only.

**Which loop is the serial part?** `loop3`. Element 100 cannot be computed until element 99 is known, so no amount of hardware helps, whether that hardware is vector lanes or cores.

## Optional: use the widest vectors your CPU has

The flag is `-march=native`.

On the Apple M1 the report is unchanged: width 4 before and after. Its vector registers are 128 bits, which is four `float` values, and there is nothing wider to enable.

On most Intel and AMD laptops, expect the width to go from 4 to 8 (Clang: `vectorization width: 8`; GCC: 32-byte vectors), because the default build targets 128-bit vectors and the CPU has 256-bit ones. Some server CPUs go to 16. The times usually improve by less than the width does.

## Optional: lay out data so it can be vectorized

Replace the array of structs with one array per field that the loop uses:

```c
float *x = malloc(sizeof(float) * N);
float *vx = malloc(sizeof(float) * N);
for (int i = 0; i < N; i++) {
    x[i] = 0.0f;
    vx[i] = 1.0f;
}
```

```c
for (int i = 0; i < N; i++) x[i] += vx[i] * dt;
```

Update the `sum` loop to read `x[i]` and free both arrays at the end.

| Layout | Seconds | Report for the main loop |
| --- | --- | --- |
| Array of structs | 0.71 | `vectorization is not beneficial` |
| Struct of arrays | 0.15 | `vectorized loop (vectorization width: 4, interleaved count: 4)` |

The `sum` is `10000133.5` both times. Two things improved. The four `x` values a vector instruction needs are now next to each other, so one load fetches them. And every byte brought into the cache is a byte the loop uses, where before two thirds of each cache line held `y`, `z`, `vy`, and `vz`, which the loop never touches.

## Optional: vectorize a loop by hand

The line is:

```c
vy = va * vx + vy;
```

| Version | Seconds |
| --- | --- |
| Plain loop | 0.05 to 0.08 |
| By hand | 0.07 |

There is no real difference. The report shows why: the plain loop was already vectorized by the compiler, with the same width of 4. It is a simple loop with no function calls and no dependence between steps, which is the case compilers handle well.

Writing vector code by hand pays off in the cases where the compiler gives up, such as the ones in the main activity, and costs you readability everywhere else. Check the report before deciding a loop needs it.
