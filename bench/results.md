# GRIDE's C6747 toolchain against TI's: benchmark results

Written by `bench6x.ps1 -Record` (docs\Runtime_Design.md 10.5): each test of `bench6x.cpp` built at -O2 by
GRIDE's chain (cpp11, asm6x, lnk6x, rts6x.lib) and by TI's (cl6x, TI's linker and run-time support library),
with one memory map, and both programs run by GRIDE's sim6747. The cycles are the simulator's from main to exit;
code is the bytes of the sections that execute, data the other bytes the program loads; a ratio is GRIDE / TI,
below 1 where GRIDE's is the faster or the smaller. Tests 1-19 are the library's, 20-40 the compiler's. Every
program holds `printf` and what it needs, which is most of each one's code: the size columns compare the two
libraries' formatted output more than the test's own code.

A row's ratio counts only when the two programs printed the same check.

## 2026-11-18 15:09 the first measurement: cpp11 1.71, RTS6x 1.6, sim6747 1.4

cpp11 1.71 - C++03 with C++11 extensions; TI's TMS320C6x C/C++ Compiler v8.2.2, rts6740_elf_eh.lib; -O2

| # | Test | GRIDE cycles | TI cycles | Ratio | GRIDE code | TI code | Ratio | GRIDE data | TI data | Build s, GRIDE / TI | Same check |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 1 | printf-int | 18,209,793 | 13,239,352 | 1.38 | 36,288 | 41,632 | 0.87 | 1,122 | 1,738 | 1.9 / 2.2 | yes |
| 2 | printf-float | 13,497,481 | 3,706,356 | 3.64 | 46,624 | 41,632 | 1.12 | 1,182 | 1,730 | 1.1 / 0.9 | yes |
| 3 | printf-string | 13,877,959 | 9,201,707 | 1.51 | 36,256 | 41,600 | 0.87 | 1,163 | 1,778 | 1.5 / 1.3 | yes |
| 4 | sscanf-int | 13,679,679 | 7,210,780 | 1.90 | 78,976 | 55,008 | 1.44 | 2,437 | 1,930 | 1.1 / 1.5 | yes |
| 5 | strtod | 16,528,681 | 5,587,305 | 2.96 | 67,968 | 42,912 | 1.58 | 2,300 | 1,970 | 1.3 / 1.2 | yes |
| 6 | strtol-atoi | 7,478,370 | 4,998,909 | 1.50 | 41,408 | 42,400 | 0.98 | 1,638 | 1,786 | 1.3 / 1.0 | yes |
| 7 | memcpy-16 | 2,502,986 | 811,016 | 3.09 | 36,544 | 41,440 | 0.88 | 1,094 | 1,706 | 0.4 / 0.6 | yes |
| 8 | memcpy-4096 | 748,995 | 638,309 | 1.17 | 36,512 | 41,408 | 0.88 | 1,095 | 1,714 | 0.3 / 0.6 | yes |
| 9 | memset-memmove | 630,076 | 1,409,392 | 0.45 | 36,544 | 41,536 | 0.88 | 1,098 | 1,714 | 0.3 / 0.9 | yes |
| 10 | strings | 4,486,067 | 7,609,183 | 0.59 | 40,416 | 41,792 | 0.97 | 1,191 | 1,714 | 0.5 / 1.8 | yes |
| 11 | qsort | 12,817,482 | 5,561,634 | 2.30 | 39,872 | 42,016 | 0.95 | 1,154 | 1,714 | 0.9 / 0.9 | yes |
| 12 | malloc-free | 27,428,326 | 44,393,822 | 0.62 | 36,576 | 41,376 | 0.88 | 1,095 | 1,722 | 1.2 / 5.7 | yes |
| 13 | sin-cos | 5,775,084 | 2,818,586 | 2.05 | 57,152 | 43,584 | 1.31 | 7,403 | 1,842 | 0.6 / 0.7 | yes |
| 14 | exp-log | 4,563,310 | 4,616,051 | 0.99 | 51,456 | 42,944 | 1.20 | 6,523 | 1,810 | 0.5 / 1.0 | yes |
| 15 | sqrt-pow | 8,982,826 | 6,355,542 | 1.41 | 81,024 | 45,440 | 1.78 | 9,574 | 2,090 | 0.8 / 1.2 | yes |
| 16 | divide-int | 9,208,066 | 7,644,776 | 1.20 | 37,408 | 41,696 | 0.90 | 1,102 | 1,714 | 1.2 / 1.9 | yes |
| 17 | divide-long-long | 14,126,015 | 15,651,291 | 0.90 | 39,392 | 41,856 | 0.94 | 1,139 | 1,722 | 1.5 / 2.5 | yes |
| 18 | file-write-read | 11,217,048 | 10,031,811 | 1.12 | 43,424 | 44,960 | 0.97 | 1,300 | 1,754 | 1.0 / 1.5 | yes |
| 19 | float-single | 7,749,490 | 2,202,610 | 3.52 | 67,328 | 43,488 | 1.55 | 8,506 | 1,738 | 0.7 / 0.6 | yes |
| 20 | sieve | 3,609,178 | 1,572,912 | 2.29 | 36,704 | 41,504 | 0.88 | 1,082 | 1,706 | 0.3 / 0.7 | yes |
| 21 | dot-product-int | 1,251,527 | 87,719 | 14.27 | 36,832 | 41,440 | 0.89 | 1,091 | 1,714 | 0.4 / 0.6 | yes |
| 22 | dot-product-double | 1,131,447 | 329,584 | 3.43 | 36,960 | 42,432 | 0.87 | 1,102 | 1,722 | 0.3 / 0.8 | yes |
| 23 | matrix-multiply | 1,517,244 | 626,193 | 2.42 | 37,088 | 42,816 | 0.87 | 1,099 | 1,722 | 0.3 / 2.3 | yes |
| 24 | crc32 | 1,141,259 | 800,983 | 1.42 | 36,768 | 41,728 | 0.88 | 1,082 | 1,706 | 0.3 / 1.0 | yes |
| 25 | insertion-sort | 10,076,667 | 3,051,500 | 3.30 | 36,704 | 41,408 | 0.89 | 1,090 | 1,722 | 0.7 / 1.1 | yes |
| 26 | recursion | 2,832,259 | 1,674,366 | 1.69 | 36,320 | 41,216 | 0.88 | 1,102 | 1,730 | 0.3 / 0.6 | yes |
| 27 | byte-loops | 12,928,573 | 1,581,567 | 8.17 | 36,928 | 42,432 | 0.87 | 1,086 | 1,706 | 0.8 / 6.6 | yes |
| 28 | struct-copy | 1,683,812 | 692,263 | 2.43 | 37,024 | 41,696 | 0.89 | 1,095 | 1,722 | 0.4 / 1.1 | yes |
| 29 | polynomial-double | 10,322,350 | 12,750,921 | 0.81 | 46,688 | 41,824 | 1.12 | 1,166 | 1,722 | 0.9 / 1.7 | yes |
| 30 | bit-twiddling | 8,283,872 | 2,945,687 | 2.81 | 36,256 | 41,280 | 0.88 | 1,090 | 1,714 | 0.6 / 1.2 | yes |
| 31 | long-long-arithmetic | 1,444,039 | 846,733 | 1.71 | 36,320 | 41,312 | 0.88 | 1,095 | 1,722 | 0.3 / 0.6 | yes |
| 32 | switch-and-calls | 7,653,978 | 3,396,145 | 2.25 | 36,352 | 41,280 | 0.88 | 1,099 | 1,742 | 0.4 / 0.6 | yes |
| 33 | virtual-calls | 8,179,312 | 5,330,729 | 1.53 | 54,432 | 41,696 | 1.31 | 2,347 | 1,894 | 0.6 / 0.9 | yes |
| 34 | new-delete | 5,514,394 | 17,118,769 | 0.32 | 54,240 | 41,760 | 1.30 | 2,234 | 1,862 | 0.5 / 2.8 | yes |
| 35 | small-class-inline | 7,573,326 | 248,228 | 30.51 | 36,960 | 41,728 | 0.89 | 1,110 | 1,722 | 0.8 / 0.5 | yes |
| 36 | throw-catch | 2,071,365 | 1,999,823 | 1.04 | 53,440 | 41,472 | 1.29 | 2,079 | 1,838 | 0.3 / 0.7 | yes |
| 37 | calls-with-cleanups | 9,724,054 | 2,526,589 | 3.85 | 53,248 | 41,312 | 1.29 | 2,055 | 1,758 | 0.7 / 0.6 | yes |
| 38 | float-filter | 3,266,336 | 868,683 | 3.76 | 37,184 | 41,888 | 0.89 | 1,095 | 1,714 | 0.4 / 0.8 | yes |
| 39 | pointer-chase | 1,212,172 | 1,009,813 | 1.20 | 36,640 | 41,280 | 0.89 | 1,098 | 1,714 | 0.3 / 0.6 | yes |
| 40 | volatile-register | 23,792,208 | 336,279 | 70.75 | 36,672 | 42,016 | 0.87 | 1,102 | 1,722 | 1.3 / 0.9 | yes |

40 tests with the same check: the geometric mean of the cycle ratios 2.10, of the code-size ratios 1.01 (GRIDE / TI)

### What the first measurement shows

Every pair printed the same check, so every ratio counts. RTS6x is C++ that cpp11 compiles, so a library row
measures the compiler's code as well as the library's method.

**Where GRIDE's is the faster**: `new`/`delete` (0.32) and `malloc`/`free` (0.62) - RTS6x's heap; `memset` and
`memmove` (0.45) and the string functions (0.59) - RTS6x's hand-written assembly; a polynomial in doubles (0.81);
`long long` division (0.90); `exp` and `log` (0.99).

**Where the compiler loses most**, with what cpp11 says of it (`CPP11_DECLINES=1`, `CPP11_PIPE=1`):

| Test | Ratio | Why |
|---|---:|---|
| volatile-register | 70.7 | a function that reads or writes a volatile object is written as at -O0, the whole of it (`volatile-no-scheduler`, `Tms6747::emitFunction`): the scheduler and the register planning do not ask the qualifier. On a DSP every device register is volatile, so every driver function is compiled at -O0 - and -O0 is 3 to 6 times -O1 on the five tests measured at each level |
| small-class-inline | 30.5 | a three-double class passed and returned by value: the inliner's budget for the file is spent before its constructor and operators are reached (`inline-unit-budget-spent`), so each `+` and `*` is a call with the object in memory; cl6x keeps the three doubles in registers |
| dot-product-int | 14.3 | cl6x writes the loop with `DOTP2`, four products a cycle, in the loop buffer; cpp11's pipeliner takes one element every four cycles (II=4) |
| byte-loops | 8.2 | the swap loop's bound is written in the loop and the case loop has a branch inside: neither is pipelined |
| calls-with-cleanups | 3.9 | a destructor is not inlined into a function with a landing pad (`inline-callee-noexcept`, `inline-callee-landing-pad`) |
| float-filter | 3.8 | a five-term filter over floats: "no schedule under four fifths of the 51-cycle iteration", so it is left as written |
| insertion-sort | 3.3 | a branch inside the inner loop; and -O2 (10.08 M cycles) is slower than -O1 (8.67 M) here - the one test where the higher level loses |
| bit-twiddling, struct-copy, matrix-multiply, sieve, switch-and-calls | 2.3 to 2.8 | loops cl6x pipelines and cpp11 does not (a label or a branch inside, no schedule short enough), or not as tightly (the matrix's inner loop at II=15); a callee with a switch is not inlined (`inline-callee-label-or-switch`) |

At par or near it: `throw` and `catch` (1.04), a pointer chase (1.20), CRC-32 (1.42), virtual calls (1.53).
cl6x reassociates floating-point sums by default (`--fp_reassoc=on`), which is how its double dot product takes
two cycles an element; cpp11 keeps the order the program wrote.

**Where the library loses most**: `printf` of doubles (3.6) and `strtod` (3.0) - RTS6x converts exactly at every
precision, and TI's does not: its `%.17g` of 6.02214076e23 prints `6.0221407599999976e+23` where the double is
6.0221407599999999e+23, and it rounds an exact half away from zero where RTS6x and the UCRT round to even. The
exactness is kept; what it costs at the common precisions is the thing to mend. Single-precision `sqrt` and `sin`
(3.5) go through the double functions (`<cmath>`'s `float` overloads convert and call them). A 16-byte `memcpy`
(3.1), `qsort` (2.3), `sin` and `cos` (2.1), `sscanf` (1.9), `printf` of integers and strings (1.4, 1.5) and
`strtol` (1.5) have not been looked into yet: how much is the method and how much the compiler's code is open.

**Size**: a program that only prints is 36 KB of code with RTS6x and 41 KB with TI's. The C++ tests that have a
virtual destructor, `new` or a `throw` are 53 to 54 KB with RTS6x and 41 to 42 KB with TI's: about 17 KB of
unwinder and type information comes in whole. The math functions cost more too (`pow`: 81 KB against 45 KB,
with 9.5 KB of tables against 2 KB), and `sscanf` 79 KB against 55 KB. `getenv` alone is 5.8 KB in RTS6x.

**The tools' own speed**: GRIDE's chain (cpp11, asm6x, lnk6x) builds the 40 programs in 27 s, TI's (cl6x and
its linker) in 53 s.

**Not yet explained**: the design record's six kernels of 2026-10-05 (cpp11 1.5; `fib`, `hash`, `isort`, `matmul`,
`sieve`, `virt`) stood at 0.76 to 1.20 of the same cl6x 8.2.2 at -O2, counted as `cycle.Total` on TI's own
simulator. The like tests here stand at 1.5 to 3.3. The kernels are not the same sources (those are not in this
repository), and the count is not the same count. cpp11 has lost no speed since 29 October: 1.34 of that day,
the oldest build on this machine, gives 1.71's cycles to the cycle on eight of the compiler's tests (20, 21, 23,
25, 26, 27, 33, 35), assembled, linked and run by today's tools. What stood between 1.5 and 1.34 cannot be run
here; the kernels' sources, or TI's simulator beside sim6747 on one program, would settle the rest.

## 2026-11-18 16:44 cpp11 1.72: a function that touches a volatile object keeps its -O

cpp11 1.72 - C++03 with C++11 extensions; TI's TMS320C6x C/C++ Compiler v8.2.2, rts6740_elf_eh.lib; -O2

| # | Test | GRIDE cycles | TI cycles | Ratio | GRIDE code | TI code | Ratio | GRIDE data | TI data | Build s, GRIDE / TI | Same check |
|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 1 | printf-int | 18,209,793 | 13,239,352 | 1.38 | 36,288 | 41,632 | 0.87 | 1,122 | 1,738 | 1.8 / 2.3 | yes |
| 2 | printf-float | 13,497,481 | 3,706,356 | 3.64 | 46,624 | 41,632 | 1.12 | 1,182 | 1,730 | 1.1 / 0.9 | yes |
| 3 | printf-string | 13,877,959 | 9,201,707 | 1.51 | 36,256 | 41,600 | 0.87 | 1,163 | 1,778 | 1.5 / 1.3 | yes |
| 4 | sscanf-int | 13,679,679 | 7,210,780 | 1.90 | 78,976 | 55,008 | 1.44 | 2,437 | 1,930 | 1.1 / 1.5 | yes |
| 5 | strtod | 16,528,681 | 5,587,305 | 2.96 | 67,968 | 42,912 | 1.58 | 2,300 | 1,970 | 1.3 / 1.2 | yes |
| 6 | strtol-atoi | 7,478,370 | 4,998,909 | 1.50 | 41,408 | 42,400 | 0.98 | 1,638 | 1,786 | 1.2 / 1.0 | yes |
| 7 | memcpy-16 | 2,502,986 | 811,016 | 3.09 | 36,544 | 41,440 | 0.88 | 1,094 | 1,706 | 0.4 / 0.6 | yes |
| 8 | memcpy-4096 | 748,995 | 638,309 | 1.17 | 36,512 | 41,408 | 0.88 | 1,095 | 1,714 | 0.3 / 0.6 | yes |
| 9 | memset-memmove | 630,076 | 1,409,392 | 0.45 | 36,544 | 41,536 | 0.88 | 1,098 | 1,714 | 0.3 / 0.9 | yes |
| 10 | strings | 4,486,067 | 7,609,183 | 0.59 | 40,416 | 41,792 | 0.97 | 1,191 | 1,714 | 0.5 / 1.7 | yes |
| 11 | qsort | 12,817,482 | 5,561,634 | 2.30 | 39,872 | 42,016 | 0.95 | 1,154 | 1,714 | 0.9 / 0.9 | yes |
| 12 | malloc-free | 27,428,326 | 44,393,822 | 0.62 | 36,576 | 41,376 | 0.88 | 1,095 | 1,722 | 1.2 / 5.6 | yes |
| 13 | sin-cos | 5,775,084 | 2,818,586 | 2.05 | 57,152 | 43,584 | 1.31 | 7,403 | 1,842 | 0.5 / 0.7 | yes |
| 14 | exp-log | 4,563,310 | 4,616,051 | 0.99 | 51,456 | 42,944 | 1.20 | 6,523 | 1,810 | 0.5 / 1.0 | yes |
| 15 | sqrt-pow | 8,982,826 | 6,355,542 | 1.41 | 81,024 | 45,440 | 1.78 | 9,574 | 2,090 | 0.8 / 1.2 | yes |
| 16 | divide-int | 9,208,066 | 7,644,776 | 1.20 | 37,408 | 41,696 | 0.90 | 1,102 | 1,714 | 1.1 / 1.8 | yes |
| 17 | divide-long-long | 14,126,015 | 15,651,291 | 0.90 | 39,392 | 41,856 | 0.94 | 1,139 | 1,722 | 1.5 / 2.3 | yes |
| 18 | file-write-read | 11,217,048 | 10,031,811 | 1.12 | 43,424 | 44,960 | 0.97 | 1,300 | 1,754 | 1.0 / 1.5 | yes |
| 19 | float-single | 7,749,490 | 2,202,610 | 3.52 | 67,328 | 43,488 | 1.55 | 8,506 | 1,738 | 0.7 / 0.6 | yes |
| 20 | sieve | 3,609,178 | 1,572,912 | 2.29 | 36,704 | 41,504 | 0.88 | 1,082 | 1,706 | 0.4 / 0.7 | yes |
| 21 | dot-product-int | 1,251,527 | 87,719 | 14.27 | 36,832 | 41,440 | 0.89 | 1,091 | 1,714 | 0.4 / 0.6 | yes |
| 22 | dot-product-double | 1,131,447 | 329,584 | 3.43 | 36,960 | 42,432 | 0.87 | 1,102 | 1,722 | 0.3 / 0.7 | yes |
| 23 | matrix-multiply | 1,517,244 | 626,193 | 2.42 | 37,088 | 42,816 | 0.87 | 1,099 | 1,722 | 0.3 / 2.3 | yes |
| 24 | crc32 | 1,141,259 | 800,983 | 1.42 | 36,768 | 41,728 | 0.88 | 1,082 | 1,706 | 0.3 / 1.0 | yes |
| 25 | insertion-sort | 10,076,667 | 3,051,500 | 3.30 | 36,704 | 41,408 | 0.89 | 1,090 | 1,722 | 0.6 / 1.0 | yes |
| 26 | recursion | 2,832,259 | 1,674,366 | 1.69 | 36,320 | 41,216 | 0.88 | 1,102 | 1,730 | 0.3 / 0.5 | yes |
| 27 | byte-loops | 12,928,573 | 1,581,567 | 8.17 | 36,928 | 42,432 | 0.87 | 1,086 | 1,706 | 0.8 / 6.6 | yes |
| 28 | struct-copy | 1,683,812 | 692,263 | 2.43 | 37,024 | 41,696 | 0.89 | 1,095 | 1,722 | 0.4 / 1.1 | yes |
| 29 | polynomial-double | 10,322,350 | 12,750,921 | 0.81 | 46,688 | 41,824 | 1.12 | 1,166 | 1,722 | 0.8 / 1.7 | yes |
| 30 | bit-twiddling | 8,283,872 | 2,945,687 | 2.81 | 36,256 | 41,280 | 0.88 | 1,090 | 1,714 | 0.6 / 1.1 | yes |
| 31 | long-long-arithmetic | 1,444,039 | 846,733 | 1.71 | 36,320 | 41,312 | 0.88 | 1,095 | 1,722 | 0.3 / 0.6 | yes |
| 32 | switch-and-calls | 7,653,978 | 3,396,145 | 2.25 | 36,352 | 41,280 | 0.88 | 1,099 | 1,742 | 0.4 / 0.6 | yes |
| 33 | virtual-calls | 8,179,312 | 5,330,729 | 1.53 | 54,432 | 41,696 | 1.31 | 2,347 | 1,894 | 0.6 / 0.9 | yes |
| 34 | new-delete | 5,514,394 | 17,118,769 | 0.32 | 54,240 | 41,760 | 1.30 | 2,234 | 1,862 | 0.4 / 2.7 | yes |
| 35 | small-class-inline | 7,573,326 | 248,228 | 30.51 | 36,960 | 41,728 | 0.89 | 1,110 | 1,722 | 0.7 / 0.5 | yes |
| 36 | throw-catch | 2,071,365 | 1,999,823 | 1.04 | 53,440 | 41,472 | 1.29 | 2,079 | 1,838 | 0.3 / 0.7 | yes |
| 37 | calls-with-cleanups | 9,724,054 | 2,526,589 | 3.85 | 53,248 | 41,312 | 1.29 | 2,055 | 1,758 | 0.7 / 0.6 | yes |
| 38 | float-filter | 3,266,336 | 868,683 | 3.76 | 37,184 | 41,888 | 0.89 | 1,095 | 1,714 | 0.4 / 0.8 | yes |
| 39 | pointer-chase | 1,212,172 | 1,009,813 | 1.20 | 36,640 | 41,280 | 0.89 | 1,098 | 1,714 | 0.3 / 0.6 | yes |
| 40 | volatile-register | 3,453,541 | 336,279 | 10.27 | 36,416 | 42,016 | 0.87 | 1,102 | 1,722 | 0.3 / 0.9 | yes |

40 tests with the same check: the geometric mean of the cycle ratios 2.00, of the code-size ratios 1.01 (GRIDE / TI)

### What changed with 1.72

One row: `volatile-register`, 23,792,208 cycles to 3,453,541 - 70.7 times TI's to 10.3 - and the geometric mean
with it, 2.10 to 2.00. Every other row has the cycles and the bytes it had, to the cycle: the change reaches only a
function that touches a volatile object. The builds took 27 s against TI's 54 s.

What is left of the row: cpp11 keeps a loop that holds a volatile access as written, 21 cycles a turn, where cl6x
puts it in the loop buffer at 2 cycles a turn with the load still made every turn. A loop the pipeliner could
take without reading ahead of the turn it is in - which is what it must not do to a volatile object - is the next
step for this row. c90, whose C6000 code goes through the same scheduler, still writes a function that may touch
volatile storage unscheduled: its types do not carry the qualifier, so it wants its own way of marking.
