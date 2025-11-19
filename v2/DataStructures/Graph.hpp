#ifndef GRAPH_HPP
#define GRAPH_HPP

#include "Node.hpp"
#include "Edge.hpp"
#include <nlohmann/json.hpp>
#include <vector>
#include <unordered_map>
#include <string>

using json = nlohmann::json;

class Graph {
private:
    std::vector<Node> nodes;
    std::unordered_map<int, Edge> edges;
    std::unordered_map<int, std::vector<int>> adjacency_list;
    std::unordered_map<std::string, std::vector<int>> poi_to_nodes;
    
    void buildPOIIndex();
    
public:
    bool loadFromJSON(const std::string& filename);
    
    // Graph access methods
    const Node& getNode(int id) const;
    const Edge& getEdge(int id) const;
    const std::vector<int>& getEdgesFromNode(int node_id) const;
    const std::vector<Node>& getAllNodes() const;
    
    // Graph modification methods
    bool removeEdge(int edge_id);
    bool restoreEdge(int edge_id);
    bool modifyEdge(int edge_id, const json& patch);
    
    // Utility methods
    double getEdgeTravelTime(const Edge& edge, double start_time = 0) const;
    std::vector<int> getNodesWithPOI(const std::string& poi) const;
    
    // Validation
    bool isValidNode(int node_id) const;
    bool isValidEdge(int edge_id) const;
};

#endif
