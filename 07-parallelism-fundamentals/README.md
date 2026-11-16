# Meeting 07: Parallelism Fundamentals

Every fast program in HPC is fast because it does many things at once, and most of the ways that goes wrong come from four ideas: scaling limits, threads, caches, and vectorization. This page lets you break and fix each one on your own computer, so that next week's tools (OpenMP, MPI, and CUDA) look like answers to problems you have already met.

## How this page works

- **Four chapters** Each alternates reading with hands-on activities. Everything you need to finish an activity is on this page or in a linked guide.
- **Each chapter has one main activity** The four main activities take about two hours in total, and they are all you need for next week.
- **Optional activities build deeper understanding** Do them if you want to get the most out of these activities.
- **Everything can run on your own computer** No queueing on CAC, except one bonus activity.
- **Already know a topic? Do its main activity anyway.** They are set up so the result is something you measure, and the measurement can surprise people who know the theory.

## Prerequisites

### Software and access

- On macOS or Linux, open **Terminal**. On Windows, open **Windows Terminal** with **Git Bash** or **WSL**.
- A C compiler. Check with `gcc --version`; expect a version line. If it is missing, follow [Developing locally](../guides/developing-locally.md#install-a-compiler).
- If you would rather not set up your own computer, every sample also builds and runs on the CAC with the same commands. Connect as in [Meeting 04](../04-stream-benchmark-on-cac/README.md#1-configure-ssh-to-the-cac).
- Git. Check with `git --version`.

### Core skills and guides

- [Using the Linux CLI](../guides/using-the-linux-cli.md)
- [Developing locally](../guides/developing-locally.md)
- [Compiling and timing C programs](../guides/compiling-and-timing-c.md)
- Reading simple C: loops, functions, and arrays. You will edit a few lines at a time, never write a program from scratch.

## Chapters

| Chapter | The surprise | Main activity | Time |
| --- | --- | --- | --- |
| [0. Get set up](#chapter-0-get-set-up) | | Build one sample | 10 min |
| [1. Why more cores is not more speed](#chapter-1-why-more-cores-is-not-more-speed) | Eight cores rarely make a program eight times faster | Add threads until the speedup stops, then raise the limit | 30 min |
| [2. Threads and races](#chapter-2-threads-and-races) | Two threads each add 1, and the total goes up by 1 | Make a hidden bug fail every time, then fix it | 30 min |
| [3. Cache and memory](#chapter-3-cache-and-memory) | Threads that share nothing still slow each other down | Move data apart until the slowdown disappears | 30 min |
| [4. Vectorization](#chapter-4-vectorization) | The compiler can do four additions at once, and quietly decides not to | Fix loops until the compiler vectorizes them | 30 min |

The chapters build on each other, so go in order if you can.

## Chapter 0: Get set up

Everything in this chapter lives in guides you can come back to at any time:

- [Install a compiler](../guides/developing-locally.md#install-a-compiler), if you do not have one.
- [Build and run a program](../guides/developing-locally.md#build-and-run-a-program).
- [Toolbox: compiler flags](../guides/compiling-and-timing-c.md#toolbox-compiler-flags). When an activity says "find the flag in the toolbox", this is where to look.
- [Toolbox: timing and repeating](../guides/compiling-and-timing-c.md#toolbox-timing-and-repeating) runs.
- [Toolbox: facts about your hardware](../guides/compiling-and-timing-c.md#toolbox-facts-about-your-hardware), such as how many cores you have.

Then get the sample programs. Run this in your terminal; it downloads this repository into your current directory and makes a working copy of the samples in `~/qhpc/07`:

**Bash (macOS / Linux / WSL / Git Bash):**

```bash
git clone https://github.com/Queen-s-High-Performance-Computing/qhpc-meetings.git
mkdir -p ~/qhpc
cp -r qhpc-meetings/07-parallelism-fundamentals/samples ~/qhpc/07
cd ~/qhpc/07
```

Work in `~/qhpc/07` for every activity. If an edit goes wrong, copy the original file from `qhpc-meetings` again.

Check that you can build and run a threaded program:

```bash
gcc -O2 -pthread -o race race.c
./race 100 2 50 0
```

Expect one line starting with `start=100000`. You will find out what it means in Chapter 2.

## Chapter 1: Why more cores is not immediately more speed

**Why this matters:** single cores stopped getting much faster around 2005. Since then, computers have gained speed mostly by adding cores, and a single cluster node can have dozens of them. A program only benefits if its work can be split between cores, and the part that cannot be split puts a limit on how fast the program can ever run. If you can estimate that limit, you know whether asking for more cores is worth it before you spend the time or the cluster hours.

### Workers and speedup

There are two ways for a program to do several things at once, and next week uses both:

| | Processes | Threads |
| --- | --- | --- |
| Memory | Each process has its own | All threads in a program share one |
| To share data | Send it in a message | Read it directly |
| Main cost | Sending messages takes time | Two threads can change the same data at once (Chapter 2) |
| Next week | MPI | OpenMP |

This chapter uses threads, but everything in it applies to processes too. "Workers" below means either.

**Speedup** is how many times faster the program gets: the time with 1 worker divided by the time with several. If 1 worker takes 10 seconds and 4 workers take 4 seconds, the speedup is 2.5.

### Main activity: find the speedup limit, then move it

`scaling.c` has two parts. The **serial** part always runs on one thread, like reading an input file or setting up a problem. The **parallel** part is divided evenly between however many threads you ask for.

**Step 1: measure with one thread.** Build it and run with 1 thread:

```bash
gcc -O2 -pthread -o scaling scaling.c
./scaling 1
```

It prints the time for each part and the total. Note all three numbers.

**Step 2: add threads until the total stops improving.** Run it with 2 threads, then 4, 8, and 16, and work out the speedup for each one (your 1-thread total divided by the new total):

| Threads | Total time | Speedup |
| --- | --- | --- |
| 1 | | 1.0 |
| 2 | | |
| 4 | | |
| 8 | | |
| 16 | | |

Keep doubling until the total barely changes. Look at the `serial` and `parallel` columns in the output while you do: which one is shrinking, and which one is not?

**Read this before Step 3.** The limit you just ran into has a name, **Amdahl's law**. Call the serial share of the 1-thread run `f`. With `T` workers, the parallel share is divided by `T` and the serial share stays the same:

```text
speedup = 1 / (f + (1 - f) / T)
```

As `T` grows, the second term shrinks towards zero and the speedup approaches `1 / f`. No number of workers gets past that. For a program that is 20% serial (`f = 0.2`):

| Workers | 2 | 4 | 8 | 16 | 1000 | Limit |
| --- | --- | --- | --- | --- | --- | --- |
| Speedup | 1.67 | 2.5 | 3.33 | 4.0 | 4.98 | 5 |

**Step 3: compare your measurements with the law.** Work out `f` for your computer from Step 1 (`serial` divided by `total`), then your limit `1 / f`. Compare the formula's prediction with your measured speedup at each thread count.

- Up to what thread count do they agree?
- Find how many cores your computer has in the [toolbox](../guides/compiling-and-timing-c.md#toolbox-facts-about-your-hardware). What happens to the measured speedup once you ask for more threads than cores?

There are two separate limits here: the serial part of the program, and the number of cores in the machine.

**Read this before Step 4.** Amdahl's law assumes the problem stays the same size. In practice, people with more cores usually run bigger problems: a finer grid, more particles, a longer simulation. The serial part often stays about the same while the parallel part grows, so `f` gets smaller and the limit rises. This observation is called **Gustafson's law**.

`scaling` takes an optional second number, the size of the parallel part. The default is `4`, meaning four times as much parallel work as serial work.

**Step 4: change the size until 4 threads give a speedup of at least 3.** For each size you try, run with 1 thread and with 4 threads and divide:

```bash
./scaling 1 4
./scaling 4 4
```

If your computer has fewer than 4 cores, use 2 threads and aim for a speedup of 1.8.

When you get there, work out `f` again for the new size. How does it compare with Step 3?

### Optional: name the kind of parallelism

Why bother: "parallel" covers several different things, and tools are built for one kind or another. **Flynn's taxonomy** is the standard vocabulary. It sorts hardware by how many instruction streams run at once and how many pieces of data each instruction works on:

| | One piece of data at a time | Many pieces of data at a time |
| --- | --- | --- |
| **One instruction stream** | **SISD**: an ordinary loop on one core | **SIMD**: one instruction applied to several numbers at once (Chapter 4) |
| **Many instruction streams** | **MISD**: rare; used for redundancy in fault-tolerant systems | **MIMD**: several cores each running their own code on their own data (Chapter 2) |

Classify each of these, with one sentence of reasoning. Some do not fit a single box; say so when that happens.

1. One core of a laptop running a plain loop over an array, with no other threads.
2. A 16-core CPU running a program that uses a thread on every core, where each thread's loop processes 8 numbers per instruction.
3. The Cray-1 supercomputer (1976), which had one processor that could apply a single instruction to a 64-element vector.
4. A GPU running one small function on thousands of pixels at once, with every pixel executing the same instruction at the same moment.
5. A cluster of 100 separate computers, each running its own copy of a program on its own share of the data and exchanging messages.

### Optional: two ways to measure scaling

Why bother: scaling results in papers and benchmark reports come in two kinds, and they answer different questions. You will produce both next week.

- **Strong scaling** keeps the problem the same and adds workers. It answers "how much sooner do I get this answer?" Steps 2 and 3 were a strong scaling test.
- **Weak scaling** grows the problem in proportion to the workers, so each worker always has the same amount to do. It answers "how much bigger a problem can I run in the same time?"

Run a weak scaling test with `scaling`: choose a size for each thread count (1, 2, 4, 8) so that the `parallel` time stays the same on every run. Adjust the sizes until it does. What rule connects size to threads, and at what thread count does the rule stop working on your computer?

### Where this shows up next week

Every OpenMP and MPI result is reported as a speedup, and when a program stops scaling, the first question is always which limit it hit: its serial part or the hardware.

## Chapter 2: Threads and races

**Why this matters:** threads are how one program uses all the cores in a machine. They are also the source of the hardest bugs in computing: ones that vanish when you look for them. Next week, OpenMP will create threads for you in a single line, and it will let you write this exact bug in a single line too.

### Threads share everything

When you run a program, the operating system creates a **process** for it: a running copy of the program with its own private memory. Two processes cannot see each other's data, even if they are copies of the same program.

A **thread** is one independent path of execution inside a process. Every process starts with one thread. It can start more, and the operating system runs each one on whichever core is free.

The difference between the two is memory. Separate processes share nothing and have to send each other messages to cooperate. All the threads in one process share the same memory. That is what makes them useful: any thread can read the data another one produced, with no copying. It is also the whole problem, because nothing stops two threads from changing the same variable at the same moment.

The usual pattern is **fork/join**: start some threads, let them work, then wait for all of them before using the result. In `race.c` it looks like this:

```c
for (int i = 0; i < num_threads; i++)
    pthread_create(&threads[i], NULL, worker, &args[i]);   /* fork: each thread runs worker() */
for (int i = 0; i < num_threads; i++)
    pthread_join(threads[i], NULL);                        /* join: wait for each to finish */
```

### What a race is

Suppose two threads both run `balance = balance + 1`. You would expect the balance to go up by 2.

It looks like one step, but the CPU does three: **load** the value from memory, **add** to it, **store** the result back. The operating system can pause a thread between any two of those steps. Here is one way the two threads can interleave, starting from a balance of 5:

| Moment | Thread A | Thread B | Balance in memory |
| --- | --- | --- | --- |
| 1 | load 5 | | 5 |
| 2 | | load 5 | 5 |
| 3 | add: has 6 | add: has 6 | 5 |
| 4 | store 6 | | 6 |
| 5 | | store 6 | 6 |

Two additions happened and the balance went up by one. Thread B worked from a value that was already out of date, and its store wiped out thread A's. This is a **race condition**: the result depends on the exact timing of the threads.

The nasty part is that the timing usually works out. If thread A finishes all three steps before thread B starts, the answer is right. The bug only appears when the threads overlap inside that tiny window, so a racy program can pass every test you run and still be wrong.

### Main activity: make the race show itself, then remove it

`race.c` creates a small collection of bank accounts. Several threads move money between random accounts. No money enters or leaves, so the total across all accounts must be the same at the end as at the start. The program checks this and prints `TOTAL HELD` or `TOTAL BROKEN`.

Open `race.c` and find the `worker` function. Each transfer reads a balance, then writes it back changed, with no protection. That is the load, add, store pattern from the table.

**Step 1: see that it hides.** Run it 10 times and count the failures:

```bash
for i in $(seq 10); do ./race 100 2 50 0; done | grep -c BROKEN
```

On most computers this prints a small number, often `0`. A program with a real bug in it is passing most of its tests.

**Step 2: change the settings until it prints `10`.** The four numbers after `./race` are knobs:

| Position | Knob | Starting value | What it changes |
| --- | --- | --- | --- |
| 1st | Accounts | `100` | How many balances exist. Fewer accounts means two threads pick the same one more often. |
| 2nd | Threads | `2` | How many threads make transfers at once. |
| 3rd | Transfers per thread | `50` | How long each thread keeps working. |
| 4th | Spin | `0` | A pause between reading a balance and writing it back. A larger number holds the window open longer. |

Turn one knob at a time so you can tell which change did what. When you reach 10 out of 10, note your settings somewhere; you need them again in Step 3.

While you search, try to work out:

- Which single knob gets you to 10 out of 10 with the smallest change?
- Why did 50 transfers per thread pass so often? Think about how long 50 transfers take compared with how long it takes to start a second thread.
- Look at the `drift` value when it breaks. Is money lost, created, or both?

**Read this before Step 3.** The fix is a **mutex** (short for mutual exclusion), also called a lock. A thread **locks** the mutex before touching shared data and **unlocks** it afterwards. If another thread tries to lock it in between, that thread waits. The code between lock and unlock is a **critical section**: only one thread can be inside it at a time, so the load, add, store steps of two threads can no longer interleave.

You need three lines. One creates the mutex, and goes near the top of the file beside the other `static` variables:

```c
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
```

The other two mark the start and end of the critical section:

```c
pthread_mutex_lock(&lock);
/* ...lines that must not be interrupted... */
pthread_mutex_unlock(&lock);
```

**Step 3: edit `worker` until your breaking settings print `0`.** Decide which lines of a transfer belong inside the critical section, add the lock and unlock around them, rebuild, and run your Step 2 command again:

```bash
gcc -O2 -pthread -o race race.c
```

You are done when the same settings that failed 10 out of 10 now fail 0 out of 10.

**Step 4: see what the fix cost.** Time one large run of the fixed program:

```bash
time ./race 100 8 1000000 0
```

Then put the two lock lines inside `/* ... */` comments, rebuild, and time it again. The broken version is faster. A lock makes threads wait for each other, so the part of the program inside it runs on one core at a time, no matter how many cores you have. Remove the comments and rebuild so you finish with the correct version.

This is why people care about keeping critical sections small, and it is the reason the optional activities below exist.

### Optional: let a tool find the race

Your compiler can build a version of the program that watches every memory access and reports when two threads touch the same memory unsafely. Find the flag for this in the [toolbox](../guides/compiling-and-timing-c.md#toolbox-compiler-flags).

Comment out your lock lines again, build with that flag, and run the gentler settings from Step 1 (`100 2 50 0`). Change the build and settings until you have a run where the last line says `TOTAL HELD` and the tool still printed a `data race` warning above it. Read the warning: which two line numbers in `race.c` does it name, and do they match the load and store you expected?

Then restore your lock, rebuild with the same flag, and confirm the warnings are gone.

This tool is not available with the Git Bash compiler on Windows. Run this activity on the CAC instead: copy `race.c` over as in [Meeting 05](../05-profiling-and-optimization/README.md#1-get-the-sample-onto-the-cac), then build and run it there after `ssh cac`. Each run takes under a second, so the login node is fine and you do not need to submit a job. On the CAC, Linux, or WSL, if the program stops immediately with `unexpected memory mapping`, run it as `setarch "$(uname -m)" -R ./race 100 2 50 0`.

### Optional: is there something cheaper than a lock?

For a single number, there is. An **atomic** variable is one the CPU can load, add to, and store as a single uninterruptible step, with no lock and no waiting. In C, you declare it with a type such as `atomic_long`, and then the ordinary `++` on it is atomic.

`counter.c` has several threads add 1 to a shared counter. It has three versions, chosen at build time with a flag from the [toolbox](../guides/compiling-and-timing-c.md#toolbox-compiler-flags): `MODE=0` has no protection, `MODE=1` uses a mutex, and `MODE=2` is for you to finish.

1. Build `MODE=0` and run `./counter 1000 2`. Increase the first number until it prints `WRONG` every time.
2. Open `counter.c`, find the comment marked `Your line`, and replace it with one line that adds 1 to `atomic_counter`. Build `MODE=2` and run it until you are convinced it is always `CORRECT`.
3. Build `MODE=1` under a different name (`-o counter-mutex`) and compare the `seconds` of mutex and atomic at 1, 2, and 8 threads with `2000000` adds each. Most textbooks say atomics are faster. Keep changing the thread count until you find a case where one clearly beats the other on your computer, then compare with someone on a different kind of computer.

### Optional: freeze a program with two locks

One lock is simple. With two, a new failure appears. Build and run `deadlock.c`:

```bash
gcc -O2 -pthread -o deadlock deadlock.c
./deadlock
```

It prints two lines and then hangs forever. Press **Ctrl+C**. This is a **deadlock**: each thread holds one lock and is waiting for the lock the other one holds, so neither can ever move.

Read the two messages it printed and the two thread functions, then change the order of the lock calls until the program prints `both threads finished` on 10 runs out of 10. Once it works, state the rule you followed in one sentence. That rule is the standard way to prevent deadlocks in real programs.

### Where this shows up next week

OpenMP's `critical` and `atomic` are the mutex and the atomic you just used, written as one-line labels on your code. MPI takes the opposite approach: its processes share no memory at all, so they cannot race on a variable, and they pay for that by having to send each other messages.

## Chapter 3: Cache and memory

**Why this matters:** in [Meeting 05](../05-profiling-and-optimization/README.md#5-change-one-thing-and-measure-again), changing the order of two loops made a program about 9 times faster, because of how memory reaches the CPU. With threads, the same hardware causes a less obvious problem. Threads that share no data at all can slow each other down several times over, and because the program still gives the right answer, nothing warns you. It is one of the most common reasons that threaded code fails to scale, and you can only fix it if you know how the cache works.

### Each core keeps its own copy

Reading main memory is slow, around 100 nanoseconds, which is hundreds of instructions' worth of time. So every core has a small, fast **cache** that keeps copies of the memory it used recently.

Two facts about the cache matter here:

- **It works in lines, not variables.** Memory moves in and out of the cache in fixed blocks called **cache lines**, usually 64 bytes. A `long` is 8 bytes, so eight of them fit on one line. Touch one and the cache loads all eight.
- **Every core has its own.** If two cores use the same piece of memory, each holds its own copy of that line.

Separate copies create a risk: one core changes its copy, and another core keeps reading an old one. The hardware prevents this with a rule called **cache coherence**. When a core writes to a line, every other core's copy of that line is marked invalid. The next time one of those cores needs anything on that line, it has to fetch the whole line again from the core that changed it. (The most common version of this rule is called MESI, after the four states a line can be in.)

The rule applies to the whole line. The hardware does not know or care which variable on the line was changed.

### Main activity: find out why independent threads slow each other down

In `sharing.c`, each thread adds 1 to its own counter 200 million times. No thread ever reads or writes another thread's counter, so there is no race and no lock is needed.

**Step 1: measure one thread.**

```bash
gcc -O2 -pthread -o sharing sharing.c
./sharing 1 8
```

The first number is the thread count. Note the `seconds`.

**Step 2: measure four threads.** Each thread does the same amount of work on its own core, so four threads should take about as long as one.

```bash
./sharing 4 8
```

It prints `CORRECT`, and it takes several times longer than one thread did.

**Read this before Step 3.** The second number is the **spacing**: how many bytes apart the counters sit in memory. At `8`, they are side by side, so several counters are on the same cache line. Each time a thread adds to its counter, the coherence rule invalidates that line in every other core's cache, and those cores have to fetch it back before they can add to their own counters. The cores spend most of their time passing one line back and forth.

This is called **false sharing**. The threads share no data, but they do share a cache line, and the hardware cannot tell the difference.

**Step 3: change the spacing until four threads are as fast as one.** The spacing must be a multiple of 8. Then find the smallest spacing that works.

**Step 4: check your answer against the hardware.** Look up your cache line size in the [toolbox](../guides/compiling-and-timing-c.md#toolbox-facts-about-your-hardware). How does it compare with the smallest spacing that fixed the slowdown? You have just measured your cache line size with a stopwatch.

In real code you rarely control spacing with a number. The two usual fixes are:

- **Keep a private copy.** Each thread adds to a local variable inside its own function and writes the result to the shared array once at the end. Local variables live on each thread's own stack, far apart from each other.
- **Pad the data.** Put unused bytes after each thread's data so that the next thread's data starts on a different line:

  ```c
  typedef struct {
      long value;
      char padding[56];   /* 8 + 56 = 64 bytes, one full cache line */
  } padded_counter_t;
  ```

### Optional: find where your caches end

Why bother: the cache has several levels, each bigger and slower than the last, and main memory is slower again. Programs slow down sharply each time their data outgrows a level. Knowing those sizes on your computer tells you when a problem is about to get much slower.

`latency.c` allocates a block of memory and hops through it in random order, then prints the average time per access.

```bash
gcc -O2 -o latency latency.c
./latency 1
```

The number is the size of the block in megabytes. Keep doubling it until the time per access jumps, then keep going until it levels off. Compare the sizes where it jumps with your cache sizes from the [toolbox](../guides/compiling-and-timing-c.md#toolbox-facts-about-your-hardware). How many times slower is main memory than your fastest cache?

### Optional: make a matrix multiply fit in the cache

Why bother: matrix multiplication is at the centre of most scientific computing, including the HPL benchmark used to rank supercomputers. The textbook loop is slow on large matrices for the reason you saw in Meeting 05: it walks down columns, so almost every access needs a new cache line. **Cache blocking** reorganizes the same arithmetic to work through small square blocks that fit in the cache, finishing each block before moving on.

`matmul.c` already does this, with the block size as a setting:

```bash
gcc -O2 -o matmul matmul.c
./matmul 1000 1000
```

The first number is the matrix size. The second is the block size; setting it equal to the matrix size gives the plain textbook loop. Change the block size until you find the fastest one. The `checksum` must stay the same every time.

- A block of side `B` covers `8 * B * B` bytes in each matrix. How does your best block compare with your cache sizes?
- What happens when the block gets very small, such as `2`? Why would that be?

### Bonus on the CAC: memory that belongs to another processor

Why bother: many cluster nodes have more than one processor chip, and each chip has its own memory attached. A core can use the other chip's memory, but every access has to cross between the chips. This layout is called **NUMA** (non-uniform memory access), and it does not exist on a laptop, so this is the one activity that needs the cluster. It matters next week because the system decides where your data lives according to which thread touches it first.

**Extra prerequisites:** an active CAC account and the `cac` SSH shortcut from [Meeting 04](../04-stream-benchmark-on-cac/README.md#1-configure-ssh-to-the-cac), and [submitting a job](../04-stream-benchmark-on-cac/README.md#3-submit-and-inspect-the-job) with `sbatch`. This activity has not yet been run on Frontenac; if a step fails, bring the error to the club channel.

Copy `latency.c` to the CAC as in [Meeting 05](../05-profiling-and-optimization/README.md#1-get-the-sample-onto-the-cac) and build it there. The tool `numactl` starts a program with its cores and its memory tied to the places you choose:

| You want to… | Option |
| --- | --- |
| List the node's memory regions ("nodes") and which cores belong to each | `numactl --hardware` |
| Run only on the cores of region 0 | `--cpunodebind=0` |
| Take memory only from region 0 | `--membind=0` |
| Take memory only from region 1 | `--membind=1` |

Options go before the program, for example `numactl --cpunodebind=0 --membind=0 ./latency 2048`. Submit one job that runs `./latency 2048` twice: once with cores and memory in the same region, and once with them in different regions. `sbatch --wrap="command one; command two"` runs several commands in one job; ask for 5 minutes and 6 GB of memory. Compare the two times per access.

### Where this shows up next week

False sharing is the usual reason an OpenMP loop is correct and still does not speed up, and OpenMP's `reduction` is the "keep a private copy" fix done for you. On the cluster, where each thread's memory lives becomes something you control with job settings.

## Chapter 4: Vectorization

**Why this matters:** the first three chapters were about using more cores. This one is about getting more out of each core. Every modern CPU has instructions that work on 4, 8, or 16 numbers at once, and the compiler will use them for you without being asked. It only does so when it can prove the result will be identical, and when it cannot, it says nothing and produces code that handles one number at a time. The difference is often 4 to 10 times on the loops where a scientific program spends its time. GPUs, which you will meet next week, take the same idea much further.

### One instruction, several numbers

A normal instruction adds one pair of numbers. A **SIMD** instruction (single instruction, multiple data) adds several pairs in the same amount of time, using wide registers that hold 4, 8, or 16 values side by side. Each slot is called a **lane**.

Rewriting a loop to use these instructions is called **vectorization**. The compiler tries to do it automatically at `-O2` or `-O3`. A loop that adds two arrays one element at a time becomes a loop that adds four elements per step, and takes about a quarter of the time.

The compiler will only do this when the vectorized loop is guaranteed to give exactly the same result as the original. If it is not sure, it leaves the loop alone. You find out which loops it vectorized by asking for a report.

### Main activity: get the compiler to vectorize three loops

`vectorize.c` has three short loops, in functions named `loop1`, `loop2`, and `loop3`. It times each one. As written, none of them is vectorized.

**Step 1: get a baseline.** Use `-O3` throughout this chapter:

```bash
gcc -O3 -o vectorize vectorize.c
./vectorize
```

Note the three times and the three `check` values.

**Step 2: ask the compiler what it did.** Find the flags that list vectorized and not-vectorized loops in the [toolbox](../guides/compiling-and-timing-c.md#flags-that-differ-ask-the-compiler-what-it-vectorized); they depend on whether you have GCC or Clang. Add them to the build command. The compiler prints one or more lines per loop, each starting with the file name and a line number:

| Compiler | A vectorized loop looks like | A loop left alone looks like |
| --- | --- | --- |
| Clang | `remark: vectorized loop` | `remark: loop not vectorized`, or a line saying vectorization is `not beneficial` |
| GCC | `optimized: loop vectorized` | `missed: couldn't vectorize loop` |

Open `vectorize.c`, find the line number of the `for` in each of the three functions, and match them to the report. Confirm that all three were left alone. (The report also covers the loops in `main`. One of those is vectorized, which shows you what success looks like.)

**Read this before Step 3.** These are three of the most common reasons a compiler leaves a loop alone. Each of the three loops has exactly one of them.

| Reason | Why it stops the compiler | What you can do |
| --- | --- | --- |
| The loop calls a function the compiler cannot see inside | It cannot build a several-at-once version of code it cannot see | Make the function's body visible to the loop, for example by removing whatever hides it |
| The loop adds floating-point numbers (`float` or `double`) into a single total | Floating-point arithmetic rounds after every addition, so adding in a different order can change the last digits. Vectorizing changes the order, and the compiler is not allowed to change your answer | Give permission with a flag: see "allow reordering of floating-point arithmetic" in the [toolbox](../guides/compiling-and-timing-c.md#flags-that-work-on-both-gcc-and-clang) |
| Each step needs the result of the step before | The steps cannot happen at the same time, by definition | Nothing. The loop needs a different algorithm |

**Step 3: fix loops until the report says as many as possible are vectorized.** Work out which reason applies to which loop, apply the fix, rebuild with the report flags, and run again. One loop cannot be fixed. After each fix, compare the `seconds` and `check` values with your baseline.

While you work, try to answer:

- How many times faster did each fixed loop get? The report says how many lanes it used; is the speedup more or less than that?
- One loop's `check` value changed slightly after its fix. Which one, and why does that follow from the table?
- Which loop plays the role of the serial part from Chapter 1?

### Optional: use the widest vectors your CPU has

Why bother: by default the compiler produces code that runs on any processor of the same family, including ones from 15 years ago, so it limits itself to the narrow vectors they all support. Your CPU may support vectors two or four times wider.

Find the flag for "use every instruction your own CPU supports" in the [toolbox](../guides/compiling-and-timing-c.md#flags-that-work-on-both-gcc-and-clang), add it to your fixed build from Step 3, and read the report again. Look for the width (Clang prints `vectorization width`, GCC prints the vector size in bytes; 4 bytes per `float`). Did it change, and did the times follow? On Apple Silicon Macs expect no change, since those CPUs have one vector width.

### Optional: lay out data so it can be vectorized

Why bother: SIMD instructions load several neighbouring values from memory in one go. That only works if the values you want are neighbours. How you arrange your data decides this before the compiler gets a say, and it is the single most common change made when porting code to GPUs.

`particles.c` stores each particle as a struct of six numbers and keeps an array of those structs (an **array of structs**). Its main loop only uses two of the six, `x` and `vx`, so the values it needs are spread out with four unused numbers between them.

Build it with the report flags and run it. Then change the program so that all the `x` values sit together in one array and all the `vx` values in another (a **struct of arrays**), and keep going until the `sum` is the same as before and the report says the main loop is vectorized. How much faster is it?

### Optional: vectorize a loop by hand

Why bother: when the compiler will not vectorize something, you can write the vector operations yourself. It is worth doing once to see what the compiler has been producing for you.

`axpy.c` computes `y = a * x + y` twice: once with a plain loop, and once with a loop that loads four values at a time into a vector type. The second version is missing its one line of arithmetic. Find the comment marked `Your line`, replace it and the two `(void)` lines below it, and rebuild until the output says `MATCH`.

Compare the two times. Is your hand-written version faster than the plain loop? Check the vectorization report for the plain loop before you explain the result.

### Where this shows up next week

OpenMP has a one-line way to tell the compiler a loop is safe to vectorize, including the "adding into a total" case. A GPU runs the same instruction across thousands of lanes at once, and the rules you just met (independent steps, neighbouring data) decide whether code runs well on one.

## Resources

Documentation for the tools used on this page:

- [Compiling and timing C programs](../guides/compiling-and-timing-c.md): the toolbox used throughout this page.
- [pthreads overview](https://man7.org/linux/man-pages/man7/pthreads.7.html) and [pthread_mutex_lock](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html): the thread and lock calls used in Chapter 2.
- [C atomics reference](https://en.cppreference.com/w/c/atomic): the atomic types and operations from `stdatomic.h`.
- [ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html): how the race-finding tool works and how to read its reports.
- [LLVM auto-vectorization](https://llvm.org/docs/Vectorizers.html) and [GCC developer options](https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html): the vectorization reports used in Chapter 4.
- [GCC vector extensions](https://gcc.gnu.org/onlinedocs/gcc/Vector-Extensions.html): the vector types used in `axpy.c`; Clang supports them too.
- [numactl manual page](https://man7.org/linux/man-pages/man8/numactl.8.html): the options for the Chapter 3 bonus.

Optional reading and videos:

- ["The Free Lunch Is Over"](http://www.gotw.ca/publications/concurrency-ddj.htm) (Herb Sutter, 2005): the short article on why single cores stopped getting faster and what that means for programmers. Goes with Chapter 1.
- [Multithreading Code](https://www.youtube.com/watch?v=7ENFeb-J75k) (Computerphile): a short introduction to threads and why sharing data between them is hard. Goes with Chapter 2.

  [![Watch Multithreading Code by Computerphile on YouTube](https://img.youtube.com/vi/7ENFeb-J75k/hqdefault.jpg)](https://www.youtube.com/watch?v=7ENFeb-J75k)

- [The '80s Algorithm to Avoid Race Conditions (and Why It Failed)](https://www.youtube.com/watch?v=QAzuAn3nFGo) (Core Dumped): what a race condition is and why protecting a critical section is harder than it looks. Goes with Chapter 2.

  [![Watch The '80s Algorithm to Avoid Race Conditions by Core Dumped on YouTube](https://img.youtube.com/vi/QAzuAn3nFGo/hqdefault.jpg)](https://www.youtube.com/watch?v=QAzuAn3nFGo)

- [CPU Caches and Why You Care](https://www.youtube.com/watch?v=WDIkqP4JbkE) (Scott Meyers, code::dive 2014): an hour-long talk covering cache lines, false sharing, and cache-friendly code. Goes with Chapter 3.

  [![Watch CPU Caches and Why You Care by Scott Meyers on YouTube](https://img.youtube.com/vi/WDIkqP4JbkE/hqdefault.jpg)](https://www.youtube.com/watch?v=WDIkqP4JbkE)

- [Adding Nested Loops Makes this Algorithm 120x FASTER?](https://www.youtube.com/watch?v=QGYvbsHDPxo) (DepthBuffer): speeds up a matrix multiply one step at a time. Goes with the matrix activity in Chapter 3.

  [![Watch Adding Nested Loops Makes this Algorithm 120x FASTER? by DepthBuffer on YouTube](https://img.youtube.com/vi/QGYvbsHDPxo/hqdefault.jpg)](https://www.youtube.com/watch?v=QGYvbsHDPxo)

## Answer keys

Worked answers for every activity are in the `answers` folder beside this page. Most activities tell you themselves when you have succeeded, so try each one properly first; the keys are there to check your reasoning afterwards.
