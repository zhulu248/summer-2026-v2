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

    std::cout << filename1 << "\n";
    std::cout << filename2 << "\n";
    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    // TESTING: a zero page in memory getting evicted because it is dirty

    // dirty written back to mem

    // 1 (0), 2 (0), 3 (0), 4 (0)

    strcpy(filename5, "5: writing to filename5");

    // 2 (0), 3 (0), 4 (0), 5 (dirty)

    std::cout << filename3 << "\n";
    std::cout << filename4 << "\n";

    strcpy(filename5, "5: writing to filename5 again");

}