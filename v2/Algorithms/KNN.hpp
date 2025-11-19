#ifndef KNN_HPP
#define KNN_HPP

#include "../DataStructures/Graph.hpp"
#include "../DataStructures/QueryTypes.hpp"
#include "ShortestPath.hpp"

class KNNAlgorithm {
private:
    const Graph& graph;
    ShortestPathAlgorithm shortestPathAlgo;
    
public:
    KNNAlgorithm(const Graph& g) : graph(g), shortestPathAlgo(g) {}
    
    KNNResult knn(const std::string& poi, 
                 double query_lat, double query_lon, 
                 int k, const std::string& metric) const;
};

#endif
