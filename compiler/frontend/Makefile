all:
	clang -Wall -Wextra -std=c11 -fsanitize=address,undefined -g -o cmp src/Main.c src/tokenizer.c src/analyzer.c src/compilationEngine/engine.c src/compilationEngine/parser.c src/compilationEngine/symtable.c src/compilationEngine/write.c

.PHONY: tests

tests:
	 ASAN_OPTIONS=detect_leaks=1 ./cmp ./tests/Average
	 ASAN_OPTIONS=detect_leaks=1 ./cmp ./tests/ComplexArrays
	 ASAN_OPTIONS=detect_leaks=1 ./cmp ./tests/ConvertToBin
	 ASAN_OPTIONS=detect_leaks=1 ./cmp ./tests/Pong
	 ASAN_OPTIONS=detect_leaks=1 ./cmp ./tests/Seven
	 ASAN_OPTIONS=detect_leaks=1 ./cmp ./tests/Square
