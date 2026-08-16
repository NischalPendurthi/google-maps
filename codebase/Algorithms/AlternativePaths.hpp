#ifndef ALTERNATIVE_PATHS_HPP
#define ALTERNATIVE_PATHS_HPP

#include "../DataStructures/Graph.hpp"
#include "../DataStructures/QueryTypes.hpp"
#include "ShortestPath.hpp"
#include "KShortestPaths.hpp"

class AlternativePathsAlgorithm {
private:
    const Graph& graph;
    ShortestPathAlgorithm shortestPathAlgo;
    KShortestPathsAlgorithm kShortestPathsAlgo;
    
public:
    AlternativePathsAlgorithm(const Graph& g) : graph(g), shortestPathAlgo(g), kShortestPathsAlgo(g) {}
    
    // Public methods that can be used by Algorithms facade
    double calculatePathOverlap(const std::vector<int>& path1, const std::vector<int>& path2) const;
    double calculatePathPenalty(const Path& path, const Path& best_path, const HeuristicParams& params) const;
    std::vector<Path> generateAlternativePaths(int source, int target, const std::string& mode, int num_alternatives) const;
    PathSet kShortestPathsHeuristic(int source, int target, int k, const std::string& mode, const HeuristicParams& params) const;
};

#endif
