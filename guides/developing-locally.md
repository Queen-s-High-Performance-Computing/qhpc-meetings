# Developing locally

Install a C compiler on your own computer, then build and run a program with it, including one that uses OpenMP.

You do not need a cluster to compile and run code. Installing a compiler, building from the terminal, and linking to a library are core software engineering skills, and they are how most HPC code gets written and tested before it goes anywhere near a cluster.

**You can skip this guide** if you would rather build and run on the CAC, which already has a compiler. Meeting activities work there too. Connect as in [Meeting 04](../04-stream-benchmark-on-cac/README.md#1-configure-ssh-to-the-cac) and use the same build commands.

## Prerequisites

- **macOS:** Open **Terminal**.
- **Linux:** Open your **Terminal** app.
- **Windows:** Open **Windows Terminal** with **Git Bash** or **WSL**. See [Git on Windows](git-on-windows.md) if you have neither.
- [Using the Linux CLI](using-the-linux-cli.md)

## Install a compiler

Check whether you already have one:

**Bash (macOS / Linux / WSL / Git Bash):**

```bash
gcc --version
```

Expect a version line naming either **GCC** or **Clang**. They accept the same build commands, with a few differences that guides point out where they matter. On macOS, the `gcc` command runs Clang.

If the command is missing, install a compiler:

| System | Command | What it installs |
| --- | --- | --- |
| macOS | `xcode-select --install` | Apple's command-line tools, including Clang |
| Ubuntu or WSL | `sudo apt update && sudo apt install build-essential` | GCC and related build tools |
| Windows with Git Bash | `winget install --id BrechtSanders.WinLibs.POSIX.UCRT --exact` | [WinLibs](https://winlibs.com/), a build of GCC for Windows |

On Windows, close and reopen Windows Terminal after installing so Git Bash can find `gcc`, then run the check again. If it is still missing, ask in the club channel.

## Build and run a program

Make a practice directory and create a small program in it. The second command writes the lines up to `EOF` into a new file called `hello.c`:

```bash
mkdir -p ~/qhpc/practice && cd ~/qhpc/practice
cat > hello.c <<'EOF'
#include <stdio.h>

int main(void) {
    printf("Hello from a program I built myself\n");
    return 0;
}
EOF
```

Build it, then run it:

```bash
gcc -O2 -o hello hello.c
./hello
```

Expect `Hello from a program I built myself`.

| Part | Meaning |
| --- | --- |
| `gcc` | The compiler. It turns the C source file into a program the computer can run. |
| `-O2` | A flag asking the compiler to optimize. See the [flag tables](compiling-and-timing-c.md#toolbox-compiler-flags) for others. |
| `-o hello` | The name of the program to write. |
| `hello.c` | The source file to read. |
| `./hello` | Runs the program from the current directory. |

After every edit to a `.c` file, build again; the old program does not update itself. Press **Ctrl+C** to stop a program that is stuck or taking too long.

## Build a program that uses OpenMP

[OpenMP](https://www.openmp.org/) is a library for running parts of a C program on several threads. Its code does not live in your source file, so the compiler has to be told to find the library and connect your program to it. That step is called **linking**, and almost every real program needs it for some library.

Create a program that uses OpenMP:

```bash
cat > hello-omp.c <<'EOF'
#include <omp.h>
#include <stdio.h>

int main(void) {
    #pragma omp parallel
    printf("Hello from thread %d of %d\n", omp_get_thread_num(), omp_get_num_threads());
    return 0;
}
EOF
```

**Linux, WSL, Windows with Git Bash, or the CAC:** GCC comes with OpenMP. One flag turns it on and links the library:

```bash
gcc -O2 -fopenmp -o hello-omp hello-omp.c
./hello-omp
```

**macOS:** Apple's Clang does not come with the OpenMP library, so install it with [Homebrew](https://brew.sh/) and tell the compiler where it is:

```bash
brew install libomp
gcc -O2 -Xclang -fopenmp \
  -I"$(brew --prefix libomp)/include" \
  -L"$(brew --prefix libomp)/lib" -lomp \
  -o hello-omp hello-omp.c
./hello-omp
```

The macOS command spells out what `-fopenmp` does for you elsewhere: `-I` says where to find the header file `omp.h`, `-L` says where the library is stored, and `-lomp` says which library to link.

On every system, expect one `Hello from thread` line per core, in a different order each time you run it.

## Clean up

Remove the practice directory when you are done:

```bash
rm -r ~/qhpc/practice
```

## Resources

- [Compiling and timing C programs](compiling-and-timing-c.md): lookup tables for compiler flags, timing, and hardware facts.
- [GCC manual](https://gcc.gnu.org/onlinedocs/gcc/) and [Clang user's manual](https://clang.llvm.org/docs/UsersManual.html): the compilers' own documentation.
- [OpenMP specifications and reference guides](https://www.openmp.org/specifications/): the official reference.
- [GNU Make manual](https://www.gnu.org/software/make/manual/make.html) and [CMake tutorial](https://cmake.org/cmake/help/latest/guide/tutorial/index.html): build systems, the next step once a project has more than a few files.
