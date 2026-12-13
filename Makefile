CXX ?= c++
CXXFLAGS ?= -O2
BUILD := build
FLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow
CORE := calendar console event file_storage planner
OBJECTS := $(addprefix $(BUILD)/,$(addsuffix .o,$(CORE)))

.PHONY: all run demo test sanitize clean
all: $(BUILD)/planner

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) $(FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/tests.o: tests/tests.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) $(FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/planner: $(OBJECTS) $(BUILD)/main.o
	$(CXX) $(LDFLAGS) $(CXXFLAGS) $^ $(LDLIBS) -o $@

$(BUILD)/planner_tests: $(OBJECTS) $(BUILD)/tests.o
	$(CXX) $(LDFLAGS) $(CXXFLAGS) $^ $(LDLIBS) -o $@

run: $(BUILD)/planner
	@./$(BUILD)/planner

demo: $(BUILD)/planner
	@test -e demo.plan || cp examples/december.plan demo.plan
	@./$(BUILD)/planner --file demo.plan --week 16.12.2026

test: $(BUILD)/planner_tests
	@./$(BUILD)/planner_tests

sanitize:
	@$(MAKE) BUILD=build-sanitize CXXFLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all" test

clean:
	rm -rf build build-sanitize

-include $(OBJECTS:.o=.d) $(BUILD)/main.d $(BUILD)/tests.d
