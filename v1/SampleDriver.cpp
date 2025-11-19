#include <nlohmann/json.hpp>
#include <iostream>
#include <fstream>
#include <chrono>
#include <vector>
#include "./Phase-2/QueryProcessor.hpp"

using json = nlohmann::json;

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <graph.json> <queries.json> <output.json>" << std::endl;
        return 1;
    }

    // Initialize query processor and load graph
    QueryProcessor processor;
    if (!processor.loadGraph(argv[1])) {
        std::cerr << "Failed to load graph from " << argv[1] << std::endl;
        return 1;
    }

    // Read queries
    std::ifstream queries_file(argv[2]);
    if (!queries_file.is_open()) {
        std::cerr << "Failed to open " << argv[2] << std::endl;
        return 1;
    }
    
    json queries_json;
    queries_file >> queries_json;

    std::vector<json> results;

    // Process each event in the events array
    for (const auto& event : queries_json["events"]) {
        auto start_time = std::chrono::high_resolution_clock::now();
        
        json result = processor.processQuery(event);
        
        auto end_time = std::chrono::high_resolution_clock::now();
        result["processing_time"] = std::chrono::duration<double, std::milli>(end_time - start_time).count();
        results.push_back(result);
    }

    // Prepare output
    json output;
    output["meta"] = queries_json["meta"];
    output["results"] = results;

    std::ofstream output_file(argv[3]);
    if (!output_file.is_open()) {
        std::cerr << "Failed to open output.json for writing" << std::endl;
        return 1;
    }

    output_file << output.dump(4) << std::endl;
    output_file.close();
    
    return 0;
}
