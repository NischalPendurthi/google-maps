#include "../QueryProcessor.hpp"
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
int  t=1;
int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <graph.json> <queries.json> <output.json>" << std::endl;
        return 1;
    }

    std::string graph_file = argv[1];
    std::string queries_file = argv[2];
    std::string output_file = argv[3];

    // Initialize query processor
    QueryProcessor processor;

    // Load graph
    if (!processor.loadGraph(graph_file)) {
        std::cerr << "Failed to load graph from: " << graph_file << std::endl;
        return 1;
    }

    // Load queries
    std::ifstream queries_stream(queries_file);
    if (!queries_stream.is_open()) {
        std::cerr << "Failed to open queries file: " << queries_file << std::endl;
        return 1;
    }

    json queries_json;
    try {
        queries_stream >> queries_json;
    } catch (const std::exception& e) {
        std::cerr << "Error parsing queries JSON: " << e.what() << std::endl;
        return 1;
    }

    // Process queries
    json results = json::array();
    
    if (queries_json.contains("events")) {
        for (const auto& query : queries_json["events"]) {
            auto start_time = std::chrono::high_resolution_clock::now();
            
            json result = processor.processQuery(query);
            
            auto end_time = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
            
            result["processing_time"] = duration.count();
            results.push_back(result);
	    std::cout<<"query "<<t++<<" was completed"<<std::endl;
        }
    } else {
        std::cerr << "No 'events' array found in queries file" << std::endl;
        return 1;
    }

    // Write results
    std::ofstream output_stream(output_file);
    if (!output_stream.is_open()) {
        std::cerr << "Failed to open output file: " << output_file << std::endl;
        return 1;
    }

    output_stream << std::setw(4) << results << std::endl;
    std::cout << "Phase 2 completed. Results written to: " << output_file << std::endl;

    return 0;
}
