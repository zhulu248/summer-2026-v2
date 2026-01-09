#include <iostream>
#include <cstring>
#include <vector>
#include <unistd.h>
#include "vm_app.h"

int main() {

    std::vector<char*> pages;

    pages.resize(20);

    for(int i = 0; i < 20; ++i){

        pages[i] = static_cast<char*>(vm_map(nullptr, 0));

    }

    std::cout << pages[0] << "\n";
    std::cout << pages[1] << "\n";
    std::cout << pages[2] << "\n";
    std::cout << pages[3] << "\n";

    strcpy(pages[0], "writing to 0");

    pid_t pid = fork();

    if(pid != 0){

        strcpy(pages[9], "child writing to 9");
        std::cout << pages[0] << "\n";
        std::cout << pages[1] << "\n";
        std::cout << pages[2] << "\n";
        std::cout << pages[3] << "\n";
        strcpy(pages[19], "child writing to 19");

    }
    else{

        strcpy(pages[9], "parent writing to 9");
        std::cout << pages[0] << "\n";
        std::cout << pages[1] << "\n";
        std::cout << pages[2] << "\n";
        std::cout << pages[3] << "\n";
        strcpy(pages[19], "parent writing to 19");

    }

    
    
}
