#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <nlohmann/json.hpp>
#include <vector>
#include <unordered_map>
#include <string>
#include <unordered_set>
#include <functional>

using json = nlohmann::json;

struct Node {
    int id;
    double lat;
    double lon;
    std::vector<std::string> pois;
};

struct Edge {
    int id;
    int u, v;
    double length;
    double average_time;
    std::vector<double> speed_profile; // 96 slots for 15-min intervals
    bool oneway;
    std::string road_type;
    bool active = true;
    
    // Store original values for restoration
    double original_length;
    double original_average_time;
    std::vector<double> original_speed_profile;
    std::string original_road_type;
};

class Graph {
private:
    std::vector<Node> nodes;
    std::unordered_map<int, Edge> edges; // edge_id -> Edge
    std::unordered_map<int, std::vector<int>> adjacency_list; // node_id -> list of edge_ids
    
    // For KNN queries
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
    bool removeEdge( int edge_id );
    bool restoreEdge( int edge_id );

    bool modifyEdge( int edge_id , const json& patch );
    
    // Utility methods
    double getEdgeTravelTime(const Edge& edge, double start_time = 0) const;
    std::vector<int> getNodesWithPOI(const std::string& poi) const;
    
    // Validation
    bool isValidNode(int node_id) const;
    bool isValidEdge(int edge_id) const;
};

#endif