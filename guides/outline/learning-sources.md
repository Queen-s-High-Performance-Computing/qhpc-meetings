> [!WARNING]
>This is just a club learning guide. You’re responsible for how you spend your time, so use your judgment and don’t let this stuff get in the way of your courses. 

I’m not a QHPC exec, and I don’t represent Queen’s University.

# Club resources and project ideas and motivation

I haven’t done all of these, but I’ll be working toward them over the break and during rest of the year. The aim of this list is to build on what you learn in school, help you contribute to the club’s projects, and increase your odds of getting an internship. It’s in your best interest to do these for those reasons. The more prestige the club has (driven by member competency), the better the sponsors we get and the better our odds of getting a job. :)

If you’re in first year, pick one area that interests you and one small project. The hours I mention are my own, and you don’t need to hit and rating on CF before you start building.

By the nature of this document there are a bunch of asterisk and exceptions for your specific case, I'm trusting you to make those judgments for yourself.

## Recommended background

There are no technical prerequisites, but I **strongly recommend** some knowledge of C/C++/Rust, OS basics, and material from ELEC 278 and 271 (all self teachable, but the resources below are a touch more advanced, you should ask a ai to tell you what you are missing).

Please aim to reach a Codeforces (CF) rating of at least **1400** as a rough goal while you are at the club. Everyone starts at the beginning and it doesn't matter if you can't solve a lc easy yet. Google what 1400 cf entails. Most second-year students in Apple or Comp E who are so inclined should be capable of doing this.

## Resources I’ve used and can vouch for

- Everything on the last slide of my presentation (see GitHub), excluding CAQA.
- *SystemVerilog for Verification* — I read the whole thing.
- *Computer Organization and Design (RISC-V)* — I read the whole thing.
- *Advanced Digital Design with Verilog* — I skipped the Verilog chapters because I have a SystemVerilog book. Chapters 9, 10, 1, 2, 3, and 4 are all very good, and the rest are worth skimming.
- *Rust for Rustaceans* — I read the whole thing. It’s advanced, but very, very good, with lots of transferable concepts.
- Chapters 0–20 of LearnCpp.
- Pretty much every Rust resource you can think of.

I plan to cover everything marked with an asterisk (\*) completely. Unless I say otherwise, I take notes, review them periodically, and then find as many problem sets **with answers** as I can. I quiz myself and try to solve them on my own.

A lot of the stuff below builds “boring” background knowledge. I understand the popular advice to “just build and have AI explain it to you.” I think you’ll have a much easier time with that approach if you have at least **some** academic knowledge of what you’re trying to make.

In my opinion, AI can be a crutch in this context. You should really try to do it yourself before you ask AI. If you’ve spent over an hour on a problem and have gotten no where, whether it’s debugging, LeetCode, or design, then yes, you can ask. Just make sure you write down the explanation. AI explanations tend to make sense in the moment, but you forget them quickly.

## Resources I’m currently going through

- **CAQA** \* — Chapters 1 and 4 and Appendices A and C.
- **CLRS** — Use this for whatever you missed during DSA and whatever you need to get through CF problems.
- *Algorithm Design* — Same as CLRS. Use it to fill in gaps from DSA and work through CF problems.
- **OSTEP** \* and the **xv6 book** \* — Read both and do the accompanying labs. The books are short, but reading the kernel source code is the most important part.
- *The Art and Craft of Problem Solving* \* — Kinda fun and sorta useful, depending on your high school education.
- *Introduction to Counting & Probability* \* — Also kinda fun and sorta useful, depending on your high school education.
- *RTL Synthesis with SystemVerilog* \* — I’m halfway through. So far, it’s very good.

## Resources I plan to go through

- *Reconfigurable Computing* \*
- *Modern Superscalar Design* — I’m not too sure how much to cover.
- Modern C++ — Any of the popular books. I’m not sure which one yet.

This is by no means an exhaustive list. There are a bunch of books I’ve either skimmed or just haven’t mentioned. You’ll have to ask your favorite AI for recommendations.

## Repetition and practice

All of this learning will go away without repetition and practice. You can get that practice in one of two ways.

1. Have Anki quiz you on everything you’ve learned. This works to an extent, but I don’t advise it.
2. Build a project that burns the concept into your head. This is the approach I prefer.

You’ll have to come up with projects yourself, but here are a few you can try.

### C++/Rust

- An async or multithreaded SPSC queue. I did this one, and it wasn’t so bad.
- An async or multithreaded MPMC queue.
- A web server with a thread pool. I did this one, and it wasn’t so bad.
- A shell. I did this one, and it wasn’t so bad.
- A language server (LSP).

### FPGA

Learn SystemVerilog really well and understand how a simulator works. For example, you should know off the top of your head what data type and connection type a module input port defaults to. On the simulation side, you should know what UVM is and roughly how it works, how the scheduler works, and what DPI-C is and how to use it.

- **RISC-V CPU** — This should be a given. Ideally, you’d get it to boot Linux, but that involves a TLB and other stuff, so it’s up to you. I made the CPU, but only in simulation and without a TLB. It was pipelined and actually worked review my gh or presentation for more info.
- **Tomasulo scheduler** — Niche, but I’m currently learning about this.
- **A data pipeline (your choice of application) with HL and PL transfers, CDC, and I/O** — This is probably the best project of the bunch. I’m currently working on this.

If anyone wants to do something with **Tiny Tapeout**, please bring proposals to the execs (NOT ME). The club is doing all of these projects to some extent, please make it known that you are interested and the execs/other members should connect you.

You can find the projects I’ve done at  [maximfaber.com](https://maximfaber.com) .

For context, I’m in CMPE (2nd year), so all of the resources here complement my major. Studying this stuff usually helps me in my courses. During the regular semester, I spend anywhere from 1 to 8 hours a day studying this stuff. During exams, I don’t really do much of it.

If you’re in first year, don’t be intimidated. There’s this idea that school should teach you everything. While school will expose you to a lot of subjects you might never have thought to look into yourself, I think the primary point of uni is to give you formal/social recognition for reaching a basic level of competence. That means you can (and should) study everything on this list on your own. As I said in the first paragraph, it’s in your best interest to do so (assuming you’re in EE, CMPE, or Apple Comp).

© 2026 Maxim Faber. The original text of this guide is licensed under
[MIT License](https://opensource.org/license/mit).
