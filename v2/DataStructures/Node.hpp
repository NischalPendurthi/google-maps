#ifndef NODE_HPP
#define NODE_HPP

#include <vector>
#include <string>

struct Node {
    int id;
    double lat;
    double lon;
    std::vector<std::string> pois;
};

#endif
