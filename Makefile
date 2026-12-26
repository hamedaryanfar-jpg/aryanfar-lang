CXX := clang++
CXXFLAGS := -std=c++20 -O3 -Wall -Wextra -Wno-unused-parameter

TARGET := bin/aryanfar
SRCS := src/main.cpp
HEADERS := src/token.hpp src/lexer.hpp src/ast.hpp src/parser.hpp src/checker.hpp src/codegen.hpp

.PHONY: all clean test install

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)
	@echo "Built $(TARGET) successfully."

install: $(TARGET)
	chmod +x install.sh
	./install.sh

clean:
	rm -rf bin .af_build

test: $(TARGET)
	./$(TARGET) check examples/hello.af --json
	./$(TARGET) run examples/hello.af
	./$(TARGET) check examples/gpu_db_test.af --json
	./$(TARGET) run examples/gpu_db_test.af
	./$(TARGET) check examples/v02_studio.af --json
	./$(TARGET) build examples/v02_studio.af -o bin/v02_studio
	./$(TARGET) check examples/polyglot.af --json
	./$(TARGET) run examples/polyglot.af
	./$(TARGET) check examples/neural_net.af --json
	./$(TARGET) run examples/neural_net.af
	@echo "All v1.0 tests passed!"
