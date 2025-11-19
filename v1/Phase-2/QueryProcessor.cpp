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
    else if (type == "k_shortest_paths") {
        int source = query["source"];
        int target = query["target"];
        int k = query["k"];
        std::string mode = query["mode"];

        auto ksp_result = algorithms.kShortestPathsExact(source, target, k, mode);
        result["success"] = ksp_result.success;
        if (ksp_result.success) {
            json paths_json = json::array();
            for (const auto& path : ksp_result.paths) {
                json path_json;
                path_json["path"] = path.nodes;
                path_json["length"] = path.cost;
                paths_json.push_back(path_json);
            }
            result["paths"] = paths_json;
        }
    }
    else if (type == "k_shortest_paths_heuristic") {
        int source = query["source"];
        int target = query["target"];
        int k = query["k"];
        std::string mode = "distance"; // Default to distance for heuristic
        
        // Parse heuristic parameters
        HeuristicParams params;
        if (query.contains("heuristic")) {
            auto heuristic_json = query["heuristic"];
            params.overlap_penalty = heuristic_json["overlap_penalty"];
            params.distance_penalty = heuristic_json["distance_penalty"];
        } else {
            // Default parameters if not specified
            params.overlap_penalty = 0.7;
            params.distance_penalty = 0.3;
        }
        
        auto ksp_result = algorithms.kShortestPathsHeuristic(source, target, k, mode, params);
        result["success"] = ksp_result.success;
        if (ksp_result.success) {
            json paths_json = json::array();
            for (const auto& path : ksp_result.paths) {
                json path_json;
                path_json["path"] = path.nodes;
                path_json["length"] = path.cost;
                
                // Calculate penalty for this path (optional - for debugging/analysis)
                if (!ksp_result.paths.empty()) {
                    double penalty = algorithms.calculatePathPenalty(path, ksp_result.paths[0], params);
                    path_json["penalty"] = penalty;
                }
                
                paths_json.push_back(path_json);
            }
            result["paths"] = paths_json;
        }
    }
    else if (type == "approx_shortest_path") {
        std::vector<BatchQuery> batch_queries;
        std::string mode = "distance"; // Default mode
        
        // Parse batch queries
        for (const auto& q : query["queries"]) {
            BatchQuery batch_query;
            batch_query.source = q["source"];
            batch_query.target = q["target"];
            batch_queries.push_back(batch_query);
        }
        
        double time_budget_ms = query["time_budget_ms"];
        double acceptable_error_pct = query["acceptable_error_pct"];
        
        auto approx_result = algorithms.approxShortestPathBatch(batch_queries, mode, time_budget_ms, acceptable_error_pct);
        
        result["distances"] = approx_result.distances;
        result["processing_time_ms"] = approx_result.total_processing_time;
        
        // Calculate success rate
        int successful_queries = 0;
        for (bool possible : approx_result.possible) {
            if (possible) successful_queries++;
        }
        result["success_rate"] = static_cast<double>(successful_queries) / batch_queries.size();
    }

    return result;
}