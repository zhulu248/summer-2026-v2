#include <iostream>
#include <cstring>
#include <unistd.h>
#include "vm_app.h"

int main(){

    char* filename1 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename1 << "\n";

    strcpy(filename1, "papers.txt");

    // 1 (0)

    char* filename2 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename2 << "\n";

    strcpy(filename2, "papers.txt");

    // 1 (0), 2 (0)

    char* filename3 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename3 << "\n";

    strcpy(filename3, "papers.txt");

    // 1 (0), 2 (0), 3 (0)

    char* filename4 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename4 << "\n";

    strcpy(filename4, "papers.txt");

    // 1 (0), 2 (0), 3 (0), 4 (0)

    char* filename5 = static_cast<char*>(vm_map(nullptr, 0));

    strcpy(filename5, "papers.txt");

    // TESTING:

    std::cout << filename5 << "\n";

    // 2 (0), 3 (0), 4 (0), 5 (0)

    // TESTING: writing something to a zero page in memory

    // TESTING: a zero page getting evicted

    // at this point, filename1 gets evicted.
    
    strcpy(filename5, "writing to filename5");

    // 2 (0), 3 (0), 4 (0), 5 (dirty)

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // TESTING: a zero page in memory getting evicted because it is dirty

    // dirty written back to mem

    // 1 (0), 2 (0), 3 (0), 4 (0)

    strcpy(filename5, "5: writing to filename5");

    // TESTING: a swap backed page getting written to when not in physical memory

    // 2 (0), 3 (0), 4 (0), 5 (dirty)

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 1 (0), 2 (0), 3 (0), 4 (0)

    // TESTING: dirty page evicted

    // TESTING: a swap backed page getting read to when not in physical memory

    std::cout << filename5 << "\n";

    // 2 (0), 3 (0), 4 (0), 5 (not dirty)

    // TESTING: reading a zero page in memory

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 1 (0), 2 (0), 3 (0), 4 (0)

    // TESTING: writing to a zero page NOT in memory

    std::cout << filename5 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 5 , 2 (0), 3 (0), 4 (0)

    strcpy(filename1, "writing to filename1");

    // 2 (0), 3 (0), 4 (0), 1 (dirty)

    // TESTING: reading from a zero page NOT in memory

    std::cout << filename5 << "\n";

    // 3 (0), 4 (0), 1 (dirty), 5

    std::cout << filename2 << "\n";

    // 4 (0), 1 (dirty), 5, 2 

    pid_t pid = fork();

    // FOR THE CHILD PROCESS, FORK RETURNS 0.

    // make a new page, don't do anything with it
    char* filename6 = static_cast<char*>(vm_map(nullptr, 8));

    // write in but never evicted (dirty)
    strcpy(filename3, "writing to filename3");

    // 1 (dirty), 5, 2, 3 (dirty)

    std::cout << filename4 << "\n";

    if(pid == 0){ // child process

        pid_t pid2 = fork();

        if(pid2 == 0){ // child process

            char* filename7 = static_cast<char*>(vm_map(nullptr, 8));

            strcpy(filename5, "writing to filename1 in child");

            strcpy(filename1, "writing to filename1 in child");
                
            std::cout << filename5 << "\n";
            std::cout << filename2 << "\n";
            std::cout << filename7 << "\n";
            std::cout << filename4 << "\n";

            strcpy(filename7, "writing to filename1 in child");

            // this evicts filename 1

            std::cout << filename6 << "\n";
            strcpy(filename6, "writing to filename1 in child");


            std::cout << filename5 << "\n";
            std::cout << filename2 << "\n";
            std::cout << filename3 << "\n";
            std::cout << filename7 << "\n";


        }

    }

    filename1 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename1 << "\n";

    // 1 (0)

    filename2 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename2 << "\n";

    // 1 (0), 2 (0)

    filename3 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename3 << "\n";

    // 1 (0), 2 (0), 3 (0)

    filename4 = static_cast<char*>(vm_map(nullptr, 0));

    std::cout << filename4 << "\n";

    // 1 (0), 2 (0), 3 (0), 4 (0)

    filename5 = static_cast<char*>(vm_map(nullptr, 0));

    // TESTING:

    std::cout << filename5 << "\n";

    // 2 (0), 3 (0), 4 (0), 5 (0)

    // TESTING: writing something to a zero page in memory

    // TESTING: a zero page getting evicted

    // at this point, filename1 gets evicted.
    
    strcpy(filename5, "writing to filename5");

    // 2 (0), 3 (0), 4 (0), 5 (dirty)

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // TESTING: a zero page in memory getting evicted because it is dirty

    // dirty written back to mem

    // 1 (0), 2 (0), 3 (0), 4 (0)

    strcpy(filename5, "5: writing to filename5");

    // TESTING: a swap backed page getting written to when not in physical memory

    // 2 (0), 3 (0), 4 (0), 5 (dirty)

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 1 (0), 2 (0), 3 (0), 4 (0)

    // TESTING: dirty page evicted

    // TESTING: a swap backed page getting read to when not in physical memory

    std::cout << filename5 << "\n";

    // 2 (0), 3 (0), 4 (0), 5 (not dirty)

    // TESTING: reading a zero page in memory

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 1 (0), 2 (0), 3 (0), 4 (0)

    // TESTING: writing to a zero page NOT in memory

    std::cout << filename5 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // 5 , 2 (0), 3 (0), 4 (0)

    strcpy(filename1, "writing to filename1");

    // 2 (0), 3 (0), 4 (0), 1 (dirty)

    // TESTING: reading from a zero page NOT in memory

    std::cout << filename5 << "\n";

    // 3 (0), 4 (0), 1 (dirty), 5

    std::cout << filename2 << "\n";

    // 4 (0), 1 (dirty), 5, 2 

    pid_t pid3 = fork();

    // FOR THE CHILD PROCESS, FORK RETURNS 0.

    // make a new page, don't do anything with it
    filename6 = static_cast<char*>(vm_map(nullptr, 8));

    // write in but never evicted (dirty)
    strcpy(filename3, "writing to filename3");

    // 1 (dirty), 5, 2, 3 (dirty)

    std::cout << filename4 << "\n";

    // 1 (dirty), 5, 2, 3 (dirty)

    // test parent changing before child process
    // test parent changing AFTER child process

}