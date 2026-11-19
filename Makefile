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
TARGET := crashtech-bin
SRC_DIRS := src
BUILD_DIR := build
BUILD_VARIANT_DIR := $(BUILD_DIR)/$(MODE)


# ===== Pretty print =====
VERBOSE ?= 0

$(if $(filter 1,$(VERBOSE)),\
$(info )\
$(info $(BOLD)===== crashtech build =====$(RESET))\
$(info MODE=$(GREEN)$(MODE)$(RESET))\
$(info TARGET=$(YELLOW)$(TARGET)$(RESET))\
$(info SRC_DIRS=$(BLUE)$(SRC_DIRS)$(RESET))\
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
.PHONY: clean all program bin run fast-run chk-valgrind chk-strace clangd-flags

all: program



# ===== Packaging =====
program: bin

bin: $(BUILD_VARIANT_DIR)/$(TARGET)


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


# ===== Dependencies =====
-include $(DEPS)