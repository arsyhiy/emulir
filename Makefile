all: compile

format:
	find . -type f \( -name '*.hpp' -o -name '*.cpp' \) \
		-not -path './build/*' \
	-print0 | xargs -0 clang-format -i


compile:
	cmake --build build -j$(nproc)
