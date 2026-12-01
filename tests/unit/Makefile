# Host unit tests: build and run with `make`, run under sanitizers with `make sanitize`.

include sources.mk

HERE := $(abspath .)
MODE ?= plain
BUILD := $(HERE)/build/$(MODE)

CC ?= gcc
CXX ?= g++
COMMON := -funsigned-char -fno-stack-protector -U_FORTIFY_SOURCE -g -include $(HERE)/host/host_compat.h -I$(HERE)/host -I$(HERE)/support -I$(HERE)/vendor/unity -I$(HERE)/vendor/fff -I$(REPO)/engine/platform \
          $(addprefix -I,$(ENGINE_FW_INCLUDES)) $(addprefix -D,$(ENGINE_FW_DEFINES)) \
          -DNDEBUG -DHOST_REPO_ROOT='"$(REPO)"' -ffunction-sections -fdata-sections -MMD -MP
ifeq ($(MODE),sanitize)
COMMON += -O1 -fsanitize=address,undefined -fsanitize-recover=address -fno-omit-frame-pointer
LDFLAGS += -fsanitize=address,undefined
else
COMMON += -O1
endif
LDFLAGS += -Wl,--gc-sections
CFLAGS += $(COMMON) -std=gnu11
CXXFLAGS += $(COMMON) -std=gnu++17 -fno-rtti -fno-exceptions
# The engine's own sources are upstream code; only test code gets warnings.
ENGINE_WARN := -w
TEST_WARN := -Wall -Wextra
# The board port is compiled against stand-ins for the Infineon headers; their directory and the
# board's own sources come first so that target_config.h and target_internal.h are the board's.
BOARD_INC := -I$(HERE)/board/stubs -I$(HERE)/board -I$(REPO)/doom-062/source

Q := $(if $(V),,@)
space := $(subst ,, )
comma := ,

TEST_SRCS := $(sort $(wildcard engine/test_*.c board/test_*.c))
TESTS := $(basename $(notdir $(TEST_SRCS)))
UNITY := $(HERE)/vendor/unity/unity.c
HOST_SRCS := $(abspath $(sort $(wildcard host/*.c)))
# Board tests have no engine and no fake board: the board port implements MD_*().
HOST_ISOLATE := $(abspath host/host_isolate.c)
BOARD_SOURCES := $(sort $(wildcard $(REPO)/doom-062/source/*.c))

# obj_of(absolute source) -> object path below $(BUILD)/obj
obj_of = $(BUILD)/obj/$(patsubst $(REPO)/%,%,$(1)).o

# Extra flags per source: the stand-in include path for the board's code and its tests, and
# main() of the port renamed so that it can be linked into a test.
is_board = $(filter $(HERE)/board/% $(REPO)/doom-062/source/%,$(1))
board_flags = $(if $(call is_board,$(1)),$(BOARD_INC)) $(if $(filter %/doom-062/source/main.c,$(1)),-Dmain=board_main)

define compile_rule
$(call obj_of,$(1)): $(1) $(HERE)/Makefile $(HERE)/sources.mk
	@mkdir -p $$(@D)
	@echo "CC  $$(notdir $$<)"
	$$(Q)$$(if $$(filter %.cpp,$$<),$$(CXX) $(3) $$(CXXFLAGS),$$(CC) $(3) $$(CFLAGS)) $(2) -c $$< -o $$@
endef

# Per-test link: the test file, Unity, host support code and its own sources.
define test_rule
$(BUILD)/$(1): $(call obj_of,$(2)) $(call obj_of,$(UNITY)) \
               $(foreach s,$(if $(filter $(HERE)/board/%,$(2)),$(HOST_ISOLATE),$(HOST_SRCS)) $(SRC_$(1)),$(call obj_of,$(s)))
	@echo "LD  $(1)"
	$$(Q)$(CXX) $$^ -o $$@ $(LDFLAGS) -lm
endef

TEST_ABS := $(abspath $(TEST_SRCS))
$(foreach t,$(TESTS),$(eval $(call test_rule,$(t),$(filter %/$(t).c,$(TEST_ABS)))))
ALL_SRCS := $(sort $(TEST_ABS) $(UNITY) $(HOST_SRCS) $(HOST_ISOLATE) $(foreach t,$(TESTS),$(SRC_$(t))))
$(foreach s,$(ALL_SRCS),$(eval $(call compile_rule,$(s),$(if $(filter $(REPO)/engine/%,$(s)),$(ENGINE_WARN),$(TEST_WARN)),$(call board_flags,$(s)))))

BINS := $(addprefix $(BUILD)/,$(TESTS))

-include $(shell find $(BUILD)/obj -name '*.d' 2>/dev/null)

.PHONY: test run-all sanitize clean
test: run-all

run-all: $(BINS)
	@fail=0; for t in $(BINS); do echo "== $$(basename $$t)"; (cd $(HERE) && $$t) || fail=1; done; \
	if [ $$fail -ne 0 ]; then echo "SOME TESTS FAILED"; exit 1; fi

# Findings in engine/src are listed, not gating (the cleanup fixes them); findings in
# engine/platform or doom-062/source, and failing tests, fail the target.
sanitize:
	@mkdir -p $(HERE)/build/sanitize
	$(Q)ASAN_OPTIONS=detect_leaks=0:halt_on_error=0:allocator_may_return_null=1 \
	  UBSAN_OPTIONS=print_stacktrace=0 \
	  $(MAKE) MODE=sanitize run-all > $(HERE)/build/sanitize/log.txt 2>&1; status=$$?; \
	  python3 sanitize_report.py --log $(HERE)/build/sanitize/log.txt --repo $(REPO) --status $$status

clean:
	@if [ -d $(HERE)/build ]; then find $(HERE)/build -delete; fi
