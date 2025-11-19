#include "ApproximationAlgorithms.hpp"
#include <queue>
#include <unordered_map>
#include <limits>
#include <algorithm>
#include <random>
#include <chrono>

double ApproximationAlgorithms::heuristic(int node1, int node2) const {
    const Node& n1 = graph.getNode(node1);
    const Node& n2 = graph.getNode(node2);
    return Utilities::euclideanDistance(n1, n2);
}

double ApproximationAlgorithms::bidirectionalDijkstra(int source, int target, const std::string& mode) const {
    if (source == target) return 0.0;

    auto start_time = std::chrono::high_resolution_clock::now();

    // Forward search
    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> forward_pq;
    std::unordered_map<int, double> forward_dist;
    forward_dist[source] = 0.0;
    forward_pq.push({ 0.0, source });

    // Backward search  
    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> backward_pq;
    std::unordered_map<int, double> backward_dist;
    backward_dist[target] = 0.0;
    backward_pq.push({ 0.0, target });

    std::unordered_set<int> forward_visited, backward_visited;
    double best_distance = std::numeric_limits<double>::infinity();

    while (!forward_pq.empty() && !backward_pq.empty()) {
        // Check time budget periodically
        auto current_time = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(current_time - start_time);
        if (elapsed.count() > 1000) { // 1ms timeout for single query
            break;
        }

        // Forward step
        if (!forward_pq.empty()) {
            auto [f_dist, u] = forward_pq.top();
            forward_pq.pop();

            if (f_dist > best_distance) continue;
            if (forward_visited.count(u)) continue;
            forward_visited.insert(u);

            // Check meeting point
            if (backward_visited.count(u)) {
                best_distance = std::min(best_distance, f_dist + backward_dist[u]);
            }

            for (int edge_id : graph.getEdgesFromNode(u)) {
                const Edge& edge = graph.getEdge(edge_id);
                if (!edge.active) continue;

                int v = (edge.u == u) ? edge.v : edge.u;
                if (edge.oneway && edge.u != u) continue;

                double edge_cost = (mode == "time") ? graph.getEdgeTravelTime(edge, f_dist) : edge.length;
                double new_dist = f_dist + edge_cost;

                if (!forward_dist.count(v) || new_dist < forward_dist[v]) {
                    forward_dist[v] = new_dist;
                    forward_pq.push({ new_dist, v });
                }
            }
        }

        // Backward step
        if (!backward_pq.empty()) {
            auto [b_dist, u] = backward_pq.top();
            backward_pq.pop();

            if (b_dist > best_distance) continue;
            if (backward_visited.count(u)) continue;
            backward_visited.insert(u);

            // Check meeting point
            if (forward_visited.count(u)) {
                best_distance = std::min(best_distance, b_dist + forward_dist[u]);
            }

            for (int edge_id : graph.getEdgesFromNode(u)) {
                const Edge& edge = graph.getEdge(edge_id);
                if (!edge.active) continue;

                int v = (edge.u == u) ? edge.v : edge.u;
                if (edge.oneway && edge.v != u) continue;

                double edge_cost = (mode == "time") ? graph.getEdgeTravelTime(edge, b_dist) : edge.length;
                double new_dist = b_dist + edge_cost;

                if (!backward_dist.count(v) || new_dist < backward_dist[v]) {
                    backward_dist[v] = new_dist;
                    backward_pq.push({ new_dist, v });
                }
            }
        }
    }

    return std::isinf(best_distance) ? -1.0 : best_distance;
}

double ApproximationAlgorithms::aStarSearch(int source, int target, const std::string& mode) const {
    if (source == target) return 0.0;

    auto start_time = std::chrono::high_resolution_clock::now();

    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> pq;
    std::unordered_map<int, double> dist;
    std::unordered_map<int, double> f_score;

    dist[source] = 0.0;
    double h = heuristic(source, target);
    f_score[source] = h;
    pq.push({ h, source });

    int expansion_limit = 1000; // Limit expansions for approximation
    int expansions = 0;

    while (!pq.empty() && expansions < expansion_limit) {
        auto current_time = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(current_time - start_time);
        if (elapsed.count() > 500) { // 0.5ms timeout
            break;
        }

        auto [f_val, u] = pq.top();
        pq.pop();
        expansions++;

        if (u == target) {
            return dist[u];
        }

        if (f_val > f_score[u]) continue;

        for (int edge_id : graph.getEdgesFromNode(u)) {
            const Edge& edge = graph.getEdge(edge_id);
            if (!edge.active) continue;

            int v = (edge.u == u) ? edge.v : edge.u;
            if (edge.oneway && edge.u != u) continue;

            double edge_cost = (mode == "time") ? graph.getEdgeTravelTime(edge, dist[u]) : edge.length;
            double new_dist = dist[u] + edge_cost;

            if (!dist.count(v) || new_dist < dist[v]) {
                dist[v] = new_dist;
                double new_f = new_dist + heuristic(v, target);
                f_score[v] = new_f;
                pq.push({ new_f, v });
            }
        }
    }

    // Fallback: return current best estimate or -1 if not found
    return dist.count(target) ? dist[target] : -1.0;
}

double ApproximationAlgorithms::landmarkBasedApproximation(int source, int target, const std::string& mode) const {
    if (source == target) return 0.0;

    // Select random landmarks (in practice, should precompute good landmarks)
    static std::vector<int> landmarks;
    if (landmarks.empty()) {
        std::vector<int> all_nodes;
        for (const auto& node : graph.getAllNodes()) {
            if (graph.isValidNode(node.id)) {
                all_nodes.push_back(node.id);
            }
        }

        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(all_nodes.begin(), all_nodes.end(), g);

        int num_landmarks = std::min(5, static_cast<int>(all_nodes.size()) / 10);
        for (int i = 0; i < num_landmarks && i < static_cast<int>(all_nodes.size()); i++) {
            landmarks.push_back(all_nodes[i]);
        }
    }

    if (landmarks.empty()) {
        return aStarSearch(source, target, mode); // Fallback
    }

    double max_lower_bound = 0.0;

    for (int landmark : landmarks) {
        // Use triangle inequality: dist(s,t) >= |dist(s,l) - dist(t,l)|
        auto dist_to_landmark = shortestPathAlgo.shortestPath(source, landmark, mode);
        auto dist_from_landmark = shortestPathAlgo.shortestPath(landmark, target, mode);

        if (dist_to_landmark.possible && dist_from_landmark.possible) {
            double lower_bound = std::abs(dist_to_landmark.cost - dist_from_landmark.cost);
            max_lower_bound = std::max(max_lower_bound, lower_bound);
        }
    }

    // Use A* with the landmark-based lower bound as heuristic
    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> pq;
    std::unordered_map<int, double> dist;

    dist[source] = 0.0;
    pq.push({ max_lower_bound, source });

    int expansion_limit = 500;
    int expansions = 0;

    while (!pq.empty() && expansions < expansion_limit) {
        auto [f_val, u] = pq.top();
        pq.pop();
        expansions++;

        if (u == target) {
            return dist[u];
        }

        for (int edge_id : graph.getEdgesFromNode(u)) {
            const Edge& edge = graph.getEdge(edge_id);
            if (!edge.active) continue;

            int v = (edge.u == u) ? edge.v : edge.u;
            if (edge.oneway && edge.u != u) continue;

            double edge_cost = (mode == "time") ? graph.getEdgeTravelTime(edge, dist[u]) : edge.length;
            double new_dist = dist[u] + edge_cost;

            if (!dist.count(v) || new_dist < dist[v]) {
                dist[v] = new_dist;
                double heuristic_val = std::max(max_lower_bound, heuristic(v, target));
                pq.push({ new_dist + heuristic_val, v });
            }
        }
    }

    return dist.count(target) ? dist[target] : -1.0;
}

double ApproximationAlgorithms::hierarchicalApproximation(int source, int target, const std::string& mode) const {
    // Simple hierarchical approach: use Euclidean distance as approximation
    // In a full implementation, this would use a precomputed hierarchy

    if (source == target) return 0.0;

    const Node& s_node = graph.getNode(source);
    const Node& t_node = graph.getNode(target);

    double euclidean_dist = Utilities::euclideanDistance(s_node, t_node);

    // Scale factor based on road network characteristics
    // This is a very rough approximation - real hierarchical methods are more complex
    double scale_factor = 1.5;

    return euclidean_dist * scale_factor;
}

ApproxShortestPathResult ApproximationAlgorithms::approxShortestPathBatch(const std::vector<BatchQuery>& queries,
                                                            const std::string& mode,
                                                            double time_budget_ms,
                                                            double acceptable_error_percent) const {
    ApproxShortestPathResult result;
    result.distances.resize(queries.size(), -1.0);
    result.possible.resize(queries.size(), false);

    auto start_time = std::chrono::high_resolution_clock::now();
    double time_budget_us = time_budget_ms * 1000.0; // Convert to microseconds

    // Strategy selection based on time budget and query count
    int strategy = 0;
    if (queries.size() > 50) {
        strategy = 3; // Use fastest method for large batches
    }
    else if (time_budget_ms < 10.0) {
        strategy = 2; // Use medium-fast method for tight budgets
    }
    else {
        strategy = 1; // Use balanced method
    }

    for (size_t i = 0; i < queries.size(); i++) {
        // Check time budget
        auto current_time = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(current_time - start_time);
        if (elapsed.count() > time_budget_us) {
            // Time budget exceeded - mark remaining queries as failed
            for (size_t j = i; j < queries.size(); j++) {
                result.distances[j] = -1.0;
                result.possible[j] = false;
            }
            break;
        }

        const auto& query = queries[i];
        double approx_dist = -1.0;

        switch (strategy) {
        case 0: // Bidirectional Dijkstra (most accurate)
            approx_dist = bidirectionalDijkstra(query.source, query.target, mode);
            break;

        case 1: // A* Search (balanced)
            approx_dist = aStarSearch(query.source, query.target, mode);
            break;

        case 2: // Landmark-based (fast)
            approx_dist = landmarkBasedApproximation(query.source, query.target, mode);
            break;

        case 3: // Hierarchical (fastest)
            approx_dist = hierarchicalApproximation(query.source, query.target, mode);
            break;
        }

        if (approx_dist >= 0.0) {
            result.distances[i] = approx_dist;
            result.possible[i] = true;
        }
        else {
            // Fallback: try exact shortest path if time permits
            auto fallback_start = std::chrono::high_resolution_clock::now();
            auto exact_result = shortestPathAlgo.shortestPath(query.source, query.target, mode);
            auto fallback_end = std::chrono::high_resolution_clock::now();
            auto fallback_time = std::chrono::duration_cast<std::chrono::microseconds>(fallback_end - fallback_start);

            // Check if we can afford the fallback
            if (elapsed.count() + fallback_time.count() <= time_budget_us) {
                if (exact_result.possible) {
                    result.distances[i] = exact_result.cost;
                    result.possible[i] = true;
                }
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto total_time = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    result.total_processing_time = total_time.count() / 1000.0; // Convert to milliseconds

    return result;
}
