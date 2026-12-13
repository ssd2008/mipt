CXX ?= c++
CXXFLAGS ?= -O2
BUILD := build
FLAGS := -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow
CORE := calendar console event file_storage planner
OBJECTS := $(addprefix $(BUILD)/,$(addsuffix .o,$(CORE)))

.PHONY: all run demo clean
all: $(BUILD)/planner

$(BUILD):
	mkdir -p $@

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) $(FLAGS) -MMD -MP -c $< -o $@

$(BUILD)/planner: $(OBJECTS) $(BUILD)/main.o
	$(CXX) $(LDFLAGS) $(CXXFLAGS) $^ $(LDLIBS) -o $@

run: $(BUILD)/planner
	@./$(BUILD)/planner

demo: $(BUILD)/planner
	@test -e demo.plan || cp examples/december.plan demo.plan
	@./$(BUILD)/planner --file demo.plan --week 16.12.2026

clean:
	rm -rf build

-include $(OBJECTS:.o=.d) $(BUILD)/main.d
