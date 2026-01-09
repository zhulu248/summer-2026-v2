// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <limits>
#include "deliveryA.hpp"
using namespace std;


// Reads in the coordinates into Coord
void DeliveryA::readInCoords(){

    cin >> numCoords;
    coordinates.reserve(numCoords);
    nodes.reserve(numCoords);

    double x_coord = 0;
    double y_coord = 0;
    char loc = 'z';

    for(size_t i = 0; i < numCoords; i++){
        cin >> x_coord;
        cin >> y_coord;

        if(x_coord > 0 || y_coord > 0){
            loc = 'c'; //central campus
        } else if(x_coord < 0 && y_coord < 0){
            loc = 'm'; //medical center
        } else {
            loc = 'b'; //border
        }

        CoordA coord = {x_coord, y_coord, loc};
        coordinates.push_back(coord);

        NodeA node;
        nodes.push_back(node);
        
    }
}


void DeliveryA::MST(){

    size_t current = 0;
    nodes[0].distance = 0;
    double distance_apart = 0;
    

    for(size_t i = 0; i < numCoords; i++){

        current = Minimum();

        //make sure that minimum is actually in the MST
        if(nodes[current].distance == numeric_limits<double>::max()){
            cout << "Cannot construct MST" << "\n";
            exit(1);
        }

        nodes[current].visited = true;
        path_distance += sqrt(nodes[current].distance);

        for(size_t j = 0; j < numCoords; j++){
            if(nodes[j].visited == false){
                if(coordinates[j].location == coordinates[current].location ||
                   coordinates[j].location == 'b' ||
                   coordinates[current].location == 'b'){
                    
                    // distance_apart = (x1-x2)^2 + (y1 -y2)^2
                    distance_apart = (coordinates[j].x - coordinates[current].x) * 
                                     (coordinates[j].x - coordinates[current].x) +
                                     (coordinates[j].y - coordinates[current].y) * 
                                     (coordinates[j].y - coordinates[current].y);


                    if(distance_apart < nodes[j].distance){
                        nodes[j].distance = distance_apart;
                        nodes[j].previous = current;
                    }
                }
            }
        }
    }


    cout << path_distance << "\n";
    for(size_t i = 1; i < numCoords; i++){
        if(i < nodes[i].previous){
            cout << i << " " << nodes[i].previous << "\n";
        } else {
            cout << nodes[i].previous << " " << i << "\n";
        }
    }
}



//HELPER FUNCTIONS

//returns the index of the node with the closest distance
size_t DeliveryA::Minimum(){
    size_t min_index = 0;
    double min = numeric_limits<double>::max();
    for(size_t i = 0; i < nodes.size(); i++){
        if(nodes[i].visited == false){
            if(nodes[i].distance < min){
                min = nodes[i].distance;
                min_index = i;
            }
        }
    }
    return min_index;
}

//returns the index of the node with the farthest distance
size_t DeliveryA::Maximum(){
    size_t max_index = 0;
    double max = 0;
    for(size_t i = 0; i < nodes.size(); i++){
        if(nodes[i].visited == false){
            if(nodes[i].distance > max){
                max = nodes[i].distance;
                max_index = i;
            }
        }
    }
    return max_index;
}