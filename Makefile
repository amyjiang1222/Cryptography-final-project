CXX = g++
OPT ?= -O0
SUPPORTED_OPT := -O0 -O1 -O2 -O3 -Os
ifneq ($(words $(OPT)),1)
$(error OPT 必須是單一最佳化選項，例如 -O0)
endif
ifeq ($(filter $(OPT),$(SUPPORTED_OPT)),)
$(error OPT 僅支援 $(SUPPORTED_OPT))
endif

BASE_FLAGS := -std=c++17 -Wall -Wextra -Wpedantic
COMPILE_FLAGS := $(BASE_FLAGS) $(CPPFLAGS) $(CXXFLAGS) $(OPT) -fno-lto -Iinclude
BUILD := build/research/$(patsubst -%,%,$(OPT))
PROGRAM := $(BUILD)/kyberslash
TEST := $(BUILD)/test_kyber_ops
TIMER := $(BUILD)/timer_check
KTIMING := $(BUILD)/kyber_timing
OPT_NAME := $(patsubst -%,%,$(OPT))

CORE_OBJECTS := $(addprefix $(BUILD)/src/,kyber_ops.o verification.o)
PROGRAM_OBJECTS := $(CORE_OBJECTS) $(BUILD)/src/main.o
TEST_OBJECTS := $(CORE_OBJECTS) $(BUILD)/tests/test_kyber_ops.o
TIMER_OBJECTS := $(addprefix $(BUILD)/tools/,timer_check.o public_integer_add.o)
KTIMING_OBJECTS := $(BUILD)/tools/kyber_timing.o $(BUILD)/src/kyber_ops.o

.PHONY: all test run correctness timer-check kyber-timing clean FORCE
all: $(PROGRAM)

$(BUILD)/.flags: FORCE
	@mkdir -p '$(@D)'
	@printf '%s\n' '$(CXX) $(COMPILE_FLAGS) $(LDFLAGS) $(LDLIBS)' > '$@.tmp'
	@if cmp -s '$@.tmp' '$@'; then rm -f '$@.tmp'; else mv -f '$@.tmp' '$@'; fi

$(BUILD)/%.o: %.cpp $(BUILD)/.flags
	@mkdir -p '$(@D)'
	$(CXX) $(COMPILE_FLAGS) -MMD -MP -c $< -o $@

$(PROGRAM): $(PROGRAM_OBJECTS)
	$(CXX) $(LDFLAGS) -fno-lto $^ $(LDLIBS) -o $@

$(TEST): $(TEST_OBJECTS)
	$(CXX) $(LDFLAGS) -fno-lto $^ $(LDLIBS) -o $@

$(TIMER): $(TIMER_OBJECTS)
	$(CXX) $(LDFLAGS) -fno-lto $^ $(LDLIBS) -o $@

$(KTIMING): $(KTIMING_OBJECTS)
	$(CXX) $(LDFLAGS) -fno-lto $^ $(LDLIBS) -o $@

test: $(TEST) $(PROGRAM)
	./$(TEST)
	@set -eu; for operation in --decode --compress4; do \
		for invalid in -1 3329 100junk; do \
			status=0; ./$(PROGRAM) "$$operation" "$$invalid" >/dev/null 2>&1 || status=$$?; \
			if [ "$$status" -ne 1 ]; then \
				printf '預期 %s 拒絕 %s 並回傳 1，實際回傳 %s\n' "$$operation" "$$invalid" "$$status" >&2; \
				exit 1; \
			fi; \
		done; \
	done
	@printf '通過：Decode 和 Compress4 各拒絕 3 組非法 CLI 輸入。\n'

run: $(PROGRAM)
	./$(PROGRAM)

correctness: $(PROGRAM)
	@mkdir -p results
	./$(PROGRAM) --verify --csv results/correctness_results.csv

timer-check: $(TIMER)
	@mkdir -p results/clock_check
	./$(TIMER) results/clock_check/timing_raw.csv $(OPT)
	@{ printf 'local_time='; TZ=Asia/Taipei date -Iseconds; \
	   printf 'system='; uname -srmo; \
	   sed -n 's/^PRETTY_NAME=/distribution=/p' /etc/os-release; \
	   printf 'wsl_distro=%s\n' "$${WSL_DISTRO_NAME:-unavailable}"; \
	   LC_ALL=C lscpu | sed -n 's/^Model name:[[:space:]]*/cpu=/p'; \
	   printf 'compiler='; $(CXX) --version | sed -n '1p'; \
	   printf 'compile_flags=%s\n' '$(COMPILE_FLAGS)'; \
	   printf 'link_flags=%s\n' '$(LDFLAGS) -fno-lto $(LDLIBS)'; \
	   printf 'method=std::chrono::steady_clock, public n + 17\n'; \
	 } > results/clock_check/environment.txt

kyber-timing: $(KTIMING)
	@mkdir -p results/kyber_timing
	./$(KTIMING) results/kyber_timing/timing_raw_$(OPT_NAME).csv $(OPT)
	@{ printf 'local_time='; TZ=Asia/Taipei date -Iseconds; \
	   printf 'system='; uname -srmo; \
	   sed -n 's/^PRETTY_NAME=/distribution=/p' /etc/os-release; \
	   LC_ALL=C lscpu | sed -n 's/^Model name:[[:space:]]*/cpu=/p'; \
	   printf 'compiler='; $(CXX) --version | sed -n '1p'; \
	   printf 'compile_flags=%s\n' '$(COMPILE_FLAGS)'; \
	   printf 'method=std::chrono::steady_clock, kyber_decode inputs 832/833/2496/2497\n'; \
	 } > results/kyber_timing/environment_$(OPT_NAME).txt

clean:
	rm -rf -- build/research

-include $(sort $(PROGRAM_OBJECTS:.o=.d) $(TEST_OBJECTS:.o=.d) $(TIMER_OBJECTS:.o=.d) $(KTIMING_OBJECTS:.o=.d))

RDIV := $(BUILD)/runtime_div_timing
RDIV_OBJECTS := $(BUILD)/tools/runtime_div_timing.o

.PHONY: runtime-div-timing

$(RDIV): $(RDIV_OBJECTS)
	$(CXX) $(LDFLAGS) -fno-lto $^ $(LDLIBS) -o $@

runtime-div-timing: $(RDIV)
	@mkdir -p results/kyber_timing
	./$(RDIV) results/kyber_timing/runtime_div_raw_$(OPT_NAME).csv $(OPT)

-include $(RDIV_OBJECTS:.o=.d)

CTIMING := $(BUILD)/kyber_compress_timing
CTIMING_OBJECTS := $(BUILD)/tools/kyber_compress_timing.o $(BUILD)/src/kyber_ops.o

.PHONY: kyber-compress-timing

$(CTIMING): $(CTIMING_OBJECTS)
	$(CXX) $(LDFLAGS) -fno-lto $^ $(LDLIBS) -o $@

kyber-compress-timing: $(CTIMING)
	@mkdir -p results/kyber_timing
	./$(CTIMING) results/kyber_timing/compress_raw_$(OPT_NAME).csv $(OPT)

-include $(CTIMING_OBJECTS:.o=.d)
