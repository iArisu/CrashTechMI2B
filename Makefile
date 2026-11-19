# ===== Colors =====
RED    := $(shell printf '\033[31m')
GREEN  := $(shell printf '\033[32m')
YELLOW := $(shell printf '\033[33m')
BLUE   := $(shell printf '\033[34m')
RESET  := $(shell printf '\033[0m')
BOLD   := $(shell printf '\033[1m')



# ===== Build Mode =====
MODE ?= debug

ifneq ($(filter $(MODE),debug release debug-noasan),$(MODE))
$(error Invalid MODE '$(MODE)'. Use debug, debug-noasan or release)
endif



# ===== Project Configuration =====
TARGET := mamama-rpg-bin
SRC_DIRS := src
ASSETS_DIR := assets
BUILD_DIR := build
BUILD_VARIANT_DIR := $(BUILD_DIR)/$(MODE)


# ===== Pretty print =====
VERBOSE ?= 0

$(if $(filter 1,$(VERBOSE)),\
$(info )\
$(info $(BOLD)===== mamama-rpg build =====$(RESET))\
$(info MODE=$(GREEN)$(MODE)$(RESET))\
$(info TARGET=$(YELLOW)$(TARGET)$(RESET))\
$(info SRC_DIRS=$(BLUE)$(SRC_DIRS)$(RESET))\
$(info ASSETS_DIR=$(BLUE)$(ASSETS_DIR)$(RESET))\
$(info BUILD_DIR=$(BLUE)$(BUILD_DIR)$(RESET))\
$(info BUILD_VARIANT_DIR=$(BLUE)$(BUILD_VARIANT_DIR)$(RESET))\
$(info $(BOLD)============================$(RESET))\
$(info )\
)



# ===== Source Files =====
SRCS := $(shell find $(SRC_DIRS) -name '*.c')
TOTAL_SRCS := $(words $(SRCS))

# Objects + dependency
OBJS := $(SRCS:%.c=$(BUILD_VARIANT_DIR)/%.o)
DEPS := $(OBJS:.o=.d)



# ===== Compiler =====
CC ?= gcc
COMPILER_VERSION := $(shell $(CC) --version 2>/dev/null)
COMPILER_VERSION_LOWER := $(shell echo '$(COMPILER_VERSION)' | tr A-Z a-z)


# ===== Compiler Flags =====
#INC_DIRS := $(shell find $(SRC_DIRS) -type d)
INC_DIRS  := $(SRC_DIRS)
INC_FLAGS := $(addprefix -I,$(INC_DIRS))

COMMON_CFLAGS += $(INC_FLAGS)
GCC_FLAGS      :=
CLANG_FLAGS    :=

# Extended warnings and ISO compliance
COMMON_CFLAGS += -Wall -Wextra -Wundef -Wpedantic

# ...... Code Safety .....
# printf-family warnings
COMMON_CFLAGS += -Wformat=2 -Wformat-security -Wformat-overflow -Wformat-truncation

# Pointer warnings
COMMON_CFLAGS += -Warray-bounds -Wnull-dereference

# Data warnings
COMMON_CFLAGS += -Wshadow -Wconversion -Wsign-conversion -Wuninitialized -Wcast-align -Wcast-qual 
COMMON_CFLAGS += -Wdouble-promotion -Wvla -Wmissing-field-initializers -Wsign-compare
GCC_FLAGS     += -Wmaybe-uninitialized -Wstrict-aliasing=3 -Wvla-larger-than=0
CLANG_FLAGS   += -Wconditional-uninitialized

# Code structure warnings
COMMON_CFLAGS += -Wmissing-noreturn -Wreturn-type -Werror=return-type -Wtautological-compare
GCC_FLAGS     += -Wlogical-op
CLANG_FLAGS   += -Wunreachable-code -Wunreachable-code-break -Wunreachable-code-return -Wtautological-constant-out-of-range-compare -Wloop-analysis


# ...... Code Quality .....
# functions
COMMON_CFLAGS += -Wstrict-prototypes -Wold-style-definition -Wmissing-declarations -Wmissing-prototypes 
COMMON_CFLAGS += -Werror=implicit-function-declaration

# switch
COMMON_CFLAGS += -Wimplicit-fallthrough -Wmissing-braces 

# dead code
COMMON_CFLAGS += -Wunused -Wunused-variable -Wunused-parameter -Wunused-function



CFLAGS += $(COMMON_CFLAGS)

ifneq (,$(findstring clang,$(COMPILER_VERSION_LOWER)))
	CFLAGS += $(CLANG_FLAGS) -Wno-unknown-warning-option
else ifneq (,$(findstring gcc,$(COMPILER_VERSION_LOWER)))
	CFLAGS += $(GCC_FLAGS)
else 
# 	CFLAGS += -Wno-unknown-warning-option
endif

CPPFLAGS += -MMD -MP
LDFLAGS += -z noexecstack -lm

ifeq ($(filter $(MODE),debug debug-noasan),$(MODE))
# Debug flags
	CFLAGS  += -g -O0 -fno-omit-frame-pointer -DDEBUG

# Safe-guards (canaries)
	CFLAGS  += -fstack-protector-strong -fstack-clash-protection

	LDFLAGS += -z noexecstack

# Address Sanitizer (ASan)
	ifneq ($(MODE),debug-noasan)
		CFLAGS  += -fsanitize=address,undefined
		LDFLAGS += -fsanitize=address,undefined
	endif
else
	CFLAGS += -O2 -D_FORTIFY_SOURCE=2
endif

# ===== Targets =====
.PHONY: clean all program bin assets run fast-run chk-valgrind chk-strace clangd-flags

all: program



# ===== Packaging =====
program: bin assets

bin: $(BUILD_VARIANT_DIR)/$(TARGET)

assets: $(BUILD_VARIANT_DIR)/$(ASSETS_DIR)

$(BUILD_VARIANT_DIR)/$(ASSETS_DIR):
	@echo "GEN $@"
	@rm -rf $@
	@mkdir -p $(BUILD_VARIANT_DIR)
	@cp -r $(ASSETS_DIR) $@
	


# ===== Testing =====
run: program
	@./$(BUILD_VARIANT_DIR)/$(TARGET) $(ARGS)

# Can't be used with ASan
chk-valgrind: program
	mkdir -p ./$(BUILD_VARIANT_DIR)/logs/
	valgrind \
		-s \
		--leak-check=full \
		--xtree-memory=full \
		--show-leak-kinds=all \
		--track-origins=yes \
		--log-file=./$(BUILD_VARIANT_DIR)/logs/valgrind.log \
		--xtree-memory-file=./$(BUILD_VARIANT_DIR)/logs/xtree.xml \
		./$(BUILD_VARIANT_DIR)/$(TARGET) $(ARGS)
	@echo "[VALGRIND]: Logs available at ./$(BUILD_VARIANT_DIR)/logs/valgrind.log"
	@echo "[VALGRIND]: Xtree available at ./$(BUILD_VARIANT_DIR)/logs/xtree.xml"
	@echo "[VALGRIND]: Analyse with: callgrind_annotate ./$(BUILD_VARIANT_DIR)/logs/xtree.xml"


# Can't be used with ASan
chk-strace: program
	mkdir -p ./$(BUILD_VARIANT_DIR)/logs/
	strace \
		-ff \
		-tt \
		-o \
		./$(BUILD_VARIANT_DIR)/logs/strace.log \
		./$(BUILD_VARIANT_DIR)/$(TARGET) $(ARGS)
	@echo "[STRACE]: Logs available at ./$(BUILD_VARIANT_DIR)/logs/strace.log"


chk-asan: program
	ASAN_OPTIONS=fast_unwind_on_malloc=0:symbolize=1 ./$(BUILD_VARIANT_DIR)/$(TARGET) $(ARGS)


# ===== Cleaning =====
clean:
	@echo "RM $(BUILD_DIR)"
	@rm -rf $(BUILD_DIR)



# ===== Linking =====
$(BUILD_VARIANT_DIR)/$(TARGET): $(OBJS)
	@printf "$(GREEN)[LINK]$(RESET) $(BOLD)CC$(RESET) %s\n" $@;
	@$(CC) $(OBJS) -o $@ $(LDFLAGS)



# ===== Compilation =====
$(BUILD_VARIANT_DIR)/%.o: %.c
	@$(eval N := $(shell echo $$(( $(N) + 1 ))))
	@percent=$$((100 * $(N) / $(TOTAL_SRCS))); \
		printf "$(GREEN)[%3d%%]$(RESET) $(BOLD)CC$(RESET) %s\n" $$percent $<;
	@mkdir -p $(dir $@)
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@




# ===== IDE Tooling =====
clangd-flags:
	@for f in $(COMMON_CFLAGS) $(CLANG_FLAGS); do \
		echo $$f; \
	done

# ===== Dependencies =====
-include $(DEPS)