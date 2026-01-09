#include <iostream>
#include <cstring>
#include <unistd.h>
#include "vm_app.h"

int main() {

    char* filename = static_cast<char*>(vm_map(nullptr, 0));
    char* filename1 = static_cast<char*>(vm_map(nullptr, 0));
    char* filename2 = static_cast<char*>(vm_map(nullptr, 0));
    char* filename3 = static_cast<char*>(vm_map(nullptr, 0));
    char* filename4 = static_cast<char*>(vm_map(nullptr, 1));
    char* filename5 = static_cast<char*>(vm_map(nullptr, 0));
    char* filename6 = static_cast<char*>(vm_map(nullptr, 3));
    char* filename7 = static_cast<char*>(vm_map(nullptr, 0));
    char* filename8 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 1, 2, 3, 4

    strcpy(filename5, "writing to 5");

    // 2, 3, 4, 5

    std::cout << filename4 << "\n";
    std::cout << filename6 << "\n";
    std::cout << filename7 << "\n";
    std::cout << filename8 << "\n";

    // now 5 gets evicted: 4, 6, 7, 8

    strcpy(filename1, "writing to 1");
    strcpy(filename2, "writing to 2");
    strcpy(filename3, "writing to 3");
    strcpy(filename4, "writing to 4");

    // 1, 2, 3, 4

    strcpy(filename5, "second writing to 5");

    // 2, 3, 4, 5

    std::cout << filename1 << "\n";

    // 3, 4, 5, 1

    std::cout << filename4 << "\n";
    std::cout << filename6 << "\n";
    std::cout << filename7 << "\n";
    std::cout << filename8 << "\n";

    // 4, 6, 7, 8

    std::cout << filename8 << "\n";

    // 4, 6, 3, 7, then 6, 3, 7, 8

    strcpy(filename1, "writing to 1");

    // 6, 3, 7, 1

    std::cout << filename2 << "\n";

    // 3, 7, 1, 2

    std::cout << filename5 << "\n";
    std::cout << filename6 << "\n";
    std::cout << filename7 << "\n";
    std::cout << filename8 << "\n";

    // 4, 6, 7, 8

    strcpy(filename1, "second writing to 1");
    strcpy(filename, "writing to 0");

    // 7, 8, 1, 0

    std::cout << filename7 << "\n";
    std::cout << filename8 << "\n";

    // 1, 0, 7, 8

    pid_t pid = fork();

    if(pid != 0){

        strcpy(filename5, "child writing to 5");
        std::cout << filename << "\n";
        std::cout << filename1 << "\n";
        std::cout << filename2 << "\n";
        std::cout << filename3 << "\n";
        strcpy(filename6, "child writing to 6");

        pid_t pid2 = fork();

        if(pid2 != 0){

            char* child1 = static_cast<char*>(vm_map(nullptr, 0));
            char* child2 = static_cast<char*>(vm_map(nullptr, 3));
            char* child3 = static_cast<char*>(vm_map(nullptr, 0));
            char* child4 = static_cast<char*>(vm_map(nullptr, 0));

            strcpy(filename1, "child writing to 5");
            std::cout << filename << "\n";
            std::cout << filename6 << "\n";
            strcpy(child3, "child writing to 5");
            std::cout << filename2 << "\n";
            std::cout << filename5 << "\n";
            strcpy(filename2, "child writing to 6");

        }
        else{

            strcpy(filename4, "child writing to 5");
            std::cout << filename3 << "\n";
            std::cout << filename1 << "\n";
            std::cout << filename4 << "\n";
            std::cout << filename8 << "\n";
            strcpy(filename7, "child writing to 6");

        }

    }
    else{

        char* child1 = static_cast<char*>(vm_map(nullptr, 0));
        char* child2 = static_cast<char*>(vm_map(nullptr, 3));
        char* child3 = static_cast<char*>(vm_map(nullptr, 0));
        char* child4 = static_cast<char*>(vm_map(nullptr, 0));

        strcpy(filename7, "parent writing to 7");
        std::cout << filename1 << "\n";
        std::cout << filename2 << "\n";
        strcpy(child4, "parent writing to child4");
        std::cout << filename << "\n";
        std::cout << filename3 << "\n";
        strcpy(filename7, "second parent writing to 7");

        pid_t pid2 = fork();

        if(pid2 != 0){

            std::cout << filename1 << "\n";
            std::cout << filename2 << "\n";
            strcpy(child4, "second parent writing to child4");
            std::cout << filename << "\n";
            std::cout << filename3 << "\n";

            pid_t pid3 = fork();

            if(pid3 != 0){

                strcpy(filename7, "child writing to 5");
                strcpy(filename5, "child writing to 5");
                strcpy(child3, "child writing to child3");
                strcpy(child2, "child writing to child2");
                strcpy(filename6, "child writing to 5");
                strcpy(filename4, "child writing to 5");

            }
            else{

                std::cout << child4 << "\n";
                std::cout << filename4 << "\n";
                std::cout << child1 << "\n";
                std::cout << filename2 << "\n";

                pid_t pid4 = fork();

                if(pid4 != 0){

                    char* child8 = static_cast<char*>(vm_map(nullptr, 0));
                    char* child9 = static_cast<char*>(vm_map(nullptr, 0));
                    char* child10 = static_cast<char*>(vm_map(nullptr, 0));
                    char* child11 = static_cast<char*>(vm_map(nullptr, 0));

                    std::cout << filename2 << "\n";
                    std::cout << child9 << "\n";
                    std::cout << child10 << "\n";
                    std::cout << child8 << "\n";

                }
                else{

                    vm_yield();

                    // filename2 shouldn't be evicted
                    std::cout << filename1 << "\n";
                    std::cout << filename3 << "\n";
                    std::cout << filename4 << "\n";

                    strcpy(filename2, "writing to this again");

                    std::cout << filename1 << "\n";
                    std::cout << filename3 << "\n";
                    std::cout << filename4 << "\n";
                    strcpy(filename5, "writing to this again");

                    // now filename 2 should be evicted

                }

            }

        }

    }

}
