# Submission check

Both project parts are due **Sat 2026-12-05 11:59 PM PT**, one submission per
team. These three files in `report/` are exactly what we upload:

| Canvas assignment | Upload |
|---|---|
| CPU Design | `report/Team13_Part1_CPU_Design.pdf` + `report/Team13_code.zip` |
| Program Layout & Execution | `report/Team13_Part2_Program_Layout.pdf` + `report/Team13_code.zip` |

Please check them and say OK, or say what to change, before anyone uploads.

## 0. Get the latest main

`main` was rewritten on Nov 30 (no code changed). Do this instead of
`git pull`, which could merge the old `main` back in:

```sh
git fetch origin
git checkout main
git reset --hard origin/main    # only if you have no unpushed work on main
```

A branch you made from `main` before Nov 30: `git rebase origin/main` on it
(git drops the old commit, since the same change is already on `main`).

## 1. Your contributions paragraph and your AI-use line

Part 1 page 11 and Part 2 page 10, "Team member contributions". Check that the
sentences about you are right. Any of us may be asked to explain any part of
the code.

The last page of both PDFs, "Use of AI tools" (unnumbered, after Part 1 page
23/23 and Part 2 page 10/10), says which AI tools each of us used and for
what. It is the only place
the submission declares AI use. Check that your line is right; the text is in
`ai_page()` in `report/build.py`.

## 2. The code zip builds and runs from scratch

Start in the repository folder:

```sh
R=$PWD          # the repository folder, used again in steps 3 and 4
cd /tmp && rm -rf Team13_code && unzip -q "$R/report/Team13_code.zip"
cd Team13_code
make            # builds build/t13as, build/t13sim, build/t13view; expect no warnings
make power      # summary at the end:  0100 result     0000 -> 0040  (64)
make fact       #                      0100 result     0000 -> 9D80  (40320)
make recfact    #                      0180 HEAP       0000 -> 0078  (120)
```

`make power` and `make fact` print the memory block in hex, binary and ASCII
after loading and after every instruction. `make recfact` prints the
executable as loaded (binary, hex, decoded) and the four segments at every
call, every return and the end.

## 3. The repository tests

```sh
cd "$R"
make test       # every suite "0 failed", golden and programs pass, libcheck passes
```

(In the unzipped folder `make test` only says "Nothing to be done": the zip
has no tests.)

## 4. The files are the ones on main

```sh
cd "$R"
shasum -a 256 report/Team13_*      # Linux: sha256sum report/Team13_*
```

```
12aecf314bdf24cf00e3080e8f798227d31a54ed01dcdd5984ada6a4c473b054  report/Team13_code.zip
a62e4cdb1eceedb9dfda78958de26f8b41781b30def0367d7b8e93b79a478617  report/Team13_Part1_CPU_Design.pdf
40814d7d99b01f80d5ec418083a485753ba427041471ee64f8c37e1230c00635  report/Team13_Part2_Program_Layout.pdf
```

`make dist` and `make report` rebuild these files from the code into `build/`
(`build/dist/Team13_code.zip`, `build/report/*.pdf`). A rebuilt file has new
dates inside (and the PDF title page has the build date), so its checksum
differs; upload the committed files in `report/`.

## What the course asks for, and where it is

From the "Project code submission" announcement (Nov 25) and both
assignments as edited on Nov 28.

| Requirement | Where |
|---|---|
| Code in C; no library functions except for printing | Own helpers in `src/common/util.c`; `tests/libcheck.sh` (part of `make test`) fails on any other library call in `src/`, `include/` or `programs/`. The tools also read the program files with `fopen`/`fgetc`/`fread`/`fclose`/`ferror`; whether that counts as allowed I/O is an open question for the instructor. |
| Memory in binary and ASCII, the whole block after every instruction | `make power`, `make fact`; Part 1 Appendix A (p. 12) and B (p. 14) |
| One program in assembly, one in C translated to assembly | `programs/power.s` (8^2); `programs/fact.c` and `programs/fact.s` (8!) |
| Recursive C program; executable in memory, coded in binary; four segments at each call and at the end | `programs/recfact.c` and `.s`; `make recfact`; Part 2 sections 3 and 4 |
| Zip of the code with a short ReadMe on how to compile and run | `report/Team13_code.zip` (`make dist`): `ReadMe.txt`, `Makefile`, `include/`, `src/`, `programs/`, `output/` |
| PDF: title page with names, pages numbered ##/##, captions, no long prose | both PDFs |
| A separate page with each member's contribution, two to three sentences each | Part 1 p. 11, Part 2 p. 10 |
