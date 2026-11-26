CC       := gcc
CFLAGS   := -std=c11 -O2 -Wall -Wextra -Wpedantic -Iinclude
SANFLAGS := -std=c11 -O1 -g -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

# Detect Windows vs POSIX shell for portable mkdir/rm and executable suffix
ifeq ($(OS),Windows_NT)
	EXE := .exe
	ifndef MSYSTEM
		SHELL   := cmd.exe
		MKDIR_P = if not exist $(subst /,\,$(1)) mkdir $(subst /,\,$(1))
		RM_RF   = if exist $(subst /,\,$(1)) rmdir /S /Q $(subst /,\,$(1))
		RUN_CMD = $(subst /,\,$(1))
	else
		MKDIR_P = mkdir -p $(1)
		RM_RF   = rm -rf $(1)
		RUN_CMD = ./$(1)
	endif
else
	EXE :=
	MKDIR_P = mkdir -p $(1)
	RM_RF   = rm -rf $(1)
	RUN_CMD = ./$(1)
	CFLAGS   += -D_POSIX_C_SOURCE=199309L
	SANFLAGS += -D_POSIX_C_SOURCE=199309L
endif

BUILD_DIR := build
BIN_DIR   := bin

APP_TARGET  := $(BIN_DIR)/scoreboard$(EXE)
TEST_TARGET := $(BIN_DIR)/run_tests$(EXE)
ASAN_TARGET := $(BIN_DIR)/run_tests_asan$(EXE)

# Discover implemented source files per phase
ALL_SRCS    := $(wildcard src/*.c)
CORE_SRCS   := $(filter-out src/main.c, $(ALL_SRCS))
APP_OBJS    := $(patsubst src/%.c, $(BUILD_DIR)/%.o, $(ALL_SRCS))
CORE_OBJS   := $(patsubst src/%.c, $(BUILD_DIR)/%.o, $(CORE_SRCS))

.PHONY: all run test bench clean asan dirs

all: dirs $(APP_TARGET)

dirs:
	@$(call MKDIR_P,$(BUILD_DIR))
	@$(call MKDIR_P,$(BIN_DIR))
	@$(call MKDIR_P,output)

$(APP_TARGET): $(APP_OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(APP_OBJS) $(CORE_OBJS): | dirs

$(BUILD_DIR)/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	$(call RUN_CMD,$(APP_TARGET))

test: dirs $(TEST_TARGET)
	$(call RUN_CMD,$(TEST_TARGET))

$(TEST_TARGET): dirs $(CORE_OBJS) tests/tests.c
	$(CC) $(CFLAGS) $(CORE_OBJS) tests/tests.c -o $@

bench: all
	$(call RUN_CMD,$(APP_TARGET)) --bench

asan: dirs
	$(CC) $(SANFLAGS) $(CORE_SRCS) tests/tests.c -o $(ASAN_TARGET)
	$(call RUN_CMD,$(ASAN_TARGET))

clean:
	@$(call RM_RF,$(BUILD_DIR))
	@$(call RM_RF,$(BIN_DIR))
