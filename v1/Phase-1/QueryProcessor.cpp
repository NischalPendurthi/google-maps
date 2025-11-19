#include "QueryProcessor.hpp"
#include <unordered_set>

bool QueryProcessor::loadGraph(const std::string& graph_file) {
    return graph.loadFromJSON(graph_file);
}

json QueryProcessor::processQuery(const json& query) {
    json result;
    result["id"] = query["id"];
    
    std::string type = query["type"];
    
    if (type == "remove_edge") {
        int edge_id = query["edge_id"];
        bool done = graph.removeEdge(edge_id);
        result["done"] = done;
    }
    else if (type == "modify_edge") {
        int edge_id = query["edge_id"];
        json patch = query["patch"];
        bool done = graph.modifyEdge(edge_id, patch);
        result["done"] = done;
    }
    else if (type == "shortest_path") {
        int source = query["source"];
        int target = query["target"];
        std::string mode = query["mode"];
        
        std::unordered_set<int> forbidden_nodes;
        std::unordered_set<std::string> forbidden_road_types;
        
        if (query.contains("constraints")) {
            auto constraints = query["constraints"];
            if (constraints.contains("forbidden_nodes")) {
                for (const auto& node_id_json : constraints["forbidden_nodes"]) {
                    int node_id = node_id_json.get<int>(); // Explicit conversion
                    forbidden_nodes.insert(node_id);
                }
            }
            if (constraints.contains("forbidden_road_types")) {
                for (const auto& road_type_json : constraints["forbidden_road_types"]) {
                    std::string road_type = road_type_json.get<std::string>(); // Explicit conversion
                    forbidden_road_types.insert(road_type);
                }
            }
        }
        
        auto path_result = algorithms.shortestPath(source, target, mode, 
                                                 forbidden_nodes, forbidden_road_types);
        
        result["possible"] = path_result.possible;
        if (path_result.possible) {
            if (mode == "time") {
                result["minimum_time"] = path_result.cost;
            } else {
                result["minimum_distance"] = path_result.cost;
            }
            result["path"] = path_result.path;
        }
    }
    else if (type == "knn") {
        std::string poi = query["poi"];
        double lat = query["query_point"]["lat"];
        double lon = query["query_point"]["lon"];
        int k = query["k"];
        std::string metric = query["metric"];
        
        auto knn_result = algorithms.knn(poi, lat, lon, k, metric);
        result["nodes"] = knn_result.nodes;
    }
    
    return result;
}