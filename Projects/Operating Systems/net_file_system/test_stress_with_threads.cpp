#include <iostream>
#include <cstdlib>
#include <random>
#include <cassert>
#include <thread>
#include "fs_client.h"

void worker(){

    int status;

    const char* writedata = "We hold these truths to be self-evident, that all men are created equal, that they are endowed by their Creator with certain unalienable Rights, that among these are Life, Liberty and the pursuit of Happiness. -- That to secure these rights, Governments are instituted among Men, deriving their just powers from the consent of the governed, -- That whenever any Form of Government becomes destructive of these ends, it is the Right of the People to alter or to abolish it, and to institute new Government, laying its foundation on such principles and organizing its powers in such form, as to them shall seem most likely to effect their Safety and Happiness.";

    char readdata[FS_BLOCKSIZE];

    std::string prev1 = "/first";
    std::string prev2 = "/second";

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(1, 100);


        for(int i = 0; i < 500; i += 3){

        int num = i % 17;

        // create

        std::string path1 = prev1;
        std::string path2 = prev2;

        if(num == 0){

            path1 = path1 + '/' + std::to_string(i);
            status = fs_create("user1", path1.c_str(), 'd');

        }
        else if(num == 1){

            std::string path = path2;

            //for(int j = i; j < 125; ++j){
                status = fs_writeblock("user1", path1.c_str(), 0, writedata);

                path1 = path + '/' + std::to_string(i);
                status = fs_create("user1", path1.c_str(), 'd');

                path1 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user1", path1.c_str(), 'f');  

                status = fs_delete("user1", path1.c_str());

                path1 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user1", path1.c_str(), 'f');  

                status = fs_writeblock("user1", path1.c_str(), 0, writedata);

            //}

            path1 = path + '/' + std::to_string(i);
            status = fs_create("user1", path1.c_str(), 'd');

        }
        else if(num == 2){

            std::string path = path1;

            //for(int j = i; j > 0 ; --j){

                status = fs_readblock("user1", path1.c_str(), 0, readdata);

                path1 = path + '/' + std::to_string(i);
                status = fs_create("user1", path1.c_str(), 'd');

                path1 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user1", path1.c_str(), 'f');  

                status = fs_delete("user1", path1.c_str());

                path1 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user1", path1.c_str(), 'f');  

                status = fs_readblock("user1", path1.c_str(), 0, readdata);

            //}

            path1 = path + '/' + std::to_string(i);
            status = fs_create("user2", path1.c_str(), 'd');

        }
        else if(num == 3){

            //status = fs_delete("user1", path1.c_str());

        }
        else if(num == 4){

            path2 = path2 + '/' + std::to_string(i);
            status = fs_create("user2", path2.c_str(), 'd');

        }
        else if(num == 5){

            status = fs_writeblock("user2", path2.c_str(), i, writedata);

        }
        else if(num == 6){

            status = fs_readblock("user2", path2.c_str(), 0, readdata);

        }
        else if(num == 7){

            //status = fs_delete("user2", path2.c_str());

        }
        else if(num == 8){

            path1 = path1 + '/' + std::to_string(i);
            status = fs_create("user1", path1.c_str(), 'f');

        }
        else if(num == 9){

            status = fs_readblock("user1", path1.c_str(), 0, readdata);

        }
        else if(num == 10){

            //status = fs_delete("user1", path1.c_str());

        }
        else if(num == 11){

            path2 = path2 + '/' + std::to_string(i);
            status = fs_create("user2", path2.c_str(), 'f');

        }
        else if(num == 12){

            std::string path = path2;

            //for(int j = i; j < 125; ++j){
                status = fs_writeblock("user2", path2.c_str(), 0, writedata);

                path2 = path + '/' + std::to_string(i);
                status = fs_create("user2", path2.c_str(), 'd');

                path2 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user2", path2.c_str(), 'f');  

                status = fs_delete("user2", path2.c_str());

                path2 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user2", path2.c_str(), 'f');  

                status = fs_writeblock("user2", path2.c_str(), 0, writedata);

            //}

            path2 = path + '/' + std::to_string(i);
            status = fs_create("user2", path2.c_str(), 'd');

        }
        else if(num == 13){

            std::string path = path2;

            //for(int j = i; j > 0 ; --j){

                status = fs_readblock("user2", path2.c_str(), 0, readdata);

                path2 = path + '/' + std::to_string(i);
                status = fs_create("user2", path2.c_str(), 'd');

                path2 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user2", path2.c_str(), 'f');  

                status = fs_delete("user2", path2.c_str());

                path2 = path + '/' + std::to_string(i) + std::to_string(i);
                status = fs_create("user2", path2.c_str(), 'f');  

                status = fs_readblock("user2", path2.c_str(), 0, readdata);

            //}

            path2 = path + '/' + std::to_string(i);
            status = fs_create("user2", path2.c_str(), 'd');

        }
        else if(num == 14){

            path2 = path2 + '/' + std::to_string(i);
            status = fs_create("user2", path2.c_str(), 'd');     

        }
        else if(num == 15){

            path1 = path1 + '/' + std::to_string(i);
            status = fs_create("user1", path1.c_str(), 'f');  

        }
        else if(num == 16){

            path2 = path2 + '/' + std::to_string(i);
            status = fs_create("user2", path2.c_str(), 'f');  

        }


        if(!status){
            prev1 = path1;
            prev2 = path2;
        }

    }

}

int main(int argc, char* argv[])
{
    char* server;
    int server_port;

    const char* writedata = "We hold these truths to be self-evident, that all men are created equal, that they are endowed by their Creator with certain unalienable Rights, that among these are Life, Liberty and the pursuit of Happiness. -- That to secure these rights, Governments are instituted among Men, deriving their just powers from the consent of the governed, -- That whenever any Form of Government becomes destructive of these ends, it is the Right of the People to alter or to abolish it, and to institute new Government, laying its foundation on such principles and organizing its powers in such form, as to them shall seem most likely to effect their Safety and Happiness.";

    char readdata[FS_BLOCKSIZE];

    int status;

    if (argc != 3) {
        std::cout << "error: usage: " << argv[0] << " <server> <serverPort>\n";
        exit(1);
    }
    server = argv[1];
    server_port = atoi(argv[2]);

    fs_clientinit(server, server_port);

    std::thread t1(worker);
    std::thread t2(worker);

}
