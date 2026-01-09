// Project Identifier: 50EB44D3F029ED934858FFFCEAC3547C68768FC9

#include <vector>
#include <iostream>
#include <algorithm> // std::sort
#include <getopt.h>
#include <string>    // needed for VS
#include <deque>
#include "letterman.hpp"
using namespace std;

// the final test for larger simple sample is off by one (go to office hours)

int main(int argc, char** argv){
    std::ios_base::sync_with_stdio(false);

    Letterman created;
    created.getOptions(argc, argv);
    created.readDict();
    created.search();
    created.output();
}