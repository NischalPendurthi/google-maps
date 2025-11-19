#ifndef EDGE_HPP
#define EDGE_HPP

#include <vector>
#include <string>

struct Edge {
    int id;
    int u, v;
    double length;
    double average_time;
    std::vector<double> speed_profile; // 96 slots for 15-min intervals
    bool oneway;
    std::string road_type;
    bool active = true;
    
    // Store original values for restoration
    double original_length;
    double original_average_time;
    std::vector<double> original_speed_profile;
    std::string original_road_type;
};

#endif
