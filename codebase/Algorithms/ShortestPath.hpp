#ifndef SHORTEST_PATH_HPP
#define SHORTEST_PATH_HPP

#include "../DataStructures/Graph.hpp"
#include "../DataStructures/QueryTypes.hpp"
#include <unordered_set>

class ShortestPathAlgorithm {
private:
    const Graph& graph;
    
public:
    ShortestPathAlgorithm(const Graph& g) : graph(g) {}
    
    ShortestPathResult shortestPath(int source, int target,
                                   const std::string& mode,
                                   const std::unordered_set<int>& forbidden_nodes = {},
                                   const std::unordered_set<std::string>& forbidden_road_types = {}) const;
};

#endif
