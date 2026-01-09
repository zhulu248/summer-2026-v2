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
#include "iomanip"
using namespace std;



int main(int argc, char** argv){
    std::ios_base::sync_with_stdio(false);
    cout << std::fixed << std::setprecision(2);

    Mine mine;
    mine.getOptions(argc, argv);
    mine.readIN();
    mine.escape();
    mine.output();
    
}