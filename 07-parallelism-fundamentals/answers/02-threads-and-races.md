# Answers: Chapter 2, Threads and races

Numbers below were measured on one laptop (Apple M1, 8 cores, Clang). Yours will differ; compare the shape of the result, not the digits.

## Main activity

### Step 1: see that it hides

`./race 100 2 50 0` failed between 0 and 6 runs out of 10 on the test laptop, changing from one batch of 10 to the next. That variation is the point: the same program with the same inputs gives different results, which never happens in a program with one thread.

### Step 2: make it fail 10 out of 10

Changing one knob from the starting settings `100 2 50 0`:

| Change | Settings | Failures out of 10 |
| --- | --- | --- |
| Fewer accounts | `2 2 50 0` | 0 |
| More threads | `100 8 50 0` | 8 |
| More transfers | `100 2 1000 0` | 10 |
| More spin | `100 2 50 100000` | 10 |

**Which knob works with the smallest change?** Transfers or spin. Both make the threads spend more time running at the same moment.

**Why did 50 transfers pass so often?** Starting a thread takes far longer than 50 transfers do. The first thread is usually finished before the second one begins, so the two never overlap and there is no one to race with. This is also why fewer accounts did nothing on its own: two threads that never run at the same time cannot collide, however few accounts there are. A race needs both overlap in time and overlap in data.

**Is money lost or created?** Both. Six runs of `./race 100 8 100000 0` gave drifts of -3172, +7361, -89, -1704, -2094, and -1066. When a store wipes out a withdrawal, money appears; when it wipes out a deposit, money vanishes.

### Step 3: the fix

```c
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
```

```c
pthread_mutex_lock(&lock);

long src_bal = balances[src];
spin(t->spin_units);
balances[src] = src_bal - amount;

long dst_bal = balances[dst];
spin(t->spin_units);
balances[dst] = dst_bal + amount;

pthread_mutex_unlock(&lock);
```

Every read of a balance and the write that follows it must be inside the same critical section. With this in place, settings that failed 10 out of 10 fail 0 out of 10, including with a large spin, because the lock removes the window instead of narrowing it.

Two variations are worth understanding:

- **Two smaller critical sections**, one around the three source lines and one around the three destination lines, also keep the final total correct. Between them, the money has left one account and not yet arrived in the other, so another thread could see a total that is temporarily short. Whether that matters depends on whether anything reads the total mid-run.
- **Locking only the writes** (`balances[src] = ...`) fixes nothing. The stale value was read before the lock was taken.

### Step 4: what the fix cost

| Version | `time ./race 100 8 1000000 0`, real |
| --- | --- |
| No lock (wrong) | about 0.1 s |
| One lock (correct) | about 0.7 s |

The locked version was about seven times slower on the test laptop. Eight threads now take turns on one lock, so the transfers run one at a time, and the threads also spend time going to sleep and waking up. Look at the `sys` line of `time`: it jumps, because waiting on a lock involves the operating system.

## Optional: let a tool find the race

The flag is `-fsanitize=thread -g`:

```bash
gcc -O2 -g -pthread -fsanitize=thread -o race race.c
./race 100 2 50 0
```

On the test laptop this printed four `WARNING: ThreadSanitizer: data race` reports followed by `TOTAL HELD`. The tool does not wait for the total to go wrong; it reports any two unprotected accesses to the same memory from different threads, whether or not they happened to collide on this run.

The reports name lines in `worker`: the reads `long src_bal = balances[src];` and `long dst_bal = balances[dst];`, and the writes `balances[src] = ...` and `balances[dst] = ...`. Each report pairs an access in one thread with a write in another.

With the lock restored, the same build prints only the `TOTAL HELD` line.

## Optional: is there something cheaper than a lock?

**Step 1.** `./counter 1000 2` was `CORRECT` 10 times out of 10 on the test laptop, for the same reason as the bank: 1000 additions finish before the second thread starts. At `10000` it was wrong about half the time, and at `100000` every time.

**Step 2.** Either of these works:

```c
atomic_counter++;
```

```c
atomic_fetch_add(&atomic_counter, 1);
```

**Step 3.** Measured with `2000000` adds per thread:

| Threads | Mutex | Atomic |
| --- | --- | --- |
| 1 | 0.018 s | 0.035 s |
| 2 | 0.071 s | 0.065 s |
| 8 | 0.46 s | 0.63 s |

On this laptop the mutex won at 8 threads, the opposite of the textbook claim. Other computers, especially x86 ones, often show the atomic winning clearly. Neither result is wrong. An atomic add still forces every core to take turns owning the piece of memory the counter lives in (Chapter 3 explains why), and how expensive that is compared with a lock depends on the CPU and the operating system's lock. The lesson is that "which is faster" is a question you answer by measuring on the machine you care about.

Both are far slower than the unprotected version (about 0.014 s at 8 threads), which is fast because it is not doing the work correctly.

## Optional: freeze a program with two locks

`first` locks A then B. `second` locks B then A. Each takes its first lock, pauses, and then waits for a lock the other is holding. Neither will ever let go, because each releases only after getting both.

The fix is to make `second` take the locks in the same order as `first`:

```c
pthread_mutex_lock(&lock_a);
printf("second: holding A, waiting for B\n");
usleep(100000);
pthread_mutex_lock(&lock_b);
```

Now whichever thread gets A first will also get B, finish, and release both; the other simply waits its turn for A.

**The rule:** every thread takes locks in the same order, everywhere in the program.

This connects back to the bank. Giving each account its own lock would let transfers on different accounts run at the same time, which is faster than one global lock. But a transfer from account 3 to account 7 and a transfer from 7 to 3 would then lock in opposite orders, which is this deadlock. The standard fix is the rule above: always lock the lower-numbered account first.
