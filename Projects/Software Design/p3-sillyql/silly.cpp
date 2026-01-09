// Project Identifier: C0F4DFE8B340D81183C208F70F9D2D797908754D

#include <vector>
#include <iostream>
#include <sstream>
#include <algorithm> // stable_partition   
#include <stdlib.h>
#include "database.h"
#include "TableEntry.h"
using namespace std;

int main(int argc, char** argv){
    std::ios_base::sync_with_stdio(false);
    cin >> std::boolalpha;  
    cout << std::boolalpha; 

    Database All;
    All.getOptions(argc, argv);
    All.Shell();
    
}