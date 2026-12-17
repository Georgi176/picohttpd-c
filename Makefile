CC     := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude
DEBUG  := -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0 -Iinclude

CORE_SRCS := src/http_parser.c src/router.c src/server.c
TARGET    := build/picohttpd
TEST_BIN  := build/test_picohttpd

.PHONY: all test check valgrind clean

all: $(TARGET)

build:
	mkdir -p build

$(TARGET): build $(CORE_SRCS) src/main.c include/picohttpd.h
	$(CC) $(CFLAGS) $(CORE_SRCS) src/main.c -o $(TARGET)

$(TEST_BIN): build $(CORE_SRCS) tests/test_picohttpd.c include/picohttpd.h
	$(CC) $(DEBUG) $(CORE_SRCS) tests/test_picohttpd.c -o $(TEST_BIN)

test: $(TEST_BIN)
	./$(TEST_BIN)

check:
	cppcheck --enable=warning,style,performance,portability --error-exitcode=1 -Iinclude src tests

valgrind: $(TARGET) $(TEST_BIN)
	valgrind --leak-check=full --error-exitcode=1 ./$(TEST_BIN)
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) demo > /dev/null

clean:
	rm -rf build
