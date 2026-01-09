// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <limits>
#include "deliveryB.hpp"
using namespace std;


// Reads in the coordinates into Coord
void DeliveryB::readInCoords(){

    cin >> numCoords;
    coordinates.reserve(numCoords);
    nodes.reserve(numCoords);
    cycle.reserve(numCoords);

    double x_coord = 0;
    double y_coord = 0;

    for(size_t i = 0; i < numCoords; i++){
        cin >> x_coord;
        cin >> y_coord;

        CoordB coord = {x_coord, y_coord};
        coordinates.push_back(coord);

        NodeB node;
        nodes.push_back(node);
        
    }
}


void DeliveryB::Cycle(){

    size_t start = 0;
    size_t current = 0;
    double max_dist = 0;
    double curr_dist = 0;
    

    for(size_t i = 0; i < numCoords; i++){
        curr_dist = (coordinates[i].x) * 
                   (coordinates[i].x) +
                   (coordinates[i].y) * 
                   (coordinates[i].y);
        
        nodes[i].dist_from_origin = curr_dist;

        if(curr_dist > max_dist){
            max_dist = curr_dist;
            start = i;
        }
    }

    //Adding the first node
    nodes[start].visited = true;
    cycle.push_back(start);

    //Reset max_dist to 0
    max_dist = 0;

    //Find the node farthest away from the first node
    for(size_t j = 0; j < numCoords; j++){
        if(!nodes[j].visited){
            curr_dist = Distance(start, j);

            if(curr_dist > max_dist){
                max_dist = curr_dist; 
                current = j;
            }

        }
    }

    //Adding the second node
    nodes[current].visited = true;
    cycle.push_back(current);
    
    //Creating tour btw first and second node
    nodes[start].partner = current;
    nodes[current].partner = start;
    nodes[start].edge_dist = SquareDistance(start, current);
    nodes[current].edge_dist = nodes[start].edge_dist;


    //Add in the rest of the nodes based on their distance from the origin
    for(size_t i = 0; i < numCoords - 2; i++){

        //reset max_dist to 0
        max_dist = 0;

        for(size_t j = 0; j < numCoords; j++){
            if(!nodes[j].visited){
                if(nodes[j].dist_from_origin > max_dist){
                    current = j;
                }
            }
        }

        // find the closest arc
        size_t closest_index = 0; 
        double min_dist = numeric_limits<double>::max();
        for(size_t k = 0; k < cycle.size(); k++){
            curr_dist = SquareDistance(current, cycle[k]) 
                        + SquareDistance(current, nodes[cycle[k]].partner)
                        - nodes[cycle[k]].edge_dist;

            if(curr_dist < min_dist){
                min_dist = curr_dist;
                closest_index = cycle[k];
            }
        }

        //Update the edge_dist and partner for current
        nodes[current].partner = nodes[closest_index].partner;
        nodes[current].edge_dist = SquareDistance(current, nodes[current].partner);

        //Update the edge_dist and partnner for closest_index
        nodes[closest_index].partner = current;
        nodes[closest_index].edge_dist = SquareDistance(closest_index, current);

        // add node to cycle and mark as visited
        nodes[current].visited = true;
        cycle.push_back(current);

    }

    // Find the total distance
    for(size_t i = 0; i < numCoords; i++){
        distance += nodes[i].edge_dist;
    }

    // Print out tour length
    cout << distance << "\n";

    // Print out the tour
    cout << "0" << " ";
    size_t print_index = nodes[0].partner;
    
    while(print_index != 0){
        cout << print_index << " ";
        print_index = nodes[print_index].partner;
    }

}




// HELPER FUNCTIONS

double DeliveryB::Distance(size_t i, size_t j){

    return  (coordinates[j].x - coordinates[i].x) * 
            (coordinates[j].x - coordinates[i].x) +
            (coordinates[j].y - coordinates[i].y) * 
            (coordinates[j].y - coordinates[i].y);
    
}

double DeliveryB::SquareDistance(size_t i, size_t j){

    return  sqrt((coordinates[j].x - coordinates[i].x) * 
            (coordinates[j].x - coordinates[i].x) +
            (coordinates[j].y - coordinates[i].y) * 
            (coordinates[j].y - coordinates[i].y));
}