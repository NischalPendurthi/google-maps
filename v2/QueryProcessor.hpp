#ifndef QUERYPROCESSOR_HPP
#define QUERYPROCESSOR_HPP

#include "./DataStructures/Graph.hpp"
#include "./Algorithms/Algorithms.hpp"
#include <nlohmann/json.hpp>

class QueryProcessor {
private:
    Graph graph;
    Algorithms algorithms;
    
public:
    QueryProcessor() : algorithms(graph) {}
    
    bool loadGraph(const std::string& graph_file);
    json processQuery(const json& query);
};

#endif
