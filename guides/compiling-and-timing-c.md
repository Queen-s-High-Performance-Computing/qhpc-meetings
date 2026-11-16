# Compiling and timing C programs

Lookup tables for building and measuring C programs: compiler flags, timing commands, and the hardware facts that performance work depends on. Meeting activities point back here when they say "find the flag in the toolbox".

## Prerequisites

- A C compiler that you can run from your terminal. [Developing locally](developing-locally.md) covers installing one and building your first program.
- Know which compiler you have, since a few flags differ: `gcc --version` prints a line naming either **GCC** or **Clang**. On macOS, the `gcc` command runs Clang.

## Toolbox: compiler flags

Flags go between `gcc` and the file name, in any order. Combine as many as you need.

### Flags that work on both GCC and Clang

| You want to… | Flag | Notes |
| --- | --- | --- |
| Turn optimization off | `-O0` | The default. Slow, but the program does exactly what the source says. |
| Turn optimization on | `-O2` | The usual choice for timing anything. |
| Optimize harder | `-O3` | Adds more aggressive loop optimizations. Not always faster than `-O2`. |
| Use every instruction your own CPU supports | `-march=native` | The program may not run on a different computer. |
| Allow reordering of floating-point arithmetic | `-ffast-math` | Lets the compiler rearrange `float` and `double` calculations for speed. Results can differ in the last digits, so check them. |
| Build a program that uses threads | `-pthread` | Needed for any program that includes `pthread.h`. |
| Set a value the code reads at build time | `-DNAME=value` | For example `-DMODE=2`. The source checks it with `#if MODE == 2`. |
| Keep function names and line numbers for tools | `-g` | Does not slow the program down. |
| Show warnings about suspicious code | `-Wall -Wextra` | Worth reading; warnings often point at real bugs. |
| Catch two threads touching the same memory unsafely | `-fsanitize=thread -g` | ThreadSanitizer. The program runs several times slower and prints a report for each race it sees. Not available with GCC on Windows (Git Bash); build and run on the CAC instead. |

### Flags that differ: ask the compiler what it vectorized

| You want to… | GCC | Clang |
| --- | --- | --- |
| List loops it vectorized | `-fopt-info-vec` | `-Rpass=loop-vectorize` |
| List loops it could not vectorize, and why | `-fopt-info-vec-missed` | `-Rpass-missed=loop-vectorize -Rpass-analysis=loop-vectorize` |

These only report anything when optimization is on. Use `-O3` when you want loops vectorized: Clang also vectorizes at `-O2`, but GCC does much less at that level.

## Toolbox: timing and repeating

| You want to… | Command | Notes |
| --- | --- | --- |
| Time one run | `time ./prog` | **real** is how long you waited. **user** is CPU time added up across all cores, so it can be larger than real when threads run at once. |
| Run the same thing 10 times | `for i in $(seq 10); do ./prog; done` | One run tells you little; timing and thread behaviour both vary from run to run. |
| Count how many of 10 runs print a word | `for i in $(seq 10); do ./prog; done \| grep -c WORD` | Handy when a program prints a pass or fail line. |

Close heavy apps before timing, and compare typical values over several runs, not your single best.

## Toolbox: facts about your hardware

| You want to know… | Linux or WSL | macOS |
| --- | --- | --- |
| How many cores you have | `nproc` | `sysctl -n hw.ncpu` |
| Cache line size, in bytes | `getconf LEVEL1_DCACHE_LINESIZE` | `sysctl -n hw.cachelinesize` |
| Cache sizes | `lscpu \| grep -i cache` | `sysctl hw.l1dcachesize hw.l2cachesize` |
| CPU model and features | `lscpu` | `sysctl -n machdep.cpu.brand_string` |

In Git Bash on Windows, `echo $NUMBER_OF_PROCESSORS` prints the core count. The cache line size is 64 bytes on Intel and AMD processors.

## Resources

- [GCC optimize options](https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html): what each `-O` level turns on.
- [GCC developer options](https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html): `-fopt-info` and its variants.
- [Clang user's manual](https://clang.llvm.org/docs/UsersManual.html): Clang's flags, including `-Rpass` remarks.
- [LLVM auto-vectorization](https://llvm.org/docs/Vectorizers.html): what Clang's vectorizer can do and how to read its remarks.
- [ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html): how the race detector works and how to read its reports. GCC supports the same flag.
- [pthreads overview](https://man7.org/linux/man-pages/man7/pthreads.7.html): the thread library the samples use.
