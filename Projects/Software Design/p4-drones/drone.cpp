// Project Identifier: 1761414855B69983BD8035097EFBD312EB0527F0

#include <vector>
#include <iostream>
#include <algorithm> 
#include <getopt.h>
#include <string>    
#include <stdlib.h>
#include <cmath>
#include <iomanip>
#include "deliveryA.hpp"
#include "deliveryB.hpp"
#include "deliveryC.hpp"
using namespace std;

int main(int argc, char** argv){

    std::ios_base::sync_with_stdio(false);
    cout << std::setprecision(2); 
    cout << std::fixed; 

    string mode;

    //Reads the command line and determines the mode
    int option_index = 0, option = 0;
    opterr = false;
    struct option longOpts[] = {
                                { "help", no_argument, nullptr, 'h' },
                                { "mode", required_argument, nullptr, 'm' },
                                };

    while((option = getopt_long(argc, argv, "hm:", longOpts, &option_index)) != -1){
        switch(option){
            case 'm':
                mode = optarg;
                break;
            case 'h':
                cout << "This program deals with TSP and MST." << endl;
                exit(0);
        }
    }

    
    // Processes the command line and return correct output based on mode
    if(mode == "MST"){
        DeliveryA droneA;
        droneA.readInCoords();
        droneA.MST();
    } else if(mode == "FASTTSP"){
        DeliveryB droneB;
        droneB.readInCoords();
        droneB.Cycle();
    } else if(mode == "OPTTSP"){
        DeliveryC droneC;
        droneC.readInCoords();
        droneC.findBestPath();
    }

}