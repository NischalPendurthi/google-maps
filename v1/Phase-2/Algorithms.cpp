#include "Algorithms.hpp"
#include <queue>
#include <unordered_map>
#include <limits>
#include <cmath>
#include <algorithm>
#include <random>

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
PathSet Algorithms::kShortestPathsExact(int source, int target, int k, const std::string& mode) const{
    PathSet result;
    result.paths.clear();
    // A: accepted k-shortest paths
    std::vector<Path> A;
    // B: candidate paths (min-heap by cost)
    using Candidate = std::pair<double, Path>;
    auto cmp = [](const Candidate& a, const Candidate& b) { return a.first > b.first; };
    std::priority_queue<Candidate, std::vector<Candidate>, decltype(cmp)> B(cmp);

    // First shortest path P0
    ShortestPathResult p0 = shortestPath(source, target, mode,{},{});
    if (!p0.possible) {
        result.success = false;
        return result;
    }

    Path base;
    base.nodes = p0.path;
    base.cost = p0.cost;
    A.push_back(base);

    // Helper to serialize path nodes for duplicate detection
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
        // For the previous (kth-1)th path (A[kth-1]) explore spur nodes
        const Path& prevPath = A[kth - 1];

        bool anyCandidateAddedThisRound = false;

        // iterate over each possible spur node index along prevPath except the last node
        for (size_t spurIndex = 0; spurIndex + 1 < prevPath.nodes.size(); ++spurIndex) {
            int spurNode = prevPath.nodes[spurIndex];

            // root path is nodes[0..spurIndex]
            std::vector<int> rootPathNodes(prevPath.nodes.begin(), prevPath.nodes.begin() + spurIndex + 1);

            // compute root path cost (cost from rootPathNodes[0] to spurNode)
            double rootCost = 0.0;
            if (rootPathNodes.size() > 1) {
                ShortestPathResult rootSP = shortestPath(rootPathNodes.front(), spurNode, mode, {}, {});
                if (!rootSP.possible) {
                    // If we cannot recreate the exact root, skip this spurIndex
                    continue;
                }
                rootCost = rootSP.cost;
            }

            // Keep track of edges we deactivate so we can restore them
            std::vector<int> deactivatedEdges;

            // Temporarily remove the next edge in any path in A that shares the same root path
            for (const Path& p : A) {
                if (p.nodes.size() > spurIndex && std::equal(rootPathNodes.begin(), rootPathNodes.end(), p.nodes.begin())) {
                    int u = p.nodes[spurIndex];
                    int v = p.nodes[spurIndex + 1];
                    // find the edge id(s) from u to v and deactivate them (use const_cast to modify active flag on const graph)
                    for (int edge_id : graph.getEdgesFromNode(u)) {
                        const Edge& e_const = graph.getEdge(edge_id);
                        int other = (e_const.u == u) ? e_const.v : e_const.u;
                        if (other == v) {
                            // mark inactive and record so we can restore later
                            Edge& e = const_cast<Edge&>(graph.getEdge(edge_id));
                            if (e.active) {
                                e.active = false;
                                deactivatedEdges.push_back(edge_id);
                            }
                            // do not break: there might be parallel edges; deactivate all matching
                        }
                    }
                }
            }

            

            // Find spur path from spurNode to target using modified graph (edges deactivated) and modifiedForbidden
            ShortestPathResult spurSP = shortestPath( spurNode , target , mode , {} , {} );

            // Restore deactivated edges
            for (int edge_id : deactivatedEdges) {
                Edge& e = const_cast<Edge&>(graph.getEdge(edge_id));
                e.active = true;
            }
            

            if (!spurSP.possible) {
                continue;
            }

            // Build total path = rootPath + spurPath.nodes[1..]
            std::vector<int> totalNodes = rootPathNodes;
            totalNodes.insert(totalNodes.end(), spurSP.path.begin() + 1, spurSP.path.end());
            double totalCost = rootCost + spurSP.cost;

            std::string key = serialize(totalNodes);
            if (seen.count(key)) continue; // avoid duplicates

            Path candidate;
            candidate.nodes = std::move(totalNodes);
            candidate.cost = totalCost;

            B.push({candidate.cost, candidate});
            anyCandidateAddedThisRound = true;
        }

        if (B.empty()) {
            break;
        }

        // pop the best candidate not already in A
        while (!B.empty()) {
            auto [cCost, cPath] = B.top();
            B.pop();
            std::string key = serialize(cPath.nodes);
            if (seen.count(key)) continue;
            A.push_back(cPath);
            seen.insert(key);
            break;
        }

        // If no candidate could be added (all duplicates), break
        if (!anyCandidateAddedThisRound && B.empty()) break;
    }

    // Fill result
    result.paths = A;
    result.success = !A.empty();
    // Truncate to requested k if needed
    if ((int)result.paths.size() > k) result.paths.resize(k);
    return result;
}

double Algorithms::calculatePathOverlap( const std::vector<int>& path1 , const std::vector<int>& path2 ) const {
    if ( path1.empty( ) || path2.empty( ) ) return 0.0;

    // Convert paths to sets of edges for overlap calculation
    std::unordered_set<std::string> edges1 , edges2;

    auto pathToEdgeSet = [ ] ( const std::vector<int>& path ) {
        std::unordered_set<std::string> edge_set;
        for ( size_t i = 0; i + 1 < path.size( ); i++ ) {
            std::string edge_key = std::to_string( std::min( path [ i ] , path [ i + 1 ] ) ) + "-" +
                std::to_string( std::max( path [ i ] , path [ i + 1 ] ) );
            edge_set.insert( edge_key );
        }
        return edge_set;
        };

    edges1 = pathToEdgeSet( path1 );
    edges2 = pathToEdgeSet( path2 );

    // Calculate Jaccard similarity
    int intersection = 0;
    for ( const auto& edge : edges1 ) {
        if ( edges2.count( edge ) ) {
            intersection++;
        }
    }

    int union_size = edges1.size( ) + edges2.size( ) - intersection;
    if ( union_size == 0 ) return 0.0;

    return static_cast< double >( intersection ) / union_size;
}

double Algorithms::calculatePathPenalty( const Path& path , const Path& best_path , const HeuristicParams& params ) const {
    double overlap_penalty = 0.0;
    double distance_penalty = 0.0;
    if (path.nodes == best_path.nodes) {
        return 0.0;
    }
    // Calculate overlap penalty (higher overlap = higher penalty)
    double overlap = calculatePathOverlap( path.nodes , best_path.nodes );
    overlap_penalty = overlap * params.overlap_penalty;

    // Calculate distance penalty (higher cost ratio = higher penalty)
    if ( best_path.cost > 0 ) {
        double cost_ratio = ( path.cost - best_path.cost ) / best_path.cost;
        distance_penalty = cost_ratio * params.distance_penalty;
    }

    return overlap_penalty + distance_penalty;
}

std::vector<Path> Algorithms::generateAlternativePaths( int source , int target , const std::string& mode , int num_alternatives ) const {
    std::vector<Path> alternatives;

    // Get the shortest path first
    auto shortest = shortestPath( source , target , mode );
    if ( !shortest.possible ) return alternatives;

    Path base_path;
    base_path.nodes = shortest.path;
    base_path.cost = shortest.cost;
    alternatives.push_back( base_path );

    // Strategy 1: Remove edges from shortest path and find alternatives
    for ( size_t i = 0; i + 1 < shortest.path.size( ) && alternatives.size( ) < static_cast< size_t >( num_alternatives ); i++ ) {
        int u = shortest.path [ i ];
        int v = shortest.path [ i + 1 ];

        // Find and temporarily remove the edge between u and v
        std::vector<int> edges_to_remove;
        for ( int edge_id : graph.getEdgesFromNode( u ) ) {
            const Edge& edge = graph.getEdge( edge_id );
            int other = ( edge.u == u ) ? edge.v : edge.u;
            if ( other == v && edge.active ) {
                edges_to_remove.push_back( edge_id );
            }
        }

        // Deactivate edges
        for ( int edge_id : edges_to_remove ) {
            const_cast< Edge& >( graph.getEdge( edge_id ) ).active = false;
        }

        // Find alternative path
        auto alternative = shortestPath( source , target , mode );
        if ( alternative.possible ) {
            Path alt_path;
            alt_path.nodes = alternative.path;
            alt_path.cost = alternative.cost;
            alternatives.push_back( alt_path );
        }

        // Reactivate edges
        for ( int edge_id : edges_to_remove ) {
            const_cast< Edge& >( graph.getEdge( edge_id ) ).active = true;
        }
    }

    // Strategy 2: Use k-shortest paths exact for more alternatives if needed
    if ( alternatives.size( ) < static_cast< size_t >( num_alternatives ) ) {
        auto ksp_exact = kShortestPathsExact( source , target , num_alternatives , mode );
        for ( const auto& path : ksp_exact.paths ) {
            if ( alternatives.size( ) >= static_cast< size_t >( num_alternatives ) ) break;

            // Check if this path is already in alternatives
            bool found = false;
            for ( const auto& existing : alternatives ) {
                if ( existing.nodes == path.nodes ) {
                    found = true;
                    break;
                }
            }

            if ( !found ) {
                alternatives.push_back( path );
            }
        }
    }

    return alternatives;
}

PathSet Algorithms::kShortestPathsHeuristic( int source , int target , int k , const std::string& mode ,
    const HeuristicParams& params ) const {
    PathSet result;
    result.success = false;

    if ( k <= 0 ) return result;

    // Generate candidate paths using various strategies
    std::vector<Path> candidate_paths = generateAlternativePaths( source , target , mode , k * 3 ); // Generate more candidates than needed

    if ( candidate_paths.empty( ) ) return result;

    // Sort by base cost to ensure optimal path is first
    std::sort( candidate_paths.begin( ) , candidate_paths.end( ) ,
    [ ] ( const Path& a , const Path& b ) { return a.cost < b.cost; } );

    const Path& best_path = candidate_paths [ 0 ];

    // Calculate penalty scores for all candidates (except the optimal path)
    std::vector<std::pair<double , Path>> scored_paths;

    // Always include the optimal path first (with zero penalty)
    scored_paths.push_back( { best_path.cost, best_path } );

    // Calculate penalties for alternative paths
    for ( size_t i = 1; i < candidate_paths.size( ); i++ ) {
        const auto& path = candidate_paths [ i ];
        double penalty = calculatePathPenalty( path , best_path , params );
        double score = path.cost * ( 1.0 + penalty ); // Apply penalty to cost
        scored_paths.push_back( { score, path } );
    }

    // Sort by penalized score (optimal path will remain first due to zero penalty)
    std::sort( scored_paths.begin( ) , scored_paths.end( ) ,
    [ ] ( const auto& a , const auto& b ) { return a.first < b.first; } );

    // Remove duplicates and select top k
    std::unordered_set<std::string> seen_paths;
    for ( const auto& [score , path] : scored_paths ) {
        if ( result.paths.size( ) >= static_cast< size_t >( k ) ) break;

        // Create a unique identifier for the path
        std::string path_id;
        for ( int node : path.nodes ) {
            path_id += std::to_string( node ) + ",";
        }

        if ( !seen_paths.count( path_id ) ) {
            seen_paths.insert( path_id );
            result.paths.push_back( path );
        }
    }

    result.success = !result.paths.empty( );
    return result;
}

double Algorithms::bidirectionalDijkstra( int source , int target , const std::string& mode ) const {
    if ( source == target ) return 0.0;

    auto start_time = std::chrono::high_resolution_clock::now( );

    // Forward search
    std::priority_queue<std::pair<double , int> , std::vector<std::pair<double , int>> , std::greater<>> forward_pq;
    std::unordered_map<int , double> forward_dist;
    forward_dist [ source ] = 0.0;
    forward_pq.push( { 0.0, source } );

    // Backward search  
    std::priority_queue<std::pair<double , int> , std::vector<std::pair<double , int>> , std::greater<>> backward_pq;
    std::unordered_map<int , double> backward_dist;
    backward_dist [ target ] = 0.0;
    backward_pq.push( { 0.0, target } );

    std::unordered_set<int> forward_visited , backward_visited;
    double best_distance = std::numeric_limits<double>::infinity( );

    while ( !forward_pq.empty( ) && !backward_pq.empty( ) ) {
        // Check time budget periodically
        auto current_time = std::chrono::high_resolution_clock::now( );
        auto elapsed = std::chrono::duration_cast< std::chrono::microseconds >( current_time - start_time );
        if ( elapsed.count( ) > 1000 ) { // 1ms timeout for single query
            break;
        }

        // Forward step
        if ( !forward_pq.empty( ) ) {
            auto [f_dist , u] = forward_pq.top( );
            forward_pq.pop( );

            if ( f_dist > best_distance ) continue;
            if ( forward_visited.count( u ) ) continue;
            forward_visited.insert( u );

            // Check meeting point
            if ( backward_visited.count( u ) ) {
                best_distance = std::min( best_distance , f_dist + backward_dist [ u ] );
            }

            for ( int edge_id : graph.getEdgesFromNode( u ) ) {
                const Edge& edge = graph.getEdge( edge_id );
                if ( !edge.active ) continue;

                int v = ( edge.u == u ) ? edge.v : edge.u;
                if ( edge.oneway && edge.u != u ) continue;

                double edge_cost = ( mode == "time" ) ? graph.getEdgeTravelTime( edge , f_dist ) : edge.length;
                double new_dist = f_dist + edge_cost;

                if ( !forward_dist.count( v ) || new_dist < forward_dist [ v ] ) {
                    forward_dist [ v ] = new_dist;
                    forward_pq.push( { new_dist, v } );
                }
            }
        }

        // Backward step
        if ( !backward_pq.empty( ) ) {
            auto [b_dist , u] = backward_pq.top( );
            backward_pq.pop( );

            if ( b_dist > best_distance ) continue;
            if ( backward_visited.count( u ) ) continue;
            backward_visited.insert( u );

            // Check meeting point
            if ( forward_visited.count( u ) ) {
                best_distance = std::min( best_distance , b_dist + forward_dist [ u ] );
            }

            for ( int edge_id : graph.getEdgesFromNode( u ) ) {
                const Edge& edge = graph.getEdge( edge_id );
                if ( !edge.active ) continue;

                int v = ( edge.u == u ) ? edge.v : edge.u;
                if ( edge.oneway && edge.v != u ) continue;

                double edge_cost = ( mode == "time" ) ? graph.getEdgeTravelTime( edge , b_dist ) : edge.length;
                double new_dist = b_dist + edge_cost;

                if ( !backward_dist.count( v ) || new_dist < backward_dist [ v ] ) {
                    backward_dist [ v ] = new_dist;
                    backward_pq.push( { new_dist, v } );
                }
            }
        }
    }

    return std::isinf( best_distance ) ? -1.0 : best_distance;
}

double Algorithms::aStarSearch( int source , int target , const std::string& mode ) const {
    if ( source == target ) return 0.0;

    auto start_time = std::chrono::high_resolution_clock::now( );

    std::priority_queue<std::pair<double , int> , std::vector<std::pair<double , int>> , std::greater<>> pq;
    std::unordered_map<int , double> dist;
    std::unordered_map<int , double> f_score;

    dist [ source ] = 0.0;
    double h = heuristic( source , target );
    f_score [ source ] = h;
    pq.push( { h, source } );

    int expansion_limit = 1000; // Limit expansions for approximation
    int expansions = 0;

    while ( !pq.empty( ) && expansions < expansion_limit ) {
        auto current_time = std::chrono::high_resolution_clock::now( );
        auto elapsed = std::chrono::duration_cast< std::chrono::microseconds >( current_time - start_time );
        if ( elapsed.count( ) > 500 ) { // 0.5ms timeout
            break;
        }

        auto [f_val , u] = pq.top( );
        pq.pop( );
        expansions++;

        if ( u == target ) {
            return dist [ u ];
        }

        if ( f_val > f_score [ u ] ) continue;

        for ( int edge_id : graph.getEdgesFromNode( u ) ) {
            const Edge& edge = graph.getEdge( edge_id );
            if ( !edge.active ) continue;

            int v = ( edge.u == u ) ? edge.v : edge.u;
            if ( edge.oneway && edge.u != u ) continue;

            double edge_cost = ( mode == "time" ) ? graph.getEdgeTravelTime( edge , dist [ u ] ) : edge.length;
            double new_dist = dist [ u ] + edge_cost;

            if ( !dist.count( v ) || new_dist < dist [ v ] ) {
                dist [ v ] = new_dist;
                double new_f = new_dist + heuristic( v , target );
                f_score [ v ] = new_f;
                pq.push( { new_f, v } );
            }
        }
    }

    // Fallback: return current best estimate or -1 if not found
    return dist.count( target ) ? dist [ target ] : -1.0;
}

double Algorithms::landmarkBasedApproximation( int source , int target , const std::string& mode ) const {
    if ( source == target ) return 0.0;

    // Select random landmarks (in practice, should precompute good landmarks)
    static std::vector<int> landmarks;
    if ( landmarks.empty( ) ) {
        std::vector<int> all_nodes;
        for ( const auto& node : graph.getAllNodes( ) ) {
            if ( graph.isValidNode( node.id ) ) {
                all_nodes.push_back( node.id );
            }
        }

        std::random_device rd;
        std::mt19937 g( rd( ) );
        std::shuffle( all_nodes.begin( ) , all_nodes.end( ) , g );

        int num_landmarks = std::min( 5 , static_cast< int >( all_nodes.size( ) ) / 10 );
        for ( int i = 0; i < num_landmarks && i < static_cast< int >( all_nodes.size( ) ); i++ ) {
            landmarks.push_back( all_nodes [ i ] );
        }
    }

    if ( landmarks.empty( ) ) {
        return aStarSearch( source , target , mode ); // Fallback
    }

    double max_lower_bound = 0.0;

    for ( int landmark : landmarks ) {
        // Use triangle inequality: dist(s,t) >= |dist(s,l) - dist(t,l)|
        auto dist_to_landmark = shortestPath( source , landmark , mode );
        auto dist_from_landmark = shortestPath( landmark , target , mode );

        if ( dist_to_landmark.possible && dist_from_landmark.possible ) {
            double lower_bound = std::abs( dist_to_landmark.cost - dist_from_landmark.cost );
            max_lower_bound = std::max( max_lower_bound , lower_bound );
        }
    }

    // Use A* with the landmark-based lower bound as heuristic
    std::priority_queue<std::pair<double , int> , std::vector<std::pair<double , int>> , std::greater<>> pq;
    std::unordered_map<int , double> dist;

    dist [ source ] = 0.0;
    pq.push( { max_lower_bound, source } );

    int expansion_limit = 500;
    int expansions = 0;

    while ( !pq.empty( ) && expansions < expansion_limit ) {
        auto [f_val , u] = pq.top( );
        pq.pop( );
        expansions++;

        if ( u == target ) {
            return dist [ u ];
        }

        for ( int edge_id : graph.getEdgesFromNode( u ) ) {
            const Edge& edge = graph.getEdge( edge_id );
            if ( !edge.active ) continue;

            int v = ( edge.u == u ) ? edge.v : edge.u;
            if ( edge.oneway && edge.u != u ) continue;

            double edge_cost = ( mode == "time" ) ? graph.getEdgeTravelTime( edge , dist [ u ] ) : edge.length;
            double new_dist = dist [ u ] + edge_cost;

            if ( !dist.count( v ) || new_dist < dist [ v ] ) {
                dist [ v ] = new_dist;
                double heuristic_val = std::max( max_lower_bound , heuristic( v , target ) );
                pq.push( { new_dist + heuristic_val, v } );
            }
        }
    }

    return dist.count( target ) ? dist [ target ] : -1.0;
}

double Algorithms::hierarchicalApproximation( int source , int target , const std::string& mode ) const {
    // Simple hierarchical approach: use Euclidean distance as approximation
    // In a full implementation, this would use a precomputed hierarchy

    if ( source == target ) return 0.0;

    const Node& s_node = graph.getNode( source );
    const Node& t_node = graph.getNode( target );

    double euclidean_dist = euclideanDistance( s_node , t_node );

    // Scale factor based on road network characteristics
    // This is a very rough approximation - real hierarchical methods are more complex
    double scale_factor = 1.5;

    return euclidean_dist * scale_factor;
}

ApproxShortestPathResult Algorithms::approxShortestPathBatch( const std::vector<BatchQuery>& queries ,
                                                            const std::string& mode ,
                                                            double time_budget_ms ,
                                                            double acceptable_error_percent ) const {
    ApproxShortestPathResult result;
    result.distances.resize( queries.size( ) , -1.0 );
    result.possible.resize( queries.size( ) , false );

    auto start_time = std::chrono::high_resolution_clock::now( );
    double time_budget_us = time_budget_ms * 1000.0; // Convert to microseconds

    // Strategy selection based on time budget and query count
    int strategy = 0;
    if ( queries.size( ) > 50 ) {
        strategy = 3; // Use fastest method for large batches
    }
    else if ( time_budget_ms < 10.0 ) {
        strategy = 2; // Use medium-fast method for tight budgets
    }
    else {
        strategy = 1; // Use balanced method
    }

    for ( size_t i = 0; i < queries.size( ); i++ ) {
        // Check time budget
        auto current_time = std::chrono::high_resolution_clock::now( );
        auto elapsed = std::chrono::duration_cast< std::chrono::microseconds >( current_time - start_time );
        if ( elapsed.count( ) > time_budget_us ) {
            // Time budget exceeded - mark remaining queries as failed
            for ( size_t j = i; j < queries.size( ); j++ ) {
                result.distances [ j ] = -1.0;
                result.possible [ j ] = false;
            }
            break;
        }

        const auto& query = queries [ i ];
        double approx_dist = -1.0;

        switch ( strategy ) {
        case 0: // Bidirectional Dijkstra (most accurate)
            approx_dist = bidirectionalDijkstra( query.source , query.target , mode );
            break;

        case 1: // A* Search (balanced)
            approx_dist = aStarSearch( query.source , query.target , mode );
            break;

        case 2: // Landmark-based (fast)
            approx_dist = landmarkBasedApproximation( query.source , query.target , mode );
            break;

        case 3: // Hierarchical (fastest)
            approx_dist = hierarchicalApproximation( query.source , query.target , mode );
            break;
        }

        if ( approx_dist >= 0.0 ) {
            result.distances [ i ] = approx_dist;
            result.possible [ i ] = true;
        }
        else {
            // Fallback: try exact shortest path if time permits
            auto fallback_start = std::chrono::high_resolution_clock::now( );
            auto exact_result = shortestPath( query.source , query.target , mode );
            auto fallback_end = std::chrono::high_resolution_clock::now( );
            auto fallback_time = std::chrono::duration_cast< std::chrono::microseconds >( fallback_end - fallback_start );

            // Check if we can afford the fallback
            if ( elapsed.count( ) + fallback_time.count( ) <= time_budget_us ) {
                if ( exact_result.possible ) {
                    result.distances [ i ] = exact_result.cost;
                    result.possible [ i ] = true;
                }
            }
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now( );
    auto total_time = std::chrono::duration_cast< std::chrono::microseconds >( end_time - start_time );
    result.total_processing_time = total_time.count( ) / 1000.0; // Convert to milliseconds

    return result;
}
