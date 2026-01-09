#include <iostream>
#include <cstring>
#include <unistd.h>
#include "vm_app.h"

int main() {

    // create 2 swap pages and switch them and evict them
    char* p1 = static_cast<char*>(vm_map(nullptr, 0));
    char* p2 = static_cast<char*>(vm_map(nullptr, 0));
    // p4 do nothing
    char* p3 = static_cast<char*>(vm_map(nullptr, 0));
    char* p4 = static_cast<char*>(vm_map(nullptr, 0));

    // p1 read 
    for (unsigned int i=0; i<1930; i++) {
        std::cout << p1[i];
    }

    pid_t pid = fork();

    // p2 read write and read and evict
    for (unsigned int i=0; i<1930; i++) {
        std::cout << p2[i];
    }
    for (unsigned int i=0; i<1930; i++) {
        p2[i]='A';
    }

    pid_t pid2 = fork();

    //p3 write
    for (unsigned int i=0; i<1930; i++) {
        p3[i]='B';
    }
    //switch p1 with p2
    
    for (unsigned int i=0; i<1930; i++) {
        std::cout << p4[i];
    }
    char* p5 = static_cast<char*>(vm_map(nullptr, 0));
    //p1.evict
    for (unsigned int i=0; i<1930; i++) {
        p5[i]='C';
    }
    //P2.EVICT
    char* p6 = static_cast<char*>(vm_map(nullptr, 0));
    for (unsigned int i=0; i<1930; i++) {
        p6[i]='D';
    }

}