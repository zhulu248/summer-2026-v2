// Project Identifier: 19034C8F3B1196BF8E0C6E1C0F973D2FD550B88F

#ifndef MINE_HPP
#define MINE_HPP


#include <vector>
#include <iostream>
#include <algorithm> // std::sort
#include <getopt.h>
#include <string>    // needed for VS
#include <queue>
#include <stdlib.h>
using namespace std;


// (struct for each individual tile in the grid)
struct Map_Tile {

    int rubble = 0;
    bool discovered = false;
    bool searched = false;
    bool discovered_tnt = false;

};

// (struct for the tiles that are added to mainPQ or tntPQ)
struct Tile {

    int rubble = 0;
    size_t row = 0;
    size_t column = 0;
};

// (functor for comparing which tile is smaller (higher priority))
struct Less_Tile {
    bool operator()(const Tile &left, const Tile &right){

        
        if(left.rubble > right.rubble){
            return true;
        } else if(left.rubble == right.rubble){
            if(left.column > right.column){
                return true;
            } else if(left.column == right.column){
                if(left.row > right.row){
                    return true;
                }
            }
        }

        return false;
    }   
};

// (functor for comparing which tile is bigger (lower priority))
struct Larger_Tile {
    bool operator()(const Tile &left, const Tile &right){


        if(left.rubble < right.rubble){
            return true;
        } else if(left.rubble == right.rubble){
            if(left.column < right.column){
                return true;
            } else if(left.column == right.column){
                if(left.row < right.row){
                    return true;
                }
            }
        }
        
        return false;
    }   
};

class Mine {

private:

// (bools for command line arguments)
bool verbose_mode;
bool median_mode;
bool stat_mode;

// (char for the Map Type)
string mode;

// (bool for whether or not the miner has escaped)
bool escaped;

// (size_t for the dimensions)
uint32_t size;

// (size_t for start rows and columns)
size_t start_row;
size_t start_column;

string start_row_string;
string start_column_string;

// (vector for holding the grid)
vector<vector<Map_Tile>> map2D;

// (priority queue for the discovered tile)
priority_queue<Tile, vector<Tile>, Less_Tile> mainPQ; 

// (priority queue for the TNT explosions)
priority_queue<Tile, vector<Tile>, Less_Tile> tntPQ;

// (need these for summary line)
size_t num_cleared;
int total_rubble;

// (queues for finding the median rubble)
double median;
priority_queue<double> max_heap; // this stores the lower half
priority_queue<double, vector<double>, greater<double>> min_heap; // this stores the higher half

// (vector for storing all of the cleared tiles (Note: You will use this for stat-mode))
vector<Tile> stat_vec;
int num_stats;

// (private function for discovering adjacent tiles)
void discover(const Tile& check);
void discover_tnt(const Tile& check);

// (private function for dealing with median mode)
void find_median(double input);


public:

// Default Constructor
Mine();

// (gets options from the command line)
void getOptions(int argc, char** argv);

// (read in data from the input file)
void readIN();

// (loop that keeps going until a tile is cleared that is on the edge of map (escaped))
void escape();

// (outputs all of the data based on the command line arguments)
void output();

};







#endif