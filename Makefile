BUILD_DIR := build

.PHONY: setup build run test

setup:
	meson setup --reconfigure $(BUILD_DIR)

build:
	meson compile -C $(BUILD_DIR)

run:
	./$(BUILD_DIR)/http

test:
	meson test -C $(BUILD_DIR) --no-rebuild --print-errorlogs
