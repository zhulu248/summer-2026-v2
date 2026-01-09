#include <boost/thread.hpp>
#include <iostream>

boost::mutex my_mutex;

int main(){

    my_mutex.lock();
    std::cout << "LOCKED\n";
    my_mutex.unlock();
    std::cout << "WORKING!\n";

}