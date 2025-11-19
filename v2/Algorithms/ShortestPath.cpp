#include "ShortestPath.hpp"
#include "Utilities.hpp"
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>

ShortestPathResult ShortestPathAlgorithm::shortestPath(int source, int target,
                                           const std::string& mode,
                                           const std::unordered_set<int>& forbidden_nodes,
                                           const std::unordered_set<std::string>& forbidden_road_types) const {
    ShortestPathResult result;
    result.possible = false;
    
    if (!graph.isValidNode(source) || !graph.isValidNode(target) ||
        forbidden_nodes.count(source) || forbidden_nodes.count(target)) {
        return result;
    }
    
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
            } else {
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
