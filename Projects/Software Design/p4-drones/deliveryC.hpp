// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#ifndef DELIVERYC_HPP
#define DELIVERYC_HPP


#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <limits>
using namespace std;


struct Coord {
    double x;
    double y;
};

//This will be used when calculating the initial best estimate
struct NodeTSP {

    bool visited = false;
    double dist_from_origin = 0;
    double edge_dist = numeric_limits<double>::max();
    size_t partner = 0;

};

//This will be used
struct NodeMST {

    bool visited = false;
    double distance = numeric_limits<double>::max();

};


class DeliveryC {


private:

size_t numCoords;
double curr_path_dist;
double best_dist;

//always reset this to 0 (use in promising/MST)
double mst_length;
double connectA;
double connectB;


vector<Coord> coordinates;
vector<NodeTSP> tsp;
vector<NodeMST> mst;
vector<size_t> best_path;
vector<size_t> path;

//Distance Helpers
double Distance(size_t i, size_t j);
double SquareDistance(size_t i, size_t j);

//Main Functions
void Cycle();
void genPerms(size_t permLength);
void MST(size_t permLength);
bool promising(size_t permLength);

//Minimum Helper 
size_t Minimum();

public:

DeliveryC():numCoords(0), curr_path_dist(0), best_dist(0), mst_length(0)
            ,connectA(numeric_limits<double>::max())
            ,connectB(numeric_limits<double>::max()){};

void readInCoords();
void findBestPath();






};









#endif