# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -MMD -MP -Ilib
LDFLAGS = -lreadline -lncurses

# On macOS use Homebrew's Readline (the system one is libedit). Works for both
# Apple Silicon and Intel; override with: make READLINE_PREFIX=/some/path
ifeq ($(shell uname -s),Darwin)
READLINE_PREFIX ?= $(firstword $(wildcard /opt/homebrew/opt/readline /usr/local/opt/readline))
endif
ifneq ($(READLINE_PREFIX),)
CXXFLAGS += -I$(READLINE_PREFIX)/include
LDFLAGS := -L$(READLINE_PREFIX)/lib $(LDFLAGS)
endif

# Directory variables
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin
HDR_DIR = lib

# Find all .cpp source files in SRC_DIR
SRC = $(wildcard $(SRC_DIR)/*.cpp)

# Replace src/xxx.cpp → obj/xxx.o
OBJ = $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRC))

# Final target executable
TARGET = $(BIN_DIR)/myshell

# Phony targets
.PHONY: all build clean organize checksrc run test

# Default target
# (a second make, so that files moved by organize are seen by $(wildcard))
all: organize
	@$(MAKE) --no-print-directory build

build: checksrc $(TARGET)

# Move stray .cpp files (from project root) into src/
# Move stray libs (*.h, *.hpp) into lib/
organize:
	@mkdir -p $(SRC_DIR) $(HDR_DIR)
	@for f in *.cpp; do \
		if [ -f "$$f" ]; then \
			echo "📂 Moving $$f → $(SRC_DIR)/"; \
			mv "$$f" $(SRC_DIR)/; \
		fi \
	done
	@for h in *.h *.hpp; do \
		if [ -f "$$h" ]; then \
			echo "📂 Moving $$h → $(HDR_DIR)/"; \
			mv "$$h" $(HDR_DIR)/; \
		fi \
	done

# Check if we have any source files
checksrc:
	@if [ -z "$(SRC)" ]; then \
		echo "❌ No source files found in $(SRC_DIR)/"; \
		exit 1; \
	fi

# Link object files into final binary
$(TARGET): $(OBJ) | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

# Compile .cpp → .o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rebuild objects when a header they include changes
-include $(OBJ:.o=.d)

$(OBJ_DIR) $(BIN_DIR):
	mkdir -p $@

# Run target: build first, then run
run: all
	@echo "🚀 Running $(TARGET)..."
	@./$(TARGET)

# Run the regression tests
test: all
	@python3 test/run_tests.py $(TARGET)

# Clean build files
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
