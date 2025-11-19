CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra
INCLUDE = -I.

# JSON library
JSON_INCLUDE = -I.

SRC_PHASE1 = SampleDriver.cpp Phase-1/Graph.cpp Phase-1/Algorithms.cpp Phase-1/QueryProcessor.cpp
SRC_PHASE2 = SampleDriver.cpp Phase-2/Graph.cpp Phase-2/Algorithms.cpp Phase-2/QueryProcessor.cpp

OBJ_PHASE1 = $(SRC_PHASE1:.cpp=.o)
OBJ_PHASE2 = $(SRC_PHASE2:.cpp=.o)


all: phase1 phase2 phase3

phase1: $(OBJ_PHASE1)
	$(CXX) $(CXXFLAGS) -o $@ $^

phase2: $(OBJ_PHASE2)
	$(CXX) $(CXXFLAGS) -o $@ $^

phase3:
	@echo "Phase 3 not implemented yet"

SampleDriver.o: SampleDriver.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDE) $(JSON_INCLUDE) -c $< -o $@

Phase-1/%.o: Phase-1/%.cpp Phase-1/%.hpp
	$(CXX) $(CXXFLAGS) $(INCLUDE) $(JSON_INCLUDE) -c $< -o $@

clean:
	rm -f phase1 phase2 phase3 *.o Phase-1/*.o Phase-2/*.o

.PHONY: all clean phase2 phase3
