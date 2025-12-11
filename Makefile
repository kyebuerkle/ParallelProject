# Compiler and flags (use -O3 or -O2 for optimization, use for final product)
CXX = g++
OPENCV_FLAGS = $(shell pkg-config --cflags opencv4) -Wno-deprecated-enum-enum-conversion 
OPENCV_LIB = $(shell pkg-config --libs opencv4)
CXXFLAGS = -g --std=c++20 $(OPENCV_FLAGS) -mavx2 -fopenmp

# Directories
SRC_DIR = ./src
OBJ_DIR = ./build
TARGET = app

# Source and object files
SRC_FILES = main2.cpp main.cpp logger_chat.cpp imagesoa.cpp
SRCS = $(addprefix $(SRC_DIR)/, $(SRC_FILES))
OBJS = $(addprefix $(OBJ_DIR)/, $(SRC_FILES:.cpp=.o))

# single thread source to compare
TARGET_S = app_s
SRC_SINGLE = optimal_grids.cpp main.cpp logger_chat.cpp imagesoa.cpp
SRCS_S = $(addprefix $(SRC_DIR)/, $(SRC_SINGLE))
OBJS_S = $(addprefix $(OBJ_DIR)/, $(SRC_SINGLE:.cpp=.o))

all: $(TARGET) $(TARGET_S)

# Link object files into executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(OPENCV_LIB)

$(TARGET_S): $(OBJS_S)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(OPENCV_LIB)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

run: 
	./$(TARGET)
	./$(TARGET_S)

.PHONY: all clean run