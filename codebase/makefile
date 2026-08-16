CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
INCLUDES = -I.

# Source files
GRAPH_SRCS = DataStructures/Graph.cpp
ALGO_SRCS = Algorithms/ShortestPath.cpp Algorithms/KNN.cpp Algorithms/KShortestPaths.cpp \
            Algorithms/AlternativePaths.cpp Algorithms/ApproximationAlgorithms.cpp
QUERY_SRCS = QueryProcessor.cpp

# Object files
GRAPH_OBJS = $(GRAPH_SRCS:.cpp=.o)
ALGO_OBJS = $(ALGO_SRCS:.cpp=.o)
QUERY_OBJS = $(QUERY_SRCS:.cpp=.o)

# Main source files for each phase
PHASE1_SRC = Phase1/main.cpp
PHASE2_SRC = Phase2/main.cpp
PHASE3_SRC = Phase3/main.cpp

# Executables
PHASE1_EXE = phase1
PHASE2_EXE = phase2
PHASE3_EXE = phase3

# JSON library (assuming nlohmann/json is header-only)
JSON_INCLUDE = -Ipath/to/nlohmann/json

all: $(PHASE1_EXE) $(PHASE2_EXE) $(PHASE3_EXE)

$(PHASE1_EXE): $(GRAPH_OBJS) $(ALGO_OBJS) $(QUERY_OBJS) $(PHASE1_SRC:.cpp=.o)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) $^ -o $@

$(PHASE2_EXE): $(GRAPH_OBJS) $(ALGO_OBJS) $(QUERY_OBJS) $(PHASE2_SRC:.cpp=.o)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) $^ -o $@

$(PHASE3_EXE): $(GRAPH_OBJS) $(ALGO_OBJS) $(QUERY_OBJS) $(PHASE3_SRC:.cpp=.o)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) $^ -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(JSON_INCLUDE) -c $< -o $@

clean:
	rm -f $(GRAPH_OBJS) $(ALGO_OBJS) $(QUERY_OBJS) \
	      $(PHASE1_SRC:.cpp=.o) $(PHASE2_SRC:.cpp=.o) $(PHASE3_SRC:.cpp=.o) \
	      $(PHASE1_EXE) $(PHASE2_EXE) $(PHASE3_EXE)

.PHONY: all clean
