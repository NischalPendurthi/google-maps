#include "KNN.hpp"
#include "Utilities.hpp"
#include <algorithm>
#include <limits>

KNNResult KNNAlgorithm::knn(const std::string& poi, 
                         double query_lat, double query_lon, 
                         int k, const std::string& metric) const {
    KNNResult result;
    
    Node query_node;
    query_node.lat = query_lat;
    query_node.lon = query_lon;
    
    std::vector<int> candidate_nodes = graph.getNodesWithPOI(poi);
    
    if (metric == "euclidean") {
        std::vector<std::pair<double, int>> distances;
        for (int node_id : candidate_nodes) {
            const Node& node = graph.getNode(node_id);
            double dist = Utilities::euclideanDistance(query_node, node);
            distances.push_back({dist, node_id});
        }
        
        std::sort(distances.begin(), distances.end());
        
        for (int i = 0; i < std::min(k, static_cast<int>(distances.size())); i++) {
            result.nodes.push_back(distances[i].second);
        }
    } else {
        int nearest_node = -1;
        double min_euclidean = std::numeric_limits<double>::max();
        
        for (size_t i = 0; i < graph.getAllNodes().size(); i++) {
            if (!graph.isValidNode(i)) continue;
            const Node& node = graph.getNode(i);
            double dist = Utilities::euclideanDistance(query_node, node);
            if (dist < min_euclidean) {
                min_euclidean = dist;
                nearest_node = i;
            }
        }
        
        if (nearest_node == -1) {
            return result;
        }
        
        std::vector<std::pair<double, int>> distances;
        for (int node_id : candidate_nodes) {
            auto path_result = shortestPathAlgo.shortestPath(nearest_node, node_id, "distance");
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
