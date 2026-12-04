.PHONY: test clean

test: build/vector_test
	./build/vector_test

build/vector_test: tests/vector_test.cpp include/vector.hpp
	mkdir -p build
	clang++ -std=c++20 -O1 -g -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion -fsanitize=address,undefined -I include tests/vector_test.cpp -o build/vector_test

clean:
	rm -rf build