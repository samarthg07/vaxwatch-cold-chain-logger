# VaxWatch - build automation
CC       := gcc
CXX      := g++
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -g -MMD -MP
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -g -MMD -MP

INC_DIR   := include
SRC_DIR   := src
TEST_DIR  := tests
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj
TOBJ_DIR  := $(BUILD_DIR)/test_obj

INCLUDES  := -I$(INC_DIR)
# Override on the command line if gtest is installed elsewhere, e.g.
#   make test GTEST_LIBS="-L/opt/gtest/lib -lgtest -lgtest_main -lpthread"
GTEST_LIBS ?= -lgtest -lgtest_main -lpthread

APP       := $(BUILD_DIR)/vaxwatch
TEST_BIN  := $(BUILD_DIR)/run_tests

SRCS      := $(wildcard $(SRC_DIR)/*.c)
OBJS      := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
LIB_OBJS  := $(filter-out $(OBJ_DIR)/main.o,$(OBJS))
TEST_SRCS := $(wildcard $(TEST_DIR)/*.cpp)
TEST_OBJS := $(patsubst $(TEST_DIR)/%.cpp,$(TOBJ_DIR)/%.o,$(TEST_SRCS))

.PHONY: all run test clean

all: $(APP)

$(APP): $(OBJS)
	$(CC) $(OBJS) -lm -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJS)
	$(CXX) $(LIB_OBJS) $(TEST_OBJS) $(GTEST_LIBS) -lm -o $@

$(TOBJ_DIR)/%.o: $(TEST_DIR)/%.cpp | $(TOBJ_DIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(GTEST_INC) -c $< -o $@

$(OBJ_DIR) $(TOBJ_DIR):
	mkdir -p $@

# Copies the sample data on first run so the tracked sample file is never modified.
run: $(APP)
	@test -f data/readings.txt || cp data/sample_data.txt data/readings.txt
	./$(APP)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)

-include $(OBJS:.o=.d) $(TEST_OBJS:.o=.d)
