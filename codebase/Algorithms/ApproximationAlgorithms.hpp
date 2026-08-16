#ifndef APPROXIMATION_ALGORITHMS_HPP
#define APPROXIMATION_ALGORITHMS_HPP

#include "../DataStructures/Graph.hpp"
#include "../DataStructures/QueryTypes.hpp"
#include "ShortestPath.hpp"
#include "Utilities.hpp"
#include <chrono>
#include <random>
#include <vector>

class ApproximationAlgorithms {
private:
    const Graph& graph;
    ShortestPathAlgorithm shortestPathAlgo;
    
    double heuristic(int node1, int node2) const;
    
public:
    ApproximationAlgorithms(const Graph& g) : graph(g), shortestPathAlgo(g) {}
    
    // Public methods
    double bidirectionalDijkstra(int source, int target, const std::string& mode) const;
    double aStarSearch(int source, int target, const std::string& mode) const;
    double landmarkBasedApproximation(int source, int target, const std::string& mode) const;
    double hierarchicalApproximation(int source, int target, const std::string& mode) const;
    ApproxShortestPathResult approxShortestPathBatch(const std::vector<BatchQuery>& queries,
                                                    const std::string& mode,
                                                    double time_budget_ms,
                                                    double acceptable_error_percent) const;
};

#endif
