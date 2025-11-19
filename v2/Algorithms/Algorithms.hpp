#ifndef ALGORITHMS_HPP
#define ALGORITHMS_HPP

#include "../DataStructures/Graph.hpp"
#include "../DataStructures/QueryTypes.hpp"
#include "ShortestPath.hpp"
#include "KNN.hpp"
#include "KShortestPaths.hpp"
#include "AlternativePaths.hpp"
#include "ApproximationAlgorithms.hpp"
#include <unordered_set>

class Algorithms {
private:
    const Graph& graph;
    ShortestPathAlgorithm shortestPathAlgo;
    KNNAlgorithm knnAlgo;
    KShortestPathsAlgorithm kShortestPathsAlgo;
    AlternativePathsAlgorithm alternativePathsAlgo;
    ApproximationAlgorithms approxAlgos;
    
public:
    Algorithms(const Graph& g) : 
        graph(g), 
        shortestPathAlgo(g),
        knnAlgo(g),
        kShortestPathsAlgo(g),
        alternativePathsAlgo(g),
        approxAlgos(g) {}
    
    // Shortest Path
    ShortestPathResult shortestPath(int source, int target,
                                   const std::string& mode,
                                   const std::unordered_set<int>& forbidden_nodes = {},
                                   const std::unordered_set<std::string>& forbidden_road_types = {}) const {
        return shortestPathAlgo.shortestPath(source, target, mode, forbidden_nodes, forbidden_road_types);
    }
    
    // KNN
    KNNResult knn(const std::string& poi,
                  double query_lat, double query_lon,
                  int k, const std::string& metric) const {
        return knnAlgo.knn(poi, query_lat, query_lon, k, metric);
    }
    
    // K Shortest Paths - Exact
    PathSet kShortestPathsExact(int source, int target, int k, const std::string& mode) const {
        return kShortestPathsAlgo.kShortestPathsExact(source, target, k, mode);
    }
    
    // K Shortest Paths - Heuristic
    PathSet kShortestPathsHeuristic(int source, int target, int k, const std::string& mode,
                                   const HeuristicParams& params) const {
        return alternativePathsAlgo.kShortestPathsHeuristic(source, target, k, mode, params);
    }
    
    // Path Penalty Calculation
    double calculatePathPenalty(const Path& path, const Path& best_path, const HeuristicParams& params) const {
        return alternativePathsAlgo.calculatePathPenalty(path, best_path, params);
    }
    
    // Alternative Paths Generation
    std::vector<Path> generateAlternativePaths(int source, int target, const std::string& mode, int num_alternatives) const {
        return alternativePathsAlgo.generateAlternativePaths(source, target, mode, num_alternatives);
    }
    
    // Path Overlap Calculation
    double calculatePathOverlap(const std::vector<int>& path1, const std::vector<int>& path2) const {
        return alternativePathsAlgo.calculatePathOverlap(path1, path2);
    }
    
    // Approximation Algorithms
    ApproxShortestPathResult approxShortestPathBatch(const std::vector<BatchQuery>& queries,
                                                    const std::string& mode,
                                                    double time_budget_ms,
                                                    double acceptable_error_percent) const {
        return approxAlgos.approxShortestPathBatch(queries, mode, time_budget_ms, acceptable_error_percent);
    }
    
    // Individual approximation methods (useful for Phase 3)
    double bidirectionalDijkstra(int source, int target, const std::string& mode) const {
        return approxAlgos.bidirectionalDijkstra(source, target, mode);
    }
    
    double aStarSearch(int source, int target, const std::string& mode) const {
        return approxAlgos.aStarSearch(source, target, mode);
    }
    
    double landmarkBasedApproximation(int source, int target, const std::string& mode) const {
        return approxAlgos.landmarkBasedApproximation(source, target, mode);
    }
    
    double hierarchicalApproximation(int source, int target, const std::string& mode) const {
        return approxAlgos.hierarchicalApproximation(source, target, mode);
    }
    
    // Utility methods
    double heuristic(int node1, int node2) const {
        const Node& n1 = graph.getNode(node1);
        const Node& n2 = graph.getNode(node2);
        double lat_diff = n1.lat - n2.lat;
        double lon_diff = n1.lon - n2.lon;
        return std::sqrt(lat_diff * lat_diff + lon_diff * lon_diff);
    }
};

#endif
