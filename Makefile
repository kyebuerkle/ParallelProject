# Compiler and flags
CXX = g++
CXXFLAGS = -Wall -g --std=c++20

# Directories
SRC_DIR = ./src
OBJ_DIR = ./build
TARGET = app

# Source and object files
SRC_FILES = main.cpp logger.cpp
SRCS = $(addprefix $(SRC_DIR)/, $(SRC_FILES))
OBJS = $(addprefix $(OBJ_DIR)/, $(SRC_FILES:.cpp=.o))

all: $(TARGET)

# Link object files into executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

run: 
	./$(TARGET)

.PHONY: all clean run