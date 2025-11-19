#include "Algorithms.hpp"
#include <queue>
#include <unordered_map>
#include <limits>
#include <cmath>
#include <algorithm>

double Algorithms::euclideanDistance(const Node& a, const Node& b) const {
    double lat_diff = a.lat - b.lat;
    double lon_diff = a.lon - b.lon;
    return std::sqrt(lat_diff * lat_diff + lon_diff * lon_diff);
}

double Algorithms::heuristic(int node1, int node2) const {
    const Node& n1 = graph.getNode(node1);
    const Node& n2 = graph.getNode(node2);
    return euclideanDistance(n1, n2);
}

ShortestPathResult Algorithms::shortestPath(int source, int target,
                                           const std::string& mode,
                                           const std::unordered_set<int>& forbidden_nodes,
                                           const std::unordered_set<std::string>& forbidden_road_types) const {
    ShortestPathResult result;
    result.possible = false;
    
    if (!graph.isValidNode(source) || !graph.isValidNode(target) ||
        forbidden_nodes.count(source) || forbidden_nodes.count(target)) {
        return result;
    }
    
    // Priority queue: (cost, node, previous_edge)
    using QueueElement = std::pair<double, int>;
    std::priority_queue<QueueElement, std::vector<QueueElement>, std::greater<QueueElement>> pq;
    
    std::unordered_map<int, double> dist;
    std::unordered_map<int, int> prev_node;
    std::unordered_map<int, int> prev_edge;
    
    dist[source] = 0;
    pq.push({0, source});
    prev_node[source] = -1;
    prev_edge[source] = -1;
    
    while (!pq.empty()) {
        auto [current_dist, u] = pq.top();
        pq.pop();
        
        if (u == target) {
            result.possible = true;
            result.cost = current_dist;
            
            // Reconstruct path
            std::vector<int> path;
            int current = target;
            while (current != -1) {
                path.push_back(current);
                current = prev_node[current];
            }
            std::reverse(path.begin(), path.end());
            result.path = path;
            return result;
        }
        
        if (current_dist > dist[u]) {
            continue;
        }
        
        for (int edge_id : graph.getEdgesFromNode(u)) {
            const Edge& edge = graph.getEdge(edge_id);
            
            if (!edge.active) continue;
            if (forbidden_road_types.count(edge.road_type)) continue;
            
            int v = (edge.u == u) ? edge.v : edge.u;
            if (edge.oneway && edge.u != u) continue;
            if (forbidden_nodes.count(v)) continue;
            
            double edge_cost;
            if (mode == "time") {
                edge_cost = graph.getEdgeTravelTime(edge, current_dist);
            } else { // distance
                edge_cost = edge.length;
            }
            
            double new_dist = current_dist + edge_cost;
            
            if (!dist.count(v) || new_dist < dist[v]) {
                dist[v] = new_dist;
                prev_node[v] = u;
                prev_edge[v] = edge_id;
                pq.push({new_dist, v});
            }
        }
    }
    
    return result;
}

KNNResult Algorithms::knn(const std::string& poi, 
                         double query_lat, double query_lon, 
                         int k, const std::string& metric) const {
    KNNResult result;
    
    // Create a temporary node for the query point
    Node query_node;
    query_node.lat = query_lat;
    query_node.lon = query_lon;
    
    // Get all nodes with the specified POI
    std::vector<int> candidate_nodes = graph.getNodesWithPOI(poi);
    
    if (metric == "euclidean") {
        // Sort by Euclidean distance
        std::vector<std::pair<double, int>> distances;
        for (int node_id : candidate_nodes) {
            const Node& node = graph.getNode(node_id);
            double dist = euclideanDistance(query_node, node);
            distances.push_back({dist, node_id});
        }
        
        std::sort(distances.begin(), distances.end());
        
        for (int i = 0; i < std::min(k, static_cast<int>(distances.size())); i++) {
            result.nodes.push_back(distances[i].second);
        }
    } else { // shortest_path
        // Find the nearest node to query point (for routing)
        int nearest_node = -1;
        double min_euclidean = std::numeric_limits<double>::max();
        
        for (size_t i = 0; i < graph.getAllNodes().size(); i++) {
            if (!graph.isValidNode(i)) continue;
            const Node& node = graph.getNode(i);
            double dist = euclideanDistance(query_node, node);
            if (dist < min_euclidean) {
                min_euclidean = dist;
                nearest_node = i;
            }
        }
        
        if (nearest_node == -1) {
            return result;
        }
        
        // Calculate shortest path distances to all candidate nodes
        std::vector<std::pair<double, int>> distances;
        for (int node_id : candidate_nodes) {
            auto path_result = shortestPath(nearest_node, node_id, "distance");
            if (path_result.possible) {
                distances.push_back({path_result.cost, node_id});
            }
        }
        
        std::sort(distances.begin(), distances.end());
        
        for (int i = 0; i < std::min(k, static_cast<int>(distances.size())); i++) {
            result.nodes.push_back(distances[i].second);
        }
    }
    
    return result;
}