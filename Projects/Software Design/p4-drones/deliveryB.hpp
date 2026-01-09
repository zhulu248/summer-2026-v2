// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#ifndef DELIVERYB_HPP
#define DELIVERYB_HPP


#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <limits>
using namespace std;


struct CoordB {
    double x;
    double y;
};


struct NodeB {

    bool visited = false;
    double dist_from_origin = 0;

    double edge_dist = numeric_limits<double>::max();
    size_t partner = 0;


};


class DeliveryB {


private:

size_t numCoords;
double distance;


vector<CoordB> coordinates;
vector<NodeB> nodes;
vector<size_t> cycle;

double Distance(size_t i, size_t j);
double SquareDistance(size_t i, size_t j);

public:

DeliveryB():numCoords(0), distance(0){};

void readInCoords();

void Cycle();


};









#endif