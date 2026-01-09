// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#ifndef DELIVERYA_HPP
#define DELIVERYA_HPP


#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <limits>
using namespace std;


struct CoordA {
    double x;
    double y;
    char location;
};


struct NodeA {
    bool visited = false;
    double distance = numeric_limits<double>::max();
    size_t previous = numeric_limits<size_t>::max();
};

class DeliveryA {


private:

size_t numCoords;
double path_distance;


//Part A
vector<CoordA> coordinates;
vector<NodeA> nodes;



//These are helpers
size_t Maximum();
size_t Minimum();


public:

DeliveryA():numCoords(0), path_distance(0){};

//void getOptions(int argc, char** argv);

void readInCoords();

void MST();


};









#endif