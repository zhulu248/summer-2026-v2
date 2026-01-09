#include <iostream>
#include <cstring>
#include <unistd.h>
#include "vm_app.h"

int main(){

    char* filename1 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename1 << "\n";

    // 1 (0)

    char* filename2 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename2 << "\n";

    // 1 (0), 2 (0)

    char* filename3 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename3 << "\n";

    // 1 (0), 2 (0), 3 (0)

    char* filename4 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename4 << "\n";

    // 1 (0), 2 (0), 3 (0), 4 (0)

    char* filename5 = static_cast<char*>(vm_map(nullptr, 0));

    // TESTING:

    strcpy(filename5, "writing to filename5 in child");

    pid_t pid = fork();

    if(pid != 0){ // child process

        // make new page
        char* filename7 = static_cast<char*>(vm_map(nullptr, 0));

        // write to zero page
        strcpy(filename1, "writing to filename1 in child");
                
        // read written + zero pages
        std::cout << filename5 << "\n";
        std::cout << filename2 << "\n";
        std::cout << filename7 << "\n";
        std::cout << filename4 << "\n";

        strcpy(filename5, "writing to filename5 in child");

        // read dirty + non written pages
        std::cout << filename5 << "\n";
        std::cout << filename2 << "\n";
        std::cout << filename7 << "\n";
        std::cout << filename4 << "\n";

        // write to new page
        strcpy(filename7, "writing to filename1 in child");
        
        std::cout << filename5 << "\n";

        // write to dirty page
        strcpy(filename1, "writing to filename1 in child");

        // read dirty page
        std::cout << filename1 << "\n";
        std::cout << filename5 << "\n";
        std::cout << filename2 << "\n";
        std::cout << filename3 << "\n";
        std::cout << filename7 << "\n";
        std::cout << filename1 << "\n";

    }

}