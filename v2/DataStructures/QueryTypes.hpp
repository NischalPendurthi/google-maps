#ifndef QUERY_TYPES_HPP
#define QUERY_TYPES_HPP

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

#endif
