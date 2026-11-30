# Team 13 toolchain build. Portable across macOS clang and Linux gcc.
#
#   make           build the three tools: t13as, t13sim, t13view
#   make test      unit tests, golden-file tests, every program end to end,
#                  and the library-call check (tests/libcheck.sh)
#   make power     Program A (8^2, written in T13 assembly): the memory
#                  block in hex, binary and ASCII after every instruction
#   make fact      Program B (8!, programs/fact.c translated to fact.s):
#                  the same view
#   make recfact   Part 2 (recursive factorial): the executable in binary,
#                  then the four segments at every call, return and the end
#   make run       assemble, simulate and print every programs/*.s
#                  (build/programs/*.img .lst .trc, build/views/*.txt)
#   make check     test + run (needs tests/, which the code zip leaves out)
#   make report    the two report PDFs (needs Python 3 and Chrome)
#   make dist      the code zip for Canvas: build/dist/Team13_code.zip
#   make clean     remove build/
#
# Keep the target names (all, test, t13as, t13sim, t13view, clean) and the
# BUILD variable: CI and the README use them.

CC      ?= cc
# Warnings are errors in the repository (tests/ present, CI); in the code
# zip they are only printed, so a newer compiler cannot stop the build.
WERROR  := $(if $(wildcard tests/test_isa.c),-Werror)
CFLAGS  ?= -std=c99 -Wall -Wextra -Wpedantic $(WERROR) -O2
CPPFLAGS += -Iinclude -Isrc/asm -Isrc/sim -Isrc/view
BUILD   ?= build
PYTHON  ?= python3

COMMON_SRC := src/common/isa.c src/common/util.c
COMMON_OBJ := $(COMMON_SRC:%.c=$(BUILD)/%.o)

# Assembler library: every src/asm/*.c except the CLI (main.c).
ASM_SRC := src/asm/parse.c src/asm/symtab.c src/asm/select.c src/asm/assemble.c \
           src/asm/image.c src/asm/listing.c
ASM_OBJ := $(ASM_SRC:%.c=$(BUILD)/%.o)

# Simulator library: every src/sim/*.c except the CLI (main.c).
SIM_SRC := src/sim/load.c src/sim/cpu.c src/sim/trace.c
SIM_OBJ := $(SIM_SRC:%.c=$(BUILD)/%.o)

# Viewer library: every src/view/*.c except the CLI (main.c).
VIEW_SRC := src/view/read.c src/view/render.c
VIEW_OBJ := $(VIEW_SRC:%.c=$(BUILD)/%.o)

HEADERS := include/isa.h include/isa_ops.def include/util.h src/asm/asm.h src/sim/sim.h src/view/view.h

TESTS := $(BUILD)/test_util $(BUILD)/test_isa $(BUILD)/test_asm $(BUILD)/test_assemble $(BUILD)/test_sim $(BUILD)/test_view
TOOLS := $(BUILD)/t13as $(BUILD)/t13sim $(BUILD)/t13view

PROGRAMS    := $(wildcard programs/*.s)
PROGRAM_IMG := $(PROGRAMS:programs/%.s=$(BUILD)/programs/%.img)
VIEWS       := summary waterfall blocks loaded segments grid

.PHONY: all test check run views programs report dist clean t13as t13sim t13view power fact recfact

all: $(TOOLS)

t13as: $(BUILD)/t13as
t13sim: $(BUILD)/t13sim
t13view: $(BUILD)/t13view

$(BUILD)/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# ---- tools ------------------------------------------------------------------

$(BUILD)/t13as: src/asm/main.c $(ASM_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/asm/main.c $(ASM_OBJ) $(COMMON_OBJ) -o $@

$(BUILD)/t13sim: src/sim/main.c $(SIM_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/sim/main.c $(SIM_OBJ) $(COMMON_OBJ) -o $@

$(BUILD)/t13view: src/view/main.c $(VIEW_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/view/main.c $(VIEW_OBJ) $(COMMON_OBJ) -o $@

# ---- unit tests (not in the submission zip, which has no tests/) -------------

ifneq ($(wildcard tests/test_isa.c),)


$(BUILD)/test_util: tests/test_util.c $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_util.c $(COMMON_OBJ) -o $@

$(BUILD)/test_isa: tests/test_isa.c $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_isa.c $(COMMON_OBJ) -o $@

$(BUILD)/test_asm: tests/test_asm.c $(ASM_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_asm.c $(ASM_OBJ) $(COMMON_OBJ) -o $@

$(BUILD)/test_assemble: tests/test_assemble.c $(ASM_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_assemble.c $(ASM_OBJ) $(COMMON_OBJ) -o $@

$(BUILD)/test_sim: tests/test_sim.c $(SIM_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_sim.c $(SIM_OBJ) $(COMMON_OBJ) -o $@

$(BUILD)/test_view: tests/test_view.c $(VIEW_OBJ) $(COMMON_OBJ) $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_view.c $(VIEW_OBJ) $(COMMON_OBJ) -o $@

test: $(TESTS) $(TOOLS)
	@for t in $(TESTS); do echo "== $$t"; $$t || exit 1; done
	@echo "== tests/golden.sh"; sh tests/golden.sh $(BUILD)
	@echo "== tests/programs.sh"; CC="$(CC)" sh tests/programs.sh $(BUILD)
	@echo "== tests/libcheck_test.sh"; sh tests/libcheck_test.sh $(BUILD)
	@echo "== tests/libcheck.sh"; sh tests/libcheck.sh .

check: test run

endif

# ---- programs ---------------------------------------------------------------

# Assemble every programs/*.s into $(BUILD)/programs/<name>.img and .lst
programs: $(PROGRAM_IMG)

$(BUILD)/programs/%.img: programs/%.s $(BUILD)/t13as
	@mkdir -p $(dir $@)
	$(BUILD)/t13as $< -o $@ -l $(@:.img=.lst)

# Simulate every program and print its views into $(BUILD)/views/.
run: $(TOOLS) $(PROGRAM_IMG)
	@mkdir -p $(BUILD)/views
	@for img in $(PROGRAM_IMG); do \
	    n=$$(basename $$img .img); \
	    $(BUILD)/t13sim $$img -o $(BUILD)/programs/$$n.trc || exit 1; \
	    for v in $(VIEWS); do \
	        $(BUILD)/t13view $(BUILD)/programs/$$n.trc --$$v -o $(BUILD)/views/$$n.$$v.txt || exit 1; \
	    done; \
	done
	@echo "views: $(BUILD)/views/<program>.<view>.txt; or run: make power | make fact | make recfact"

views: run

# Run one program and print its memory to the terminal.
power fact: %: $(TOOLS) $(BUILD)/programs/%.img
	@$(BUILD)/t13sim $(BUILD)/programs/$@.img -o $(BUILD)/programs/$@.trc
	@$(BUILD)/t13view $(BUILD)/programs/$@.trc --blocks
	@echo
	@$(BUILD)/t13view $(BUILD)/programs/$@.trc --summary

recfact: $(TOOLS) $(BUILD)/programs/recfact.img
	@$(BUILD)/t13sim $(BUILD)/programs/recfact.img -o $(BUILD)/programs/recfact.trc
	@$(BUILD)/t13view $(BUILD)/programs/recfact.trc --loaded
	@echo
	@$(BUILD)/t13view $(BUILD)/programs/recfact.trc --segments
	@echo
	@$(BUILD)/t13view $(BUILD)/programs/recfact.trc --summary

# ---- report -----------------------------------------------------------------

ifneq ($(wildcard report/build.py),)
report: run
	$(PYTHON) report/build.py --build $(BUILD)
endif

# The code zip for Canvas: C sources, programs, Makefile, ReadMe and the
# views from make run; no tests, docs, report generator or CI files.
ifneq ($(wildcard dist/ReadMe.txt),)
dist: run
	rm -rf build/dist
	mkdir -p build/dist/Team13_code/output
	cp dist/ReadMe.txt Makefile build/dist/Team13_code/
	cp -R include src programs build/dist/Team13_code/
	cp $(BUILD)/views/*.txt build/dist/Team13_code/output/
	cd build/dist && zip -qrX Team13_code.zip Team13_code -x '*.DS_Store' -x '*/._*'
	@echo "zip: build/dist/Team13_code.zip ($$(unzip -l build/dist/Team13_code.zip | tail -1 | awk '{print $$2}') files)"
endif

clean:
	rm -rf $(BUILD)
