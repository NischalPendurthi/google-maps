import json
import random

def generate_sample_graph():
    """Generate a sample graph for testing"""
    graph = {
        "meta": {
            "id": "sample_testcase_1",
            "nodes": 10,
            "description": "Sample test graph for Phase 1"
        },
        "nodes": [],
        "edges": []
    }
    
    # Generate nodes
    for i in range(10):
        node = {
            "id": i,
            "lat": 19.07 + random.uniform(-0.01, 0.01),
            "lon": 72.87 + random.uniform(-0.01, 0.01)
        }
        
        # Add random POIs
        pois = ["restaurant", "hospital", "pharmacy", "atm", "hotel", "petrol station"]
        if random.random() < 0.3:
            node["pois"] = [random.choice(pois)]
            
        graph["nodes"].append(node)
    
    # Generate edges
    edge_id = 1000
    road_types = ["primary", "secondary", "tertiary", "local", "expressway"]
    
    for i in range(15):
        u = random.randint(0, 9)
        v = random.randint(0, 9)
        if u == v:
            continue
            
        edge = {
            "id": edge_id,
            "u": u,
            "v": v,
            "length": random.uniform(50, 500),
            "average_time": random.uniform(10, 60),
            "oneway": random.random() < 0.2,
            "road_type": random.choice(road_types)
        }
        
        # Add speed profile for some edges
        if random.random() < 0.5:
            edge["speed_profile"] = [random.uniform(30, 50) for _ in range(96)]
            
        graph["edges"].append(edge)
        edge_id += 1
    
    return graph

def generate_sample_queries():
    """Generate sample queries for testing"""
    queries = {
        "meta": {
            "id": "qset1"
        },
        "events": []
    }
    
    # Add different types of queries
    query_id = 1
    
    # Remove edge query
    queries["events"].append({
        "id": query_id,
        "type": "remove_edge",
        "edge_id": 1001
    })
    query_id += 1
    
    # Modify edge query
    queries["events"].append({
        "id": query_id,
        "type": "modify_edge",
        "edge_id": 1002,
        "patch": {
            "length": 200.0
        }
    })
    query_id += 1
    
    # Shortest path query (distance)
    queries["events"].append({
        "type": "shortest_path",
        "id": query_id,
        "source": 0,
        "target": 5,
        "mode": "distance"
    })
    query_id += 1
    
    # Shortest path query (time with constraints)
    queries["events"].append({
        "type": "shortest_path",
        "id": query_id,
        "source": 1,
        "target": 6,
        "mode": "time",
        "constraints": {
            "forbidden_nodes": [3],
            "forbidden_road_types": ["primary"]
        }
    })
    query_id += 1
    
    # KNN query (euclidean)
    queries["events"].append({
        "type": "knn",
        "id": query_id,
        "poi": "restaurant",
        "query_point": {"lat": 19.07, "lon": 72.87},
        "k": 3,
        "metric": "euclidean"
    })
    query_id += 1
    
    # KNN query (shortest_path)
    queries["events"].append({
        "type": "knn",
        "id": query_id,
        "poi": "hospital",
        "query_point": {"lat": 19.07, "lon": 72.87},
        "k": 2,
        "metric": "shortest_path"
    })
    
    return queries

if __name__ == "__main__":
    # Generate sample files
    graph = generate_sample_graph()
    queries = generate_sample_queries()
    
    with open("sample_graph.json", "w") as f:
        json.dump(graph, f, indent=2)
    
    with open("sample_queries.json", "w") as f:
        json.dump(queries, f, indent=2)
    
    print("Generated sample_graph.json and sample_queries.json")