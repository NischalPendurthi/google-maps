#ifndef ALGORITHMS_HPP
#define ALGORITHMS_HPP

#include "Graph.hpp"
#include <unordered_set>
#include <functional>

struct ShortestPathResult {
    bool possible;
    double cost;
    std::vector<int> path;
};

struct KNNResult {
    std::vector<int> nodes;
};


class Algorithms {
private:
    const Graph& graph;
    
    double euclideanDistance(const Node& a, const Node& b) const;
    double heuristic(int node1, int node2) const;
    
public:
    Algorithms(const Graph& g) : graph(g) {}
    
    ShortestPathResult shortestPath(int source, int target, 
                                   const std::string& mode,
                                   const std::unordered_set<int>& forbidden_nodes = {},
                                   const std::unordered_set<std::string>& forbidden_road_types = {}) const;
    
    KNNResult knn(const std::string& poi, 
                  double query_lat, double query_lon, 
                  int k , const std::string& metric ) const;
    
};

#endif