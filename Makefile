CXX = g++
CXXFLAGS = -std=c++17 -Wall -pthread -MMD -MP -O2

SRC_DIR = src
BUILD_DIR = build

SRCS := $(filter-out $(SRC_DIR)/RedisCLI.cpp,$(wildcard $(SRC_DIR)/*.cpp))
OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(BUILD_DIR)/%.o, $(SRCS))

TARGET = my_redis_server

CLI_TARGET = my_redis_cli
CLI_SRC = src/RedisCLI.cpp
CLI_OBJ = $(BUILD_DIR)/RedisCLI.o

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET)

$(CLI_OBJ): $(CLI_SRC) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $(CLI_SRC) -o $(CLI_OBJ)

$(CLI_TARGET): $(CLI_OBJ)
	$(CXX) $(CXXFLAGS) $(CLI_OBJ) -o $(CLI_TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
	-rm -f $(CLI_TARGET)

rebuild: clean all

run: all
	./$(TARGET)
