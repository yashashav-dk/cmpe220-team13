T13 - CMPE 220 Team 13 project code
A 16-bit CPU of our own design, with its assembler, simulator and memory viewer, in C.
Team 13: Manoj Konda, Sai Karan Akula, Yashashav Devalapalli Kamalraj

NEEDS
  a C99 compiler (cc, gcc or clang) and make; macOS or Linux

BUILD
  make                build/t13as (assembler), build/t13sim (simulator), build/t13view (viewer)

RUN
  make power          Program A: 8^2 written in T13 assembly (programs/power.s).
                      Prints the memory block in hex, binary and ASCII after every instruction.
  make fact           Program B: 8! written in C (programs/fact.c), translated by hand
                      to T13 assembly (programs/fact.s). Same memory view.
  make recfact        Part 2: recursive factorial, main + fact(n) (programs/recfact.c, .s).
                      Prints the executable as loaded (binary, hex, decoded), then the four
                      segments (Text, Data, Heap, Stack) at every call, every return and the end.
  make run            All three programs, every view, into build/views/<program>.<view>.txt
  make clean          Remove build/
  Some lines are up to 136 characters wide: widen the terminal, or page the
  output with  make recfact | less -S  (arrow keys scroll, q quits).

EXPECTED RESULTS (in the summary at the end of each run)
  make power          0100 result     0000 -> 0040  (64)
  make fact           0100 result     0000 -> 9D80  (40320)
  make recfact        0180 HEAP       0000 -> 0078  (120)    fact(5), stored in a Heap word

SAME C, NATIVE (the C programs give the same result without the simulator)
  cc programs/fact.c -o fact && ./fact         result=40320
  cc programs/recfact.c -o rf && ./rf          *result=120

ONE TOOL AT A TIME
  build/t13as programs/power.s -o power.img -l power.lst     assemble: memory image + listing
  build/t13sim power.img -o power.trc                         run: execution trace
  build/t13view power.trc --blocks                            memory after every instruction
  other views: --summary --waterfall --grid --loaded --segments

FILES
  src/asm/      assembler t13as        src/sim/     simulator t13sim
  src/view/     viewer t13view         src/common/  instruction codec, own string helpers
  include/      ISA definition (isa_ops.def is the encoding table)
  programs/     power.s, fact.c + fact.s, recfact.c + recfact.s
  output/       the views from make run, already generated

LIBRARY CALLS
  The C code calls no library function except printing (fprintf, snprintf,
  vsnprintf, fputs, fputc). The three tools also use files (fopen, fgetc,
  fread, ferror, fclose) only to pass the program from one tool to the next:
  each reads its input file and writes its output file, .s -> .img -> .trc.
  The example programs (programs/*.c) use printf only.

Full repository (design notes, tests, report generator):
https://github.com/yashashav-dk/cmpe220-team13 (not needed to build or run).
