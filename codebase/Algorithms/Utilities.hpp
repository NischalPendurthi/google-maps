#ifndef UTILITIES_HPP
#define UTILITIES_HPP

#include "../DataStructures/Node.hpp"
#include <cmath>

class Utilities {
public:
    static double euclideanDistance(const Node& a, const Node& b) {
        double lat_diff = a.lat - b.lat;
        double lon_diff = a.lon - b.lon;
        return std::sqrt(lat_diff * lat_diff + lon_diff * lon_diff);
    }
};

#endif
