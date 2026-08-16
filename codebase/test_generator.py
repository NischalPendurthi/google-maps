
import json
import random

def generate_sample_graph():
    """Generate a sample graph for testing"""
    graph = {
        "meta": {
            "id": "sample_testcase_1",
            "nodes": 50,  # Increased nodes for better testing
            "description": "Sample test graph for Phase 2"
        },
        "nodes": [],
        "edges": []
    }
    
    # Generate nodes in a grid-like pattern for better connectivity
    grid_size = int(50 ** 0.5)
    for i in range(50):
        row = i // grid_size
        col = i % grid_size
        node = {
            "id": i,
            "lat": 19.07 + row * 0.005,
            "lon": 72.87 + col * 0.005
        }
        
        # Add random POIs
        pois = ["restaurant", "hospital", "pharmacy", "atm", "hotel", "petrol station"]
        if random.random() < 0.3:
            node["pois"] = [random.choice(pois)]
            
        graph["nodes"].append(node)
    
    # Generate edges with better connectivity
    edge_id = 1000
    road_types = ["primary", "secondary", "tertiary", "local", "expressway"]
    
    # Create a grid-like structure for better path alternatives
    for i in range(50):
        # Connect to right neighbor
        if (i + 1) % grid_size != 0 and i + 1 < 50:
            add_edge(graph, edge_id, i, i + 1, road_types)
            edge_id += 1
        
        # Connect to bottom neighbor
        if i + grid_size < 50:
            add_edge(graph, edge_id, i, i + grid_size, road_types)
            edge_id += 1
    
    # Add some diagonal edges for more alternatives
    for i in range(30):
        u = random.randint(0, 49)
        v = random.randint(0, 49)
        if u != v and abs(u - v) > 2:  # Ensure they're not immediate neighbors
            add_edge(graph, edge_id, u, v, road_types)
            edge_id += 1
    
    return graph

def add_edge(graph, edge_id, u, v, road_types):
    """Helper function to add an edge to the graph"""
    edge = {
        "id": edge_id,
        "u": u,
        "v": v,
        "length": random.uniform(100, 500),
        "average_time": random.uniform(20, 100),
        "oneway": random.random() < 0.1,  # Fewer one-way for better connectivity
        "road_type": random.choice(road_types)
    }
    
    # Add speed profile for some edges
    if random.random() < 0.3:
        edge["speed_profile"] = [random.uniform(30, 50) for _ in range(96)]
        
    graph["edges"].append(edge)

def generate_phase2_queries():
    """Generate sample queries specifically for Phase 2 testing"""
    queries = {
        "meta": {
            "id": "phase2_qset1"
        },
        "events": []
    }
    
    query_id = 1
    
    # K Shortest Paths (Exact) queries
    print("Generating K Shortest Paths (Exact) queries...")
    for i in range(3):
        source = random.randint(0, 49)
        target = random.randint(0, 49)
        while target == source:  # Ensure source != target
            target = random.randint(0, 49)
            
        queries["events"].append({
            "type": "k_shortest_paths",
            "id": query_id,
            "source": source,
            "target": target,
            "k": random.randint(2, 5),
            "mode": random.choice(["distance", "time"])
        })
        query_id += 1
    
    # K Shortest Paths (Heuristic) queries with various parameter combinations
    print("Generating K Shortest Paths (Heuristic) queries...")
    heuristic_configs = [
        {"overlap_penalty": 0.7, "distance_penalty": 0.3},  # Prefer diverse paths
        {"overlap_penalty": 0.3, "distance_penalty": 0.7},  # Prefer shorter paths
        {"overlap_penalty": 0.5, "distance_penalty": 0.5},  # Balanced
        {"overlap_penalty": 0.9, "distance_penalty": 0.1},  # Strong diversity preference
        {"overlap_penalty": 0.1, "distance_penalty": 0.9},  # Strong shortness preference
    ]
    
    for config in heuristic_configs:
        source = random.randint(0, 49)
        target = random.randint(0, 49)
        while target == source:
            target = random.randint(0, 49)
            
        queries["events"].append({
            "type": "k_shortest_paths_heuristic",
            "id": query_id,
            "source": source,
            "target": target,
            "k": random.randint(2, 4),
            "heuristic": config
        })
        query_id += 1
    
    # Approximate Shortest Path queries with different batch sizes and time budgets
    print("Generating Approximate Shortest Path queries...")
    
    # Small batch with generous time budget
    small_batch = []
    for i in range(5):
        source = random.randint(0, 49)
        target = random.randint(0, 49)
        while target == source:
            target = random.randint(0, 49)
        small_batch.append({"source": source, "target": target})
    
    queries["events"].append({
        "type": "approx_shortest_path",
        "id": query_id,
        "queries": small_batch,
        "time_budget_ms": 50.0,
        "acceptable_error_pct": 10.0
    })
    query_id += 1
    
    # Medium batch with moderate time budget
    medium_batch = []
    for i in range(15):
        source = random.randint(0, 49)
        target = random.randint(0, 49)
        while target == source:
            target = random.randint(0, 49)
        medium_batch.append({"source": source, "target": target})
    
    queries["events"].append({
        "type": "approx_shortest_path",
        "id": query_id,
        "queries": medium_batch,
        "time_budget_ms": 100.0,
        "acceptable_error_pct": 15.0
    })
    query_id += 1
    
    # Large batch with tight time budget (stress test)
    large_batch = []
    for i in range(30):
        source = random.randint(0, 49)
        target = random.randint(0, 49)
        while target == source:
            target = random.randint(0, 49)
        large_batch.append({"source": source, "target": target})
    
    queries["events"].append({
        "type": "approx_shortest_path",
        "id": query_id,
        "queries": large_batch,
        "time_budget_ms": 50.0,  # Very tight budget
        "acceptable_error_pct": 25.0  # Higher acceptable error
    })
    
    return queries

def generate_performance_test_queries():
    """Generate queries specifically for performance testing"""
    queries = {
        "meta": {"id": "performance_test"},
        "events": []
    }
    
    query_id = 1
    
    # Performance test: Very large batch with very tight time budget
    performance_batch = []
    for i in range(100):  # Large batch
        source = random.randint(0, 49)
        target = random.randint(0, 49)
        while target == source:
            target = random.randint(0, 49)
        performance_batch.append({"source": source, "target": target})
    
    queries["events"].append({
        "type": "approx_shortest_path",
        "id": query_id,
        "queries": performance_batch,
        "time_budget_ms": 20.0,  # Very tight budget
        "acceptable_error_pct": 30.0  # High acceptable error
    })
    
    return queries

if __name__ == "__main__":
    print("Generating Phase 2 test files...")
    
    # Generate graph with better connectivity for path alternatives
    graph = generate_sample_graph()
    
    # Generate Phase 2 queries
    queries_phase2 = generate_phase2_queries()
    performance_queries = generate_performance_test_queries()
    
    with open("phase2_graph.json", "w") as f:
        json.dump(graph, f, indent=2)
    
    with open("phase2_queries.json", "w") as f:
        json.dump(queries_phase2, f, indent=2)
        
    with open("performance_queries.json", "w") as f:
        json.dump(performance_queries, f, indent=2)
    
    print("Generated files:")
    print("- phase2_graph.json (50 nodes with grid-like structure)")
    print("- phase2_queries.json (Phase 2 queries with all algorithm types)")
    print("- performance_queries.json (Stress test for approximate algorithms)")
    print("\nApproximate Shortest Path features:")
    print("- Multiple algorithms: Bidirectional Dijkstra, A*, Landmark-based, Hierarchical")
    print("- Adaptive strategy selection based on batch size and time budget")
    print("- Time budget enforcement with graceful degradation")
    print("- Batch processing with varying sizes (5, 15, 30, 100 queries)")
    print("- Different time budgets (20ms, 50ms, 100ms) for testing trade-offs")