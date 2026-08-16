#include "Graph.hpp"
#include <fstream>
#include <iostream>
#include <cmath>

bool Graph::loadFromJSON(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Failed to open graph file: " << filename << std::endl;
        return false;
    }
    
    json graph_json;
    file >> graph_json;
    
    // Load nodes
    for (const auto& node_json : graph_json["nodes"]) {
        Node node;
        node.id = node_json["id"];
        node.lat = node_json["lat"];
        node.lon = node_json["lon"];
        
        if (node_json.contains("pois")) {
            for (const auto& poi : node_json["pois"]) {
                node.pois.push_back(poi);
            }
        }
        
if (static_cast<size_t>(node.id) >= nodes.size()) {
    nodes.resize(node.id + 1);
}
        nodes[node.id] = node;
    }
    
    // Load edges
    for (const auto& edge_json : graph_json["edges"]) {
        Edge edge;
        edge.id = edge_json["id"];
        edge.u = edge_json["u"];
        edge.v = edge_json["v"];
        edge.length = edge_json["length"];
        edge.average_time = edge_json["average_time"];
        edge.oneway = edge_json["oneway"];
        edge.road_type = edge_json["road_type"];
        
        // Store original values
        edge.original_length = edge.length;
        edge.original_average_time = edge.average_time;
        edge.original_road_type = edge.road_type;
        
        if (edge_json.contains("speed_profile")) {
            edge.speed_profile = edge_json["speed_profile"].get<std::vector<double>>();
            edge.original_speed_profile = edge.speed_profile;
        }
        
        edges[edge.id] = edge;
        
        // Build adjacency list
        adjacency_list[edge.u].push_back(edge.id);
        if (!edge.oneway) {
            adjacency_list[edge.v].push_back(edge.id);
        }
    }
    
    buildPOIIndex();
    return true;
}

void Graph::buildPOIIndex() {
    for (const auto& node : nodes) {
        for (const auto& poi : node.pois) {
            std::string poi_lower = poi;
            std::transform(poi_lower.begin(), poi_lower.end(), poi_lower.begin(), ::tolower);
            poi_to_nodes[poi_lower].push_back(node.id);
        }
    }
}

const Node& Graph::getNode( int id ) const {
    assert( isValidNode( id ) && "Invalid node ID passed to getNode()" );
    return nodes [ id ];
}

const Edge& Graph::getEdge(int id) const {
    return edges.at(id);
}

const std::vector<int>& Graph::getEdgesFromNode(int node_id) const {
    static const std::vector<int> empty_vec;
    auto it = adjacency_list.find(node_id);
    if (it != adjacency_list.end()) {
        return it->second;
    }
    return empty_vec;
}

const std::vector<Node>& Graph::getAllNodes() const {
    return nodes;
}

bool Graph::removeEdge(int edge_id) {
    auto it = edges.find(edge_id);
    if (it == edges.end() || !it->second.active) {
        return false;
    }
    it->second.active = false;
    return true;
}

bool Graph::restoreEdge( int edge_id ) {
    auto it = edges.find( edge_id );
    if ( it == edges.end( ) || it->second.active ) {
        return false;
    }
    it->second.active = true;
    return true;
}


bool Graph::modifyEdge(int edge_id, const json& patch) {
    auto it = edges.find(edge_id);
    if (it == edges.end() || patch.empty()) {
        return false;
    }
    
    Edge& edge = it->second;
    
    // Reactivate if it was removed
    edge.active = true;
    
    if (patch.contains("length")) {
        edge.length = patch["length"];
    }
    if (patch.contains("average_time")) {
        edge.average_time = patch["average_time"];
    }
    if (patch.contains("speed_profile")) {
        edge.speed_profile = patch["speed_profile"].get<std::vector<double>>();
    }
    if (patch.contains("road_type")) {
        edge.road_type = patch["road_type"];
    }
    
    return true;
}

double Graph::getEdgeTravelTime(const Edge& edge, double start_time) const {
    if (!edge.speed_profile.empty()) {
        // Convert start_time to 15-min slot (0-95)
        int slot = static_cast<int>(start_time / 900) % 96; // 900 seconds = 15 minutes
        double speed = edge.speed_profile[slot];
        return edge.length / speed;
    }
    return edge.average_time;
}

std::vector<int> Graph::getNodesWithPOI(const std::string& poi) const {
    std::string poi_lower = poi;
    std::transform(poi_lower.begin(), poi_lower.end(), poi_lower.begin(), ::tolower);
    
    auto it = poi_to_nodes.find(poi_lower);
    if (it != poi_to_nodes.end()) {
        return it->second;
    }
    return {};
}

// Line 158: Fix signedness warning  
bool Graph::isValidNode(int node_id) const {
    return node_id >= 0 && static_cast<size_t>(node_id) < nodes.size();
}

bool Graph::isValidEdge(int edge_id) const {
    return edges.find(edge_id) != edges.end();
}
