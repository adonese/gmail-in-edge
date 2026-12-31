CC := xcrun clang
FLAGS := -std=c11 -mmacosx-version-min=12.0 -Wall -Wextra -Werror -Isrc
FRAMEWORKS := -framework Carbon -framework CoreServices -framework CoreFoundation
SOURCES := src/main.c src/mailto.c
BIN := build/GmailInEdge
APP := build/Gmail in Edge.app

.PHONY: all test bench sanitize install uninstall status
all: $(BIN)

build:
	mkdir -p $@

$(BIN): $(SOURCES) src/mailto.h | build
	$(CC) $(FLAGS) -Oz -flto -Wl,-dead_strip,-dead_strip_dylibs $(SOURCES) $(FRAMEWORKS) -o $@
	strip -x $@

build/test: tests/test.c src/mailto.c src/mailto.h | build
	$(CC) $(FLAGS) -Oz -flto tests/test.c src/mailto.c -framework CoreFoundation -o $@

build/event: tests/event.c $(SOURCES) src/mailto.h | build
	$(CC) $(FLAGS) -O2 tests/event.c src/mailto.c $(FRAMEWORKS) -o $@

test: build/test build/event
	plutil -lint Info.plist
	./build/test
	./build/event

bench: $(BIN) build/test
	wc -c $(BIN)
	./build/test --bench

sanitize: | build
	$(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined tests/test.c src/mailto.c -framework CoreFoundation -o build/sanitize
	./build/sanitize
	$(CC) $(FLAGS) -O1 -g -fsanitize=address,undefined tests/event.c src/mailto.c $(FRAMEWORKS) -o build/sanitize-event
	./build/sanitize-event

install: $(BIN) test
	mkdir -p "$(APP)/Contents/MacOS"
	cp Info.plist "$(APP)/Contents/"
	cp $(BIN) "$(APP)/Contents/MacOS/"
	codesign --force --sign - "$(APP)"
	codesign --verify --strict "$(APP)"
	xcrun swift scripts/handler.swift install

status uninstall:
	xcrun swift scripts/handler.swift $@
