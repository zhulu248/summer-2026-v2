/*
 * pizza.h -- public interface to pizza delivery library functions.
 *
 */


// Pizza delivery program
#include <iostream>
#include <fstream>
#include <vector>
#include <tuple>
#include <set>
#include <cstdlib>
#include <ostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

extern mutex cout_mutex;

struct location_t {
    unsigned int x;
    unsigned int y;
};

/*
void driver_ready(unsigned int driver, location_t location);
void drive(unsigned int driver, location_t start, location_t end);

void customer_ready(unsigned int customer, location_t location);
void pay(unsigned int customer, unsigned int driver);

void match(unsigned int customer, unsigned int driver);
*/



//mutex
mutex mutex1;

//cvs

cv waitingForMatchingDrivers;
cv waitingForPaymentDrivers;

cv waitingToPayCustomers;

cv waitingMatchingThread;

//shared global variables
std::set<unsigned int> driver_ready_set;
std::set<unsigned int> customer_ready_set;

struct driverStruct{
    location_t currLoc={0,0};
    bool isMatchedDriver=false;
    unsigned int matchedCustomer;
    bool isDriverArrived=false;
    bool isDriverPaid=false;
};

struct customerStruct{
    int currentLocationIndex=0; //index of location vector
    std::vector<location_t> customerCoordinates;
    bool isMatchedCustomer=false;
    unsigned int matchedDriver;//

};

std::vector<driverStruct> drivers;
std::vector<customerStruct> customers;

// the driver function is used by the driver threads
//it announces driver ready, waits for match, drives, and waits to be paid per order
//the driver function requires an arguement num which corresponds to the driver's number
void driver(uintptr_t num){
    while (true){
        mutex1.lock();
        driverStruct& d=drivers[num];
        d.isMatchedDriver=false;
        d.isDriverPaid=false;
        d.isDriverArrived=false;
        std::cout<< "driver ready" << num << d.currLoc.x << d.currLoc.y<<"\n";
        //driver_ready(num,d.currLoc);
        driver_ready_set.insert(num);
        waitingMatchingThread.signal();
        
        while(!d.isMatchedDriver){
            waitingForMatchingDrivers.wait(mutex1);
        }

        customerStruct& c=customers[d.matchedCustomer];
        mutex1.unlock();
        std::cout<< "driving" << num << c.customerCoordinates[c.currentLocationIndex].x << c.customerCoordinates[c.currentLocationIndex].y<<"\n";
        //drive(num, d.currLoc, c.customerCoordinates[c.currentLocationIndex]);
        
        mutex1.lock();
        d.currLoc = c.customerCoordinates[c.currentLocationIndex];
        d.isDriverArrived=true;
        waitingToPayCustomers.broadcast();
        while(!d.isDriverPaid){
            waitingForPaymentDrivers.wait(mutex1);
        }
        mutex1.unlock();
    }
    
}

// the customer function is used by the customer threads
//it announces customer ready, waits for match and driver to arrive and pays per order
//the customer function requires an arguement num which corresponds to the customer's number
void customer(uintptr_t num){
    mutex1.lock();
    customerStruct& c=customers[num];
    

    while(c.currentLocationIndex<int(c.customerCoordinates.size())){
        std::cout<< "customer ready" << num << c.customerCoordinates[c.currentLocationIndex].x << c.customerCoordinates[c.currentLocationIndex].y<<"\n";
        //customer_ready(num,c.customerCoordinates[c.currentLocationIndex]);
        customer_ready_set.insert(num);
        c.isMatchedCustomer=false;

        waitingMatchingThread.signal();

        while((!c.isMatchedCustomer) || (!drivers[c.matchedDriver].isDriverArrived)){
            waitingToPayCustomers.wait(mutex1);
        }
        std::cout<< "pay" << num << customers[num].matchedDriver <<"\n";
        
        //pay(num,customers[num].matchedDriver);
        drivers[c.matchedDriver].isDriverPaid=true;
        waitingForPaymentDrivers.broadcast();
        ++c.currentLocationIndex;
        
    }
    mutex1.unlock();
}

// find rectilinear distance b/w customer's (c_loc) and driver's (d_loc) location resp.
int dist(location_t c_loc,location_t d_loc){
    return std::abs(int(c_loc.x)-int(d_loc.x)) + std::abs(int(c_loc.y)-int(d_loc.y));
}

//matching is used by the matcher thread that finds valid matches
//the arg parameter is not used and is for the syntax as per spec
void matching(uintptr_t arg){

    while (true){
        mutex1.lock();

        while(customer_ready_set.empty() or driver_ready_set.empty()){
            waitingMatchingThread.wait(mutex1);
        }
        

        int best_dist = 100;
        unsigned int cnum,dnum;
        for(unsigned int d:driver_ready_set){
            for(unsigned int c:customer_ready_set){
                int distance= dist(customers[c].customerCoordinates[customers[c].currentLocationIndex],drivers[d].currLoc);
                if(distance<=best_dist){
                    cnum=c;
                    dnum=d;
                    best_dist=distance;
                }

            }
        }
        std::cout<< "match" << cnum<< dnum <<"\n";
        
        //match(cnum,dnum);
        
        drivers[dnum].matchedCustomer=cnum;
        drivers[dnum].isMatchedDriver=true;
        driver_ready_set.erase(dnum);

        customers[cnum].matchedDriver=dnum;
        customers[cnum].isMatchedCustomer=true;
        customer_ready_set.erase(cnum);

        waitingForMatchingDrivers.broadcast();
        waitingToPayCustomers.broadcast();
        
        mutex1.unlock();
    }
 
}

//parent thread spins the driver threads, customer threads, and matcher thread
//the arg parameter is not used and is for the syntax as per spec
void managingThread(uintptr_t arg){
    for (unsigned int i=0; i<drivers.size(); i++){
        thread d(driver, static_cast<uintptr_t>(i));
    }
    for (unsigned int i=0; i<customers.size(); i++){
        thread c(customer, static_cast<uintptr_t>(i));
    }
    thread matcher(matching,reinterpret_cast<uintptr_t>("matching thread spun"));
}

//initializes vector of structs for drivers and customers, reads cutomer files, and boots
//argc is number and argv is list of command line arguements
int main(int argc, char **argv){
    //runCommand numDriver cf1 cf2 ...

    int numDrivers = 2;
    int numCustomers= 2;

    drivers.resize(numDrivers);
    customers.resize(numCustomers);
    for (int i=0; i<numDrivers;++i){
        driverStruct d_s;
        d_s.matchedCustomer=numCustomers;
        drivers[i]=d_s;

    }
    bool cnn=true;
    // read file data
    for (int i=2;i<4;i++){
        customerStruct c_s;
        c_s.matchedDriver=numDrivers;
        customers[i-2]=c_s;

        // std::ifstream inputFile(argv[i]);
        // if(!inputFile.is_open()){
        //     std::cerr <<"Error: File not open!";
        //     return 1;
        // }
        // unsigned int x,y;

        if(cnn){
            customers[i-2].customerCoordinates.push_back(location_t{0,4});
            customers[i-2].customerCoordinates.push_back(location_t{5,0});
            cnn=false;
        }
        else{
            customers[i-2].customerCoordinates.push_back(location_t{7,3});
            customers[i-2].customerCoordinates.push_back(location_t{1,0});
        }
        

        //cust1={struct(x1,y1),stuct(x2,y2),...}
        // customer_ready_set.insert(static_cast<unsigned int>(i-2));
    }
    cpu::boot(16, managingThread, 0, false, false, 0);
}


/*

driver ready000
driver ready100
customer ready004
customer ready173
match01
match10
driving073
driving104
pay01
customer ready050
pay10
customer ready110
driver ready073
driver ready104
match11
match00
driving050
driving110
pay00
pay11
driver ready050
driver ready110
All CPUs suspended.  Exiting.

*/