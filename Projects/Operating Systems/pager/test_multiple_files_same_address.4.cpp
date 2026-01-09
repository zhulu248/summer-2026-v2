#include <iostream>
#include <cstring>
#include <unistd.h>
#include "vm_app.h"

// testing ideas: after destroy, one file, multiple different files, one file + swap, multiple files + swap

int main() {

    char* filename = static_cast<char*>(vm_map(nullptr, 0));

    strcpy(filename, "papers.txt");

    char* filename1 = static_cast<char*>(vm_map(nullptr, 0));

    strcpy(filename1, "data1.bin");

    char* filename2 = static_cast<char*>(vm_map(nullptr, 0));

    strcpy(filename2, "data2.bin");

    char* filename3 = static_cast<char*>(vm_map(nullptr, 0));

    strcpy(filename3, "data3.bin");

    char* filename4 = static_cast<char*>(vm_map(nullptr, 0));

    strcpy(filename4, "data4.bin");

    char* p = static_cast<char*>(vm_map (filename, 0));
    char* p1 = static_cast<char*>(vm_map(filename1, 0));
    char* p2 = static_cast<char*>(vm_map(filename2, 0));
    char* p3 = static_cast<char*>(vm_map(filename3, 0));
    char* p4 = static_cast<char*>(vm_map(filename4, 0));
    char* p5 = static_cast<char*>(vm_map(filename4, 1));
    char* p6 = static_cast<char*>(vm_map(filename1, 0));
    char* p7 = static_cast<char*>(vm_map(filename2, 3));
    char* p8 = static_cast<char*>(vm_map(filename4, 0));
    char* p9 = static_cast<char*>(vm_map(filename, 0));

    std::cout << p1 << "\n";
    std::cout << p2 << "\n";
    std::cout << p3 << "\n";
    std::cout << p4 << "\n";

    // 1, 2, 3, 4

    strcpy(p5, "writing to 5");

    // 2, 3, 4, 5

    std::cout << p4 << "\n";
    std::cout << p6 << "\n";
    std::cout << p7 << "\n";
    std::cout << p8 << "\n";

    // now 5 gets evicted: 4, 6, 7, 8

    strcpy(p1, "writing to 1");
    strcpy(p2, "writing to 2");
    strcpy(p3, "writing to 3");
    strcpy(p4, "writing to 4");

    // 1, 2, 3, 4

    strcpy(p5, "second writing to 5");

    // 2, 3, 4, 5

    std::cout << p1 << "\n";

    // 3, 4, 5, 1

    std::cout << p4 << "\n";
    std::cout << p6 << "\n";
    std::cout << p3 << "\n";
    std::cout << p7 << "\n";
    std::cout << p8 << "\n";

    // 4, 6, 3, 7, then 6, 3, 7, 8

    strcpy(p1, "writing to 1");

    // 6, 3, 7, 1

    std::cout << p2 << "\n";

    // 3, 7, 1, 2

    std::cout << p5 << "\n";
    std::cout << p6 << "\n";
    std::cout << p7 << "\n";
    std::cout << p8 << "\n";

    // 4, 6, 7, 8

    strcpy(p1, "second writing to 1");
    strcpy(p, "writing to 0");

    // 7, 8, 1, 0

    std::cout << p7 << "\n";
    std::cout << p8 << "\n";

    // 1, 0, 7, 8

    pid_t pid = fork();

    if(pid != 0){

        strcpy(p5, "child writing to 5");
        std::cout << filename << "\n";
        std::cout << p1 << "\n";
        std::cout << p2 << "\n";
        std::cout << p3 << "\n";
        strcpy(p6, "child writing to 6");

        pid_t pid2 = fork();

        if(pid2 != 0){

            char* child1 = static_cast<char*>(vm_map(filename, 0));
            char* child2 = static_cast<char*>(vm_map(filename1, 3));
            char* child3 = static_cast<char*>(vm_map(filename2, 0));
            char* child4 = static_cast<char*>(vm_map(filename3, 0));

            strcpy(p1, "child writing to 5");
            std::cout << filename << "\n";
            std::cout << child1 << "\n";
            std::cout << p2 << "\n";
            strcpy(child3, "child writing to 5");
            std::cout << p5 << "\n";
            strcpy(p2, "child writing to 6");

        }
        else{

            strcpy(p4, "child writing to 5");
            std::cout << p3 << "\n";
            std::cout << p1 << "\n";
            std::cout << p4 << "\n";
            std::cout << p8 << "\n";
            strcpy(p7, "child writing to 6");

        }

    }
    else{

        char* child1 = static_cast<char*>(vm_map(filename3, 0));
        char* child2 = static_cast<char*>(vm_map(filename2, 3));
        char* child3 = static_cast<char*>(vm_map(filename1, 0));
        char* child4 = static_cast<char*>(vm_map(filename4, 0));

        strcpy(p7, "parent writing to 7");
        std::cout << p1 << "\n";
        std::cout << p2 << "\n";
        strcpy(child4, "parent writing to child4");
        std::cout << filename << "\n";
        std::cout << p3 << "\n";
        strcpy(p7, "second parent writing to 7");

        pid_t pid2 = fork();

        if(pid2 != 0){

            std::cout << p1 << "\n";
            std::cout << p2 << "\n";
            strcpy(child4, "second parent writing to child4");
            std::cout << filename << "\n";
            std::cout << p3 << "\n";

            pid_t pid3 = fork();

            if(pid3 != 0){

                strcpy(p7, "child writing to 5");
                strcpy(p5, "child writing to 5");
                strcpy(child3, "child writing to child3");
                strcpy(child2, "child writing to child2");
                strcpy(p6, "child writing to 5");
                strcpy(p4, "child writing to 5");

            }
            else{

                std::cout << p6 << "\n";
                std::cout << child1 << "\n";
                std::cout << child3 << "\n";
                std::cout << p2 << "\n";

                pid_t pid4 = fork();

                if(pid4 != 0){

                    char* child8 = static_cast<char*>(vm_map(filename3, 0));
                    char* child9 = static_cast<char*>(vm_map(filename1, 0));
                    char* child10 = static_cast<char*>(vm_map(filename, 0));
                    char* child11 = static_cast<char*>(vm_map(filename2, 0));

                    std::cout << p2 << "\n";
                    std::cout << child9 << "\n";
                    std::cout << child10 << "\n";
                    std::cout << child8 << "\n";

                }
                else{

                    vm_yield();

                    // filename2 shouldn't be evicted
                    std::cout << p1 << "\n";
                    std::cout << p3 << "\n";
                    std::cout << p4 << "\n";

                    strcpy(p2, "writing to this again");

                    std::cout << p1 << "\n";
                    std::cout << p3 << "\n";
                    std::cout << p4 << "\n";
                    strcpy(p5, "writing to this again");

                    // now filename 2 should be evicted

                }

            }

        }

    }
}
