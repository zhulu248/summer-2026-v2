// Project Identifier: 19034C8F3B1196BF8E0C6E1C0F973D2FD550B88F

#include <vector>
#include <iostream>
#include <algorithm> // std::sort
#include <getopt.h>
#include <string>    // needed for VS
#include <queue>
#include <stdlib.h>
#include "mine.hpp"
#include "P2random.h"
using namespace std;

// (PUBLIC FUNCTIONS)

// (Default Constructor)
Mine::Mine()
:verbose_mode(false), median_mode(false), stat_mode(false), mode("M"), escaped(false), 
 start_row(0), start_column(0), num_cleared(0), total_rubble(0), median(0), num_stats(0){}


// (Read in Command Line)
void Mine:: getOptions(int argc, char** argv){
    int option_index = 0, option = 0;

    opterr = false;

    struct option longOpts[] = {
                                { "verbose", no_argument, nullptr, 'v' },
                                { "median", no_argument, nullptr, 'm' },
                                { "stats", required_argument, nullptr, 's' },
                                { "help", no_argument, nullptr, 'h' }
                                };

    while((option = getopt_long(argc, argv, "vms:h", longOpts, &option_index)) != -1){
        switch(option){
            case 'v':
                verbose_mode = true;
                break;
            case 'm':
                median_mode = true;
                break;
            case 's':
                stat_mode = true;
                num_stats = atoi(optarg);
                
                break;
            case 'h':
                cout << "This program takes in a txt file and finds the optimal escape rout." << endl;
                exit(0);

        }
    }
}


void Mine::readIN(){

    //reads in if map is M or R
    cin >> mode;
    
    // checks to see that the txt file describes a valid mine
    if(mode != "M" && mode != "R"){
        cerr << "Invalid input mode" << endl;
        exit(1);
    }

    // Declaring all of the variables used to create the 2D map
    stringstream ss;
    uint32_t seed = 0;
    uint32_t max_rubble = 0;
    uint32_t tnt = 0;
    string trash; 

    if (mode == "R") {
        cin >> trash >> size >> trash >> start_row_string >> start_column_string >> trash
            >> seed >> trash >> max_rubble >> trash >> tnt;

        P2random::PR_init(ss, size, seed, max_rubble, tnt);

    } else {
        cin >> trash >> size >> trash >> start_row_string >> start_column_string;
    }
    
    int start_row_int = stoi(start_row_string);
    int start_column_int = stoi(start_column_string);

    // checks to see that the txt file gives a valid start row
    if(start_row_int < 0){
        cerr << "Invalid starting row" << endl;
        exit(1);
    }

    // checks to see that the txt file gives a valid starting column
    if(start_column_int < 0){
        cerr << "Invalid starting column" << endl;
        exit(1);
    }

    for(int i = 0; i < start_row_int; i++){
        start_row++;
    }

    for(int i = 0; i < start_column_int; i++){
        start_column++;
    }

    if(start_row >= size){
        cerr << "Invalid starting row" << endl;
        exit(1);
    }

    if(start_column >= size){
        cerr << "Invalid starting row" << endl;
        exit(1);
    }
    // If map mode is on, get input from cin,
    // otherwise get input from the stringstream
    istream &inputStream = (mode == "M") ? cin : ss;

    // afterwards, instead of reading from cin or ss, the program reads from
    // inputStream and is unaware of the actual format of the input file
    // Examples:
    //    inputStream >> <variable>;
    //    getline(inputStream, <variable>);


    // creates an empty map with the correct dimensions (size * size)
    map2D.resize(size);
    for(size_t i = 0; i < size; i++){
        (map2D[i]).resize(size);
    } // i

    // reads in all of the data into the map
    for(size_t i = 0; i < size; i++){
        for (size_t j = 0; j < size; j++){
            Map_Tile temp_tile;
            inputStream >> temp_tile.rubble;
            map2D[i][j] = temp_tile;
        }
    }
}


// (Escape function)

void Mine::escape(){

    // (FIRST) Add the tile with the starting row and column to the discovered PQ
    Tile first_tile;
    first_tile.row = start_row;
    first_tile.column = start_column;
    first_tile.rubble = map2D[start_row][start_column].rubble;
    map2D[start_row][start_column].discovered = true;
    mainPQ.push(first_tile);
    

    // (SECOND) Keep looking for an escape until the miner has escaped
    while(!escaped){
        
        // (creates a tile called check that represents the top of the priority queue)
        Tile check = mainPQ.top();
        mainPQ.pop();

        // (checks that the tile is not being repeated with the wrong value)
        if(check.rubble == map2D[check.row][check.column].rubble){

            if(stat_mode && check.rubble != 0){
                stat_vec.push_back(check);
            }

            // (discovers all of the surrounding map2D tiles if the checked tile isn't tnt)
            if(check.rubble != -1){
                discover(check);
            }
        
            
            // (Not tnt or 0 tile)
            if(check.rubble > 0){

                if(verbose_mode){
                    cout << "Cleared: " << check.rubble << " at [" << check.row << ","
                     << check.column << "]" << "\n";
                } 

                num_cleared++;
                total_rubble = total_rubble + check.rubble;
                
                if(median_mode){
                    find_median(check.rubble);
                }

            } 


            // (Not regular or 0 tile)
            if(check.rubble == -1) {
            
                if(verbose_mode){
                    cout << "TNT explosion at [" << check.row << "," << check.column
                     << "]!" << "\n";
                }

                map2D[check.row][check.column].discovered_tnt = true;

                //discovers all of the surrounding tiles and adds them to tnt PQ
                discover_tnt(check);

                while(tntPQ.empty() == false){

                    Tile check_tnt = tntPQ.top();
                    tntPQ.pop();

                    if(check_tnt.rubble == -1){

                        discover_tnt(check_tnt);
                        
                        if(verbose_mode){
                            cout << "TNT explosion at [" << check_tnt.row << "," << check_tnt.column
                            << "]!" << "\n";
                        }

                    } else if(check_tnt.rubble > 0) {

                        num_cleared++;
                        total_rubble = total_rubble + check_tnt.rubble;
                    
                        if(verbose_mode){
                            cout << "Cleared by TNT: " << check_tnt.rubble << " at [" << check_tnt.row 
                            << "," << check_tnt.column << "]" << "\n";
                        }
                        
                        if(median_mode){
                            find_median(check_tnt.rubble);
                        }

                    }

                    if(stat_mode && check_tnt.rubble != 0){
                        stat_vec.push_back(check_tnt);
                    }

                }
            }

            map2D[check.row][check.column].rubble = 0;
            map2D[check.row][check.column].searched = true;
        }
    }
}


void Mine::output(){

    cout << "Cleared " << num_cleared << " tiles containing " << total_rubble << " rubble and escaped." << "\n";

    
    if(stat_mode){

        size_t num = 0;
        for(int i = 0; i < num_stats; i++){
            num++;
        }

        if(stat_vec.size() < num){
            num = stat_vec.size();
        } 

        // Printing out first cleared
        cout << "First tiles cleared:" << "\n";
        for(size_t i = 0; i < num; i++){
            if(stat_vec[i].rubble == -1){
                cout << "TNT at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            } else {
                cout << stat_vec[i].rubble << " at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            }
        }
        
        // Printing out last cleared
        cout << "Last tiles cleared:" << "\n";
        reverse(stat_vec.begin(), stat_vec.end());
        for(size_t i = 0; i < num; i++){
            if(stat_vec[i].rubble == -1){
                cout << "TNT at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            } else {
                cout << stat_vec[i].rubble << " at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            }
        }

        // Printing out easiest cleared
        cout << "Easiest tiles cleared:" << "\n";
        Larger_Tile less;
        sort(stat_vec.begin(), stat_vec.end(), less);
        for(size_t i = 0; i < num; i++){
            if(stat_vec[i].rubble == -1){
                cout << "TNT at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            } else {
                cout << stat_vec[i].rubble << " at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            }
        }

        // Printing out hardest cleared
        cout << "Hardest tiles cleared:" << "\n";
        Less_Tile large;
        sort(stat_vec.begin(), stat_vec.end(), large);
        for(size_t i = 0; i < num; i++){
            if(stat_vec[i].rubble == -1){
                cout << "TNT at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            } else {
                cout << stat_vec[i].rubble << " at [" << stat_vec[i].row << "," << stat_vec[i].column << "]" << "\n";
            }
        }
    }
    
}




void Mine:: discover(const Tile& check){
    // Up, Down, Left, Right
    Tile input;

    //Case 1 Discover Up
    if(check.row > 0){
        if(map2D[check.row - 1][check.column].discovered == false){
            map2D[check.row - 1][check.column].discovered = true;
            input.row = check.row - 1;
            input.column = check.column;
            input.rubble = map2D[check.row - 1][check.column].rubble;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }

    //Case 2 Discover Down
    if(check.row < size - 1){
        if(map2D[check.row + 1][check.column].discovered == false){
            map2D[check.row + 1][check.column].discovered = true;
            input.row = check.row + 1;
            input.column = check.column;
            input.rubble = map2D[check.row + 1][check.column].rubble;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }

    //Case 3 Discover Left
    if(check.column > 0){
        if(map2D[check.row][check.column - 1].discovered == false){
            map2D[check.row][check.column - 1].discovered = true;
            input.row = check.row;
            input.column = check.column - 1;
            input.rubble = map2D[check.row][check.column - 1].rubble;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }

    //Case 4 Discover Right
    if(check.column < size - 1){
        if(map2D[check.row][check.column + 1].discovered == false){
            map2D[check.row][check.column + 1].discovered = true;
            input.row = check.row;
            input.column = check.column + 1;
            input.rubble = map2D[check.row][check.column + 1].rubble;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }
}

void Mine:: discover_tnt(const Tile& check){
    //Up, Down, Left, Right
    Tile input;

    //Case 1 Discover Up
    if(check.row > 0){
        if(map2D[check.row - 1][check.column].searched == false && map2D[check.row - 1][check.column].discovered_tnt == false){

            input.row = check.row - 1;
            input.column = check.column;
            input.rubble = map2D[check.row - 1][check.column].rubble;
            tntPQ.push(input);

            map2D[check.row - 1][check.column].discovered = true;
            map2D[check.row - 1][check.column].discovered_tnt = true;
            map2D[check.row - 1][check.column].rubble = 0;

            input.rubble = 0;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }

    //Case 2 Discover Down
    if(check.row < size - 1){
        if(map2D[check.row + 1][check.column].searched == false && map2D[check.row + 1][check.column].discovered_tnt == false){

            input.row = check.row + 1;
            input.column = check.column;
            input.rubble = map2D[check.row + 1][check.column].rubble;
            tntPQ.push(input);

            map2D[check.row + 1][check.column].discovered = true;
            map2D[check.row + 1][check.column].discovered_tnt = true;
            map2D[check.row + 1][check.column].rubble = 0;

            input.rubble = 0;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }

    //Case 3 Discover Left
    if(check.column > 0){
        if(map2D[check.row][check.column - 1].searched == false && map2D[check.row][check.column - 1].discovered_tnt == false){

            input.row = check.row;
            input.column = check.column - 1;
            input.rubble = map2D[check.row][check.column - 1].rubble;
            tntPQ.push(input);

            map2D[check.row][check.column - 1].discovered = true;
            map2D[check.row][check.column - 1].discovered_tnt = true;
            map2D[check.row][check.column - 1].rubble = 0;

            input.rubble = 0;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }

    //Case 4 Discover Right
    if(check.column < size - 1){
        if(map2D[check.row][check.column + 1].searched == false && map2D[check.row][check.column + 1].discovered_tnt == false){

            input.row = check.row;
            input.column = check.column + 1;
            input.rubble = map2D[check.row][check.column + 1].rubble;
            tntPQ.push(input);

            map2D[check.row][check.column + 1].discovered = true;
            map2D[check.row][check.column + 1].discovered_tnt = true;
            map2D[check.row][check.column + 1].rubble = 0;

            input.rubble = 0;
            mainPQ.push(input);
        }
    } else {
        escaped = true;
    }
}



void Mine::find_median(double input){

    if(max_heap.size() > min_heap.size()){
        if(input < median){
            double temp = max_heap.top();
            min_heap.push(temp);
            max_heap.pop();
            max_heap.push(input);
        } else {
            min_heap.push(input);
        }

        median = (max_heap.top() + min_heap.top()) / 2;

    } else if(max_heap.size() < min_heap.size()){
        if(input > median){
            double temp = min_heap.top();
            max_heap.push(temp);
            min_heap.pop();
            min_heap.push(input);
        } else {
            max_heap.push(input);
        }

        median = (max_heap.top() + min_heap.top()) / 2;

    } else {

        if(input < median){
            max_heap.push(input);
            median = max_heap.top();
        } else {
            min_heap.push(input);
            median = min_heap.top();
        }
    }

    cout << "Median difficulty of clearing rubble is: " << median << "\n";
} 

