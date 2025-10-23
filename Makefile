# Maze Fighter Makefile

CXX = g++
CXXFLAGS = -std=c++11 -Wall -I./include
LDFLAGS = -pthread

# Directories
SRC_DIR = src
BUILD_DIR = build
COMMON_SRC = $(SRC_DIR)/common
SERVER_SRC = $(SRC_DIR)/server
CLIENT_SRC = $(SRC_DIR)/client

# Output binaries
SERVER_BIN = maze_fighter_server
CLIENT_BIN = maze_fighter_client

# Source files
COMMON_SOURCES = $(wildcard $(COMMON_SRC)/*.cpp)
SERVER_SOURCES = $(wildcard $(SERVER_SRC)/*.cpp)
CLIENT_SOURCES = $(wildcard $(CLIENT_SRC)/*.cpp)

# Object files
COMMON_OBJECTS = $(patsubst $(COMMON_SRC)/%.cpp,$(BUILD_DIR)/common/%.o,$(COMMON_SOURCES))
SERVER_OBJECTS = $(patsubst $(SERVER_SRC)/%.cpp,$(BUILD_DIR)/server/%.o,$(SERVER_SOURCES))
CLIENT_OBJECTS = $(patsubst $(CLIENT_SRC)/%.cpp,$(BUILD_DIR)/client/%.o,$(CLIENT_SOURCES))

# Targets
all: $(SERVER_BIN) $(CLIENT_BIN)

$(SERVER_BIN): $(COMMON_OBJECTS) $(SERVER_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(CLIENT_BIN): $(COMMON_OBJECTS) $(CLIENT_OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/common/%.o: $(COMMON_SRC)/%.cpp
	@mkdir -p $(BUILD_DIR)/common
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD_DIR)/server/%.o: $(SERVER_SRC)/%.cpp
	@mkdir -p $(BUILD_DIR)/server
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD_DIR)/client/%.o: $(CLIENT_SRC)/%.cpp
	@mkdir -p $(BUILD_DIR)/client
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(SERVER_BIN) $(CLIENT_BIN)

.PHONY: all clean
