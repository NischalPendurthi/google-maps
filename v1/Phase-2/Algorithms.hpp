
#ifndef ALGORITHMS_HPP
#define ALGORITHMS_HPP

#include "Graph.hpp"
#include <unordered_set>
#include <functional>
#include <vector>
#include <string>

struct ShortestPathResult {
    bool possible;
    double cost;
    std::vector<int> path;
};

struct KNNResult {
    std::vector<int> nodes;
};

struct Path {
    std::vector<int> nodes;
    double cost;
};

struct PathSet {
    std::vector<Path> paths;
    bool success;
};

struct HeuristicParams {
    double overlap_penalty;
    double distance_penalty;
};

struct BatchQuery {
    int source;
    int target;
};

struct ApproxShortestPathResult {
    std::vector<double> distances;
    std::vector<bool> possible;
    double total_processing_time;
};

class Algorithms {
private:
    const Graph& graph;

    double euclideanDistance( const Node& a , const Node& b ) const;
    double heuristic( int node1 , int node2 ) const;

    // Helper methods for heuristic k-shortest paths
    double calculatePathOverlap( const std::vector<int>& path1 , const std::vector<int>& path2 ) const;
    std::vector<Path> generateAlternativePaths( int source , int target , const std::string& mode , int num_alternatives ) const;

    // Helper methods for approximate shortest path
    double bidirectionalDijkstra( int source , int target , const std::string& mode ) const;
    double aStarSearch( int source , int target , const std::string& mode ) const;
    double landmarkBasedApproximation( int source , int target , const std::string& mode ) const;
    double hierarchicalApproximation( int source , int target , const std::string& mode ) const;

public:
    Algorithms( const Graph& g ) : graph( g ) { }

    ShortestPathResult shortestPath( int source , int target ,
                                   const std::string& mode ,
                                   const std::unordered_set<int>& forbidden_nodes = {} ,
                                   const std::unordered_set<std::string>& forbidden_road_types = {} ) const;

    KNNResult knn( const std::string& poi ,
                  double query_lat , double query_lon ,
                  int k , const std::string& metric ) const;

    PathSet kShortestPathsExact( int source , int target , int k , const std::string& mode ) const;

    PathSet kShortestPathsHeuristic( int source , int target , int k , const std::string& mode ,
                                   const HeuristicParams& params ) const;

    ApproxShortestPathResult approxShortestPathBatch( const std::vector<BatchQuery>& queries ,
                                                    const std::string& mode ,
                                                    double time_budget_ms ,
                                                    double acceptable_error_percent ) const;
    double calculatePathPenalty( const Path& path , const Path& best_path , const HeuristicParams& params ) const;

};

#endif