#include "AlternativePaths.hpp"
#include "Utilities.hpp"
#include <unordered_set>
#include <algorithm>
#include <string>

double AlternativePathsAlgorithm::calculatePathOverlap(const std::vector<int>& path1, const std::vector<int>& path2) const {
    if (path1.empty() || path2.empty()) return 0.0;

    auto pathToEdgeSet = [](const std::vector<int>& path) {
        std::unordered_set<std::string> edge_set;
        for (size_t i = 0; i + 1 < path.size(); i++) {
            std::string edge_key = std::to_string(std::min(path[i], path[i + 1])) + "-" +
                                  std::to_string(std::max(path[i], path[i + 1]));
            edge_set.insert(edge_key);
        }
        return edge_set;
    };

    auto edges1 = pathToEdgeSet(path1);
    auto edges2 = pathToEdgeSet(path2);

    int intersection = 0;
    for (const auto& edge : edges1) {
        if (edges2.count(edge)) {
            intersection++;
        }
    }

    int union_size = edges1.size() + edges2.size() - intersection;
    if (union_size == 0) return 0.0;

    return static_cast<double>(intersection) / union_size;
}

double AlternativePathsAlgorithm::calculatePathPenalty(const Path& path, const Path& best_path, const HeuristicParams& params) const {
    if (path.nodes == best_path.nodes) {
        return 0.0;
    }

    double overlap = calculatePathOverlap(path.nodes, best_path.nodes);
    double overlap_penalty = overlap * params.overlap_penalty;

    double distance_penalty = 0.0;
    if (best_path.cost > 0) {
        double cost_ratio = (path.cost - best_path.cost) / best_path.cost;
        distance_penalty = cost_ratio * params.distance_penalty;
    }

    return overlap_penalty + distance_penalty;
}

std::vector<Path> AlternativePathsAlgorithm::generateAlternativePaths(int source, int target, const std::string& mode, int num_alternatives) const {
    std::vector<Path> alternatives;

    // Get the shortest path first
    auto shortest = shortestPathAlgo.shortestPath(source, target, mode);
    if (!shortest.possible) return alternatives;

    Path base_path;
    base_path.nodes = shortest.path;
    base_path.cost = shortest.cost;
    alternatives.push_back(base_path);

    // Strategy 1: Remove edges from shortest path and find alternatives
    for (size_t i = 0; i + 1 < shortest.path.size() && alternatives.size() < static_cast<size_t>(num_alternatives); i++) {
        int u = shortest.path[i];
        int v = shortest.path[i + 1];

        // Find and temporarily remove the edge between u and v
        std::vector<int> edges_to_remove;
        for (int edge_id : graph.getEdgesFromNode(u)) {
            const Edge& edge = graph.getEdge(edge_id);
            int other = (edge.u == u) ? edge.v : edge.u;
            if (other == v && edge.active) {
                edges_to_remove.push_back(edge_id);
            }
        }

        // Deactivate edges
        for (int edge_id : edges_to_remove) {
            const_cast<Edge&>(graph.getEdge(edge_id)).active = false;
        }

        // Find alternative path
        auto alternative = shortestPathAlgo.shortestPath(source, target, mode);
        if (alternative.possible) {
            Path alt_path;
            alt_path.nodes = alternative.path;
            alt_path.cost = alternative.cost;
            
            // Check if this path is already in alternatives
            bool found = false;
            for (const auto& existing : alternatives) {
                if (existing.nodes == alt_path.nodes) {
                    found = true;
                    break;
                }
            }
            
            if (!found) {
                alternatives.push_back(alt_path);
            }
        }

        // Reactivate edges
        for (int edge_id : edges_to_remove) {
            const_cast<Edge&>(graph.getEdge(edge_id)).active = true;
        }
    }

    // Strategy 2: Use k-shortest paths exact for more alternatives if needed
    if (alternatives.size() < static_cast<size_t>(num_alternatives)) {
        auto ksp_exact = kShortestPathsAlgo.kShortestPathsExact(source, target, num_alternatives, mode);
        for (const auto& path : ksp_exact.paths) {
            if (alternatives.size() >= static_cast<size_t>(num_alternatives)) break;

            // Check if this path is already in alternatives
            bool found = false;
            for (const auto& existing : alternatives) {
                if (existing.nodes == path.nodes) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                alternatives.push_back(path);
            }
        }
    }

    return alternatives;
}

PathSet AlternativePathsAlgorithm::kShortestPathsHeuristic(int source, int target, int k, const std::string& mode,
    const HeuristicParams& params) const {
    PathSet result;
    result.success = false;

    if (k <= 0) return result;

    // Generate candidate paths using various strategies
    std::vector<Path> candidate_paths = generateAlternativePaths(source, target, mode, k * 3);

    if (candidate_paths.empty()) return result;

    // Sort by base cost to ensure optimal path is first
    std::sort(candidate_paths.begin(), candidate_paths.end(),
        [](const Path& a, const Path& b) { return a.cost < b.cost; });

    const Path& best_path = candidate_paths[0];

    // Calculate penalty scores for all candidates (except the optimal path)
    std::vector<std::pair<double, Path>> scored_paths;

    // Always include the optimal path first (with zero penalty)
    scored_paths.push_back({ best_path.cost, best_path });

    // Calculate penalties for alternative paths
    for (size_t i = 1; i < candidate_paths.size(); i++) {
        const auto& path = candidate_paths[i];
        double penalty = calculatePathPenalty(path, best_path, params);
        double score = path.cost * (1.0 + penalty); // Apply penalty to cost
        scored_paths.push_back({ score, path });
    }

    // Sort by penalized score (optimal path will remain first due to zero penalty)
    std::sort(scored_paths.begin(), scored_paths.end(),
        [](const auto& a, const auto& b) { return a.first < b.first; });

    // Remove duplicates and select top k
    std::unordered_set<std::string> seen_paths;
    for (const auto& [score, path] : scored_paths) {
        if (result.paths.size() >= static_cast<size_t>(k)) break;

        // Create a unique identifier for the path
        std::string path_id;
        for (int node : path.nodes) {
            path_id += std::to_string(node) + ",";
        }

        if (!seen_paths.count(path_id)) {
            seen_paths.insert(path_id);
            result.paths.push_back(path);
        }
    }

    result.success = !result.paths.empty();
    return result;
}

