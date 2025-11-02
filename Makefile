CC ?= clang
LINTER ?= clang-tidy
FORMATTER ?= clang-format

debug ?= 0

NAME    := rsa
SRC_DIR := src
BIN_DIR := bin
BUILD   := build
INCLUDE := include
TEST_DIR:= test

# Source discovery
SRCS := 	 $(shell find $(SRC_DIR) -type f -name '*.c')
HDRS := 	 $(shell find $(INCLUDE) -type f -name '*.h')
TEST_SRCS := $(shell find $(TEST_DIR) -type f -name '*.c')

# Objects files
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(SRCS))
TEST_OBJS := $(patsubst $(TEST_DIR)/%.c,$(BUILD)/test_%.o,$(TEST_SRCS))

# Flags
CFLAGS_BASE := -std=gnu17 -D_GNU_SOURCE -Wall -Wextra -Werror -pedantic -I$(INCLUDE) -MMD -MP
LDFLAGS     :=

ifeq ($(findstring clang,$(CC)),clang)
    CFLAGS_BASE += -fcolor-diagnostics
else
    CFLAGS_BASE += -fdiagnostics-color=always
endif

# Debug
ifeq ($(debug),1)
    CFLAGS := $(CFLAGS_BASE) -g -O0 -fsanitize=address,undefined -fno-omit-frame-pointer
else
    CFLAGS := $(CFLAGS_BASE) -O2 -march=native
endif

all: $(NAME)

$(BUILD)/%.o: dirs $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(NAME): format lint dirs $(OBJS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -Iinclude -Isrc $(LDFLAGS) -o $(BIN_DIR)/$@ $(OBJS)
	@echo "Built $(BIN_DIR)/$(NAME)"

test: $(NAME)
ifneq ($(TEST_SRCS),)
	@echo "Building tests..."
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -lcunit -Iinclude -o $(BIN_DIR)/$(NAME)_test $(TEST_SRCS)
	@echo "Running tests..."
	@$(BIN_DIR)/$(NAME)_test
else
	@echo "No test sources found in $(TEST_DIR)"
endif

lint:
	@$(LINTER) $(SRCS) $(HDRS) -- $(CFLAGS) 

format:
	@$(FORMATTER) -style=file -i $(SRCS) $(HDRS) $(TEST_SRCS) 

check-format:
	@$(FORMATTER) -style=file $(SRCS) $(HDRS) $(TEST_SRCS) 

check: $(NAME)
	@valgrind --leak-check=full --show-leak-kinds=all $(BIN_DIR)/$(NAME) 

dirs:
	@mkdir -p $(BUILD) $(BIN_DIR)

clean:
	@rm -rf $(BUILD) $(BIN_DIR)
	@echo "Clean..."

help:
	@echo
	@echo "Make RSA librery"
	@echo
	@echo "  all (default)    Build the project binary ($(BIN_DIR)/$(NAME))"
	@echo "  debug=1          Build with debug info and sanitizers: make debug=1"
	@echo "  test             Build and run tests (requires test sources in $(TEST_DIR))"
	@echo "  lint             Run clang-tidy (or the tool set in LINTER)"
	@echo "  format           Run clang-format (or the tool set in FORMATTER)"
	@echo "  check            Run valgrind on the built binary"
	@echo "  clean            Remove build/ and bin/"

.PHONY: all dirs test lint format check clean help
