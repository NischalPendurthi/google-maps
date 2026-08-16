#ifndef K_SHORTEST_PATHS_HPP
#define K_SHORTEST_PATHS_HPP

#include "../DataStructures/Graph.hpp"
#include "../DataStructures/QueryTypes.hpp"
#include "ShortestPath.hpp"
#include <unordered_set>

class KShortestPathsAlgorithm {
private:
    const Graph& graph;
    ShortestPathAlgorithm shortestPathAlgo;
    
public:
    KShortestPathsAlgorithm(const Graph& g) : graph(g), shortestPathAlgo(g) {}
    
    PathSet kShortestPathsExact(int source, int target, int k, const std::string& mode) const;
};

#endif
