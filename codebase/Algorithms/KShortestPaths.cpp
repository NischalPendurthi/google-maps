#include "KShortestPaths.hpp"
#include <queue>
#include <unordered_set>
#include <algorithm>

PathSet KShortestPathsAlgorithm::kShortestPathsExact(int source, int target, int k, const std::string& mode) const {
    PathSet result;
    result.paths.clear();
    
    std::vector<Path> A;
    using Candidate = std::pair<double, Path>;
    auto cmp = [](const Candidate& a, const Candidate& b) { return a.first > b.first; };
    std::priority_queue<Candidate, std::vector<Candidate>, decltype(cmp)> B(cmp);

    ShortestPathResult p0 = shortestPathAlgo.shortestPath(source, target, mode, {}, {});
    if (!p0.possible) {
        result.success = false;
        return result;
    }

    Path base;
    base.nodes = p0.path;
    base.cost = p0.cost;
    A.push_back(base);

    auto serialize = [](const std::vector<int>& nodes) {
        std::string s;
        s.reserve(nodes.size() * 4);
        for (int n : nodes) {
            s.append(std::to_string(n));
            s.push_back(',');
        }
        return s;
    };

    std::unordered_set<std::string> seen;
    seen.insert(serialize(base.nodes));

    for (int kth = 1; kth < k; ++kth) {
        const Path& prevPath = A[kth - 1];
        bool anyCandidateAddedThisRound = false;

        for (size_t spurIndex = 0; spurIndex + 1 < prevPath.nodes.size(); ++spurIndex) {
            int spurNode = prevPath.nodes[spurIndex];
            std::vector<int> rootPathNodes(prevPath.nodes.begin(), prevPath.nodes.begin() + spurIndex + 1);

            double rootCost = 0.0;
            if (rootPathNodes.size() > 1) {
                ShortestPathResult rootSP = shortestPathAlgo.shortestPath(rootPathNodes.front(), spurNode, mode, {}, {});
                if (!rootSP.possible) continue;
                rootCost = rootSP.cost;
            }

            std::vector<int> deactivatedEdges;

            for (const Path& p : A) {
                if (p.nodes.size() > spurIndex && std::equal(rootPathNodes.begin(), rootPathNodes.end(), p.nodes.begin())) {
                    int u = p.nodes[spurIndex];
                    int v = p.nodes[spurIndex + 1];
                    for (int edge_id : graph.getEdgesFromNode(u)) {
                        const Edge& e_const = graph.getEdge(edge_id);
                        int other = (e_const.u == u) ? e_const.v : e_const.u;
                        if (other == v) {
                            Edge& e = const_cast<Edge&>(graph.getEdge(edge_id));
                            if (e.active) {
                                e.active = false;
                                deactivatedEdges.push_back(edge_id);
                            }
                        }
                    }
                }
            }

            ShortestPathResult spurSP = shortestPathAlgo.shortestPath(spurNode, target, mode, {}, {});

            for (int edge_id : deactivatedEdges) {
                Edge& e = const_cast<Edge&>(graph.getEdge(edge_id));
                e.active = true;
            }

            if (!spurSP.possible) continue;

            std::vector<int> totalNodes = rootPathNodes;
            totalNodes.insert(totalNodes.end(), spurSP.path.begin() + 1, spurSP.path.end());
            double totalCost = rootCost + spurSP.cost;

            std::string key = serialize(totalNodes);
            if (seen.count(key)) continue;

            Path candidate;
            candidate.nodes = std::move(totalNodes);
            candidate.cost = totalCost;

            B.push({candidate.cost, candidate});
            anyCandidateAddedThisRound = true;
        }

        if (B.empty()) break;

        while (!B.empty()) {
            auto [cCost, cPath] = B.top();
            B.pop();
            std::string key = serialize(cPath.nodes);
            if (seen.count(key)) continue;
            A.push_back(cPath);
            seen.insert(key);
            break;
        }

        if (!anyCandidateAddedThisRound && B.empty()) break;
    }

    result.paths = A;
    result.success = !A.empty();
    if ((int)result.paths.size() > k) result.paths.resize(k);
    return result;
}
