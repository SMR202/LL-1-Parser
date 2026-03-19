CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

SRCS = src/main.cpp src/grammar.cpp src/first_follow.cpp src/parser.cpp src/stack.cpp src/tree.cpp src/error_handler.cpp
TARGET = parser

all: $(TARGET) output_dir

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

output_dir:
	@if not exist output mkdir output

clean:
	@if exist $(TARGET).exe del $(TARGET).exe
	@if exist output rmdir /s /q output

run_grammar1: all
	./$(TARGET) input/grammar1.txt input/input_valid.txt

run_grammar2: all
	./$(TARGET) input/grammar2.txt input/input_valid.txt

run_grammar3: all
	./$(TARGET) input/grammar3.txt input/input_valid.txt

run_errors: all
	./$(TARGET) input/grammar2.txt input/input_errors.txt

.PHONY: all clean output_dir run_grammar1 run_grammar2 run_grammar3 run_errors
