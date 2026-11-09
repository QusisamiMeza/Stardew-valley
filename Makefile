BUILD_DIR := build
VALGRIND  := valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes
PORT      := 8080
HOST      := localhost

.PHONY: all configure build editor client server run-editor run-client run-server test clean

all: build

configure:
	cmake -S . -B $(BUILD_DIR)

build: configure
	cmake --build $(BUILD_DIR) -j3

editor: configure
	cmake --build $(BUILD_DIR) -j3 --target stardew_editor

client: configure
	cmake --build $(BUILD_DIR) -j3 --target client

server: configure
	cmake --build $(BUILD_DIR) -j3 --target server

run-editor:
	cmake -S . -B $(BUILD_DIR) -DBUILD_TESTS=OFF -DBUILD_GAME=OFF
	cmake --build $(BUILD_DIR) -j3 --target stardew_editor
	./$(BUILD_DIR)/stardew_editor

run-server: server
	./$(BUILD_DIR)/server/server $(PORT)

run-client: client
	./$(BUILD_DIR)/client/client $(HOST) $(PORT)

valgrind-server: server
	$(VALGRIND) ./$(BUILD_DIR)/server/server $(PORT)

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

clean:
	rm -rf $(BUILD_DIR)