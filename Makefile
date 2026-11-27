CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -pedantic -O2 -Isrc

ifeq ($(OS),Windows_NT)
# Prioriza las DLL de la misma instalacion que g++ y cc1plus.
export PATH := C:/msys64/ucrt64/bin;$(PATH)
EXE = .exe
LDFLAGS = -static
CREATE_BUILD = if not exist build mkdir build
REMOVE_BUILD = if exist build rmdir /s /q build
RUN_TEST = build\Test
else
EXE =
LDFLAGS =
CREATE_BUILD = mkdir -p build
REMOVE_BUILD = rm -rf -- build
RUN_TEST = ./build/Test
endif

CLASS_SOURCES = $(filter-out src/main.cpp,$(wildcard src/*.cpp))
CLASS_OBJECTS = $(patsubst src/%.cpp,build/%.o,$(CLASS_SOURCES))
TEST_SOURCES = $(wildcard tests/*.cpp)
TEST_PROGRAMS = $(patsubst tests/%.cpp,build/%$(EXE),$(TEST_SOURCES))
HEADERS = $(wildcard src/*.h)

.PHONY: all test clean

all: build/ricochet$(EXE)

build:
	$(CREATE_BUILD)

build/%.o: src/%.cpp $(HEADERS) | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/ricochet$(EXE): build/main.o $(CLASS_OBJECTS)
	$(CXX) $(LDFLAGS) $^ -o $@

build/Test%$(EXE): tests/Test%.cpp $(CLASS_OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@

test: $(TEST_PROGRAMS)
	$(RUN_TEST)Board$(EXE)
	$(RUN_TEST)ConfigParser$(EXE)
	$(RUN_TEST)Down$(EXE)
	$(RUN_TEST)HashTable$(EXE)
	$(RUN_TEST)Heap$(EXE)
	$(RUN_TEST)Heuristic$(EXE)
	$(RUN_TEST)Left$(EXE)
	$(RUN_TEST)Operation$(EXE)
	$(RUN_TEST)Pool$(EXE)
	$(RUN_TEST)Right$(EXE)
	$(RUN_TEST)Simulator$(EXE)
	$(RUN_TEST)Solver$(EXE)
	$(RUN_TEST)State$(EXE)
	$(RUN_TEST)Up$(EXE)

clean:
	$(REMOVE_BUILD)
