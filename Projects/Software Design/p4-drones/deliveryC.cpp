// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <limits>
#include "deliveryC.hpp"
using namespace std;


// Reads in the coordinates into Coord
void DeliveryC::readInCoords(){

    cin >> numCoords;
    coordinates.reserve(numCoords);
    tsp.reserve(numCoords);
    mst.reserve(numCoords);
    path.reserve(numCoords);
    best_path.reserve(numCoords);

    double x_coord = 0;
    double y_coord = 0;

    for(size_t i = 0; i < numCoords; i++){
        cin >> x_coord;
        cin >> y_coord;

        Coord coord = {x_coord, y_coord};
        coordinates.push_back(coord);

        NodeTSP nodeTSP;
        tsp.push_back(nodeTSP);

        NodeMST nodeMST;
        mst.push_back(nodeMST);

        path.push_back(i);
        
    }
}





void DeliveryC::Cycle(){

    size_t start = 0;
    size_t current = 0;
    double max_dist = 0;
    double curr_dist = 0;
    

    for(size_t i = 0; i < numCoords; i++){
        curr_dist = (coordinates[i].x) * 
                   (coordinates[i].x) +
                   (coordinates[i].y) * 
                   (coordinates[i].y);
        
        tsp[i].dist_from_origin = curr_dist;

        if(curr_dist > max_dist){
            max_dist = curr_dist;
            start = i;
        }
    }

    //Adding the first node
    tsp[start].visited = true;
    best_path.push_back(start);

    //Reset max_dist to 0
    max_dist = 0;

    //Find the node farthest away from the first node
    for(size_t j = 0; j < numCoords; j++){
        if(!tsp[j].visited){
            curr_dist = Distance(start, j);

            if(curr_dist > max_dist){
                max_dist = curr_dist; 
                current = j;
            }

        }
    }

    //Adding the second node
    tsp[current].visited = true;
    best_path.push_back(current);
    
    //Creating tour btw first and second node
    tsp[start].partner = current;
    tsp[current].partner = start;
    tsp[start].edge_dist = SquareDistance(start, current);
    tsp[current].edge_dist = tsp[start].edge_dist;


    //Add in the rest of the nodes based on their distance from the origin
    for(size_t i = 0; i < numCoords - 2; i++){

        //reset max_dist to 0
        max_dist = 0;

        for(size_t j = 0; j < numCoords; j++){
            if(!tsp[j].visited){
                if(tsp[j].dist_from_origin > max_dist){
                    current = j;
                }
            }
        }

        // find the closest arc
        size_t closest_index = 0; 
        double min_dist = numeric_limits<double>::max();
        for(size_t k = 0; k < best_path.size(); k++){
            curr_dist = SquareDistance(current, best_path[k]) 
                        + SquareDistance(current, tsp[best_path[k]].partner)
                        - tsp[best_path[k]].edge_dist;

            if(curr_dist < min_dist){
                min_dist = curr_dist;
                closest_index = best_path[k];
            }
        }

        //Update the edge_dist and partner for current
        tsp[current].partner = tsp[closest_index].partner;
        tsp[current].edge_dist = SquareDistance(current, tsp[current].partner);

        //Update the edge_dist and partnner for closest_index
        tsp[closest_index].partner = current;
        tsp[closest_index].edge_dist = SquareDistance(closest_index, current);

        // add node to cycle and mark as visited
        tsp[current].visited = true;
        best_path.push_back(current);

    }

    // Find the total distance estimate 
    for(size_t i = 0; i < numCoords; i++){
        best_dist += tsp[i].edge_dist;
    }

    // best_path has the wrong ordering so reset best_path and give it the right order starting from vertex 0
    best_path.erase(best_path.begin(), best_path.end());

    size_t add_index = tsp[0].partner;
    best_path.push_back(0);

    while(add_index != 0){
        best_path.push_back(add_index);
        add_index = tsp[add_index].partner;
    }
}




void DeliveryC::genPerms(size_t permLength){

    if(permLength == numCoords){
        curr_path_dist += SquareDistance(0, path[permLength - 1]);
        if(curr_path_dist < best_dist){
            best_path = path;
            best_dist = curr_path_dist;
        }

        curr_path_dist -= SquareDistance(0, path[permLength - 1]);

        return;
    }

    //cout << "This is curr_path_dist: " << curr_path_dist << endl;
    if(numCoords - permLength > 4){
        if (!promising(permLength)) {
            return;
        }
    }

    
    for(size_t i = permLength; i < path.size(); ++i){
        swap(path[permLength], path[i]);
        curr_path_dist += SquareDistance(path[permLength - 1], path[permLength]);
        genPerms(permLength + 1);
        curr_path_dist -= SquareDistance(path[permLength - 1], path[permLength]);
        swap(path[permLength], path[i]);
    }
    

}



bool DeliveryC::promising(size_t permLength){



    // reset the MST
    for(size_t i = 0; i < mst.size(); i++){
        mst[i].visited = false;
        mst[i].distance = numeric_limits<double>::max();
    }

    mst_length = 0;
    connectA = numeric_limits<double>::max();;
    connectB = numeric_limits<double>::max();;


    // set all of the already visited nodes to true so they don't get included in the MST
    for(size_t i = 0; i < permLength; i++){
        mst[path[i]].visited = true;
    }


    //Finding connectA and connectB
    size_t path_start = 0;
    size_t path_end = path[permLength - 1];
    double current_distance = 0;


    for(size_t i = 0; i < numCoords; i++){
        if(!mst[i].visited){

            current_distance = Distance(path_start, i);
            if(current_distance < connectA){
                connectA = current_distance;
            }

            current_distance = Distance(path_end, i);
            if(current_distance < connectB){
                connectB = current_distance;
            }

        }
    }

    //Square connectA and connectB to get the actual distances
    connectA = sqrt(connectA);
    connectB = sqrt(connectB);

    //Get correct mst_length estimade for nodes not in path
    MST(permLength);

    //Find the estimate total
    double estimate = curr_path_dist + connectA + connectB + mst_length;

    //Check to see if estimate is below the current best case
    if(estimate < best_dist){
        return true;
    } else {
        return false;
    }

}

void DeliveryC::MST(size_t permLength){

    size_t current = path[permLength];
    
    mst[current].distance = 0;
    double distance_apart = 0;
    
    size_t num_repeats = numCoords - permLength;
    for(size_t i = 0; i < num_repeats; i++){

        current = Minimum();
        //cout << "this is current: " << current << endl;
        mst[current].visited = true;
        mst_length += sqrt(mst[current].distance);

        for(size_t j = 0; j < numCoords; j++){
            if(mst[j].visited == false){
                    
                
                distance_apart = Distance(j, current);


                if(distance_apart < mst[j].distance){
                    mst[j].distance = distance_apart;
                }
                
            }
        }
    }

}

void DeliveryC::findBestPath(){

    //This finds the initial best estimate
    Cycle();

    //Add the initial vertex 0 to path
    size_t permLength = 1;

    //Run genPerms to get the optimal solution
    genPerms(permLength);

    //Returning the solution
    cout << best_dist << "\n";

    for(size_t i = 0; i < numCoords; i++){
        cout << best_path[i] << " ";
    }

}


// HELPER FUNCTIONS 

double DeliveryC::Distance(size_t i, size_t j){

    return  (coordinates[j].x - coordinates[i].x) * 
            (coordinates[j].x - coordinates[i].x) +
            (coordinates[j].y - coordinates[i].y) * 
            (coordinates[j].y - coordinates[i].y);
    
}

double DeliveryC::SquareDistance(size_t i, size_t j){

    return  sqrt((coordinates[j].x - coordinates[i].x) * 
            (coordinates[j].x - coordinates[i].x) +
            (coordinates[j].y - coordinates[i].y) * 
            (coordinates[j].y - coordinates[i].y));
}


size_t DeliveryC::Minimum(){

    size_t min_index = 0;
    double min = numeric_limits<double>::max();
    for(size_t i = 0; i < mst.size(); i++){
        if(mst[i].visited == false){
            if(mst[i].distance < min){
                min = mst[i].distance;
                min_index = i;
            }
        }
    }

    return min_index;

}