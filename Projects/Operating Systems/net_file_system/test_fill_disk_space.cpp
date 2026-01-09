#include <iostream>
#include <cstdlib>
#include <cassert>
#include "fs_client.h"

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

    // creates 124 directory blocks * 8 direntry blocks = 992 blocks

    for(int i = 0; i < (124 * 8); ++i){
        std::string path = "/dir";
        path = path + std::to_string(i);
        status = fs_create("user1", path.c_str(), 'd');
        assert(!status);
    }

    // 992 more blocks -> 1984
    for(int i = 0; i < (124 * 8); ++i){
        std::string path = "/dir0/dir";
        path = path + std::to_string(i);
        status = fs_create("user1", path.c_str(), 'd');
        assert(!status);
    }

    // 992 more blocks -> 2976
    for(int i = 0; i < (124 * 8); ++i){
        std::string path = "/dir1/dir";
        path = path + std::to_string(i);
        status = fs_create("user1", path.c_str(), 'd');
        assert(!status);
    }

    // 992 more blocks -> 3968
    for(int i = 0; i < (124 * 8); ++i){
        std::string path = "/dir2/dir";
        path = path + std::to_string(i);
        status = fs_create("user1", path.c_str(), 'd');
        assert(!status);
    }

    // 127 blocks to reach 4095 used

    for(int i = 0; i < 124; ++i){
        std::string path = "/dir3/file";
        path = path + std::to_string(i);
        status = fs_create("user1", path.c_str(), 'f');
        assert(!status);
    }

    // 3 blocks to reach 4095 used

    for(int i = 0; i < 3; ++i){
        std::string path = "/dir4/file";
        path = path + std::to_string(i);
        status = fs_create("user1", path.c_str(), 'f');
        assert(!status);
    }


    // now disk is full

    status = fs_writeblock("user1", "/dir4/file0", 0, writedata);
    assert(!status);

    status = fs_readblock("user1", "/dir4/file0", 0, readdata);
    assert(!status);


    // try to add one more - should NOT work

    status = fs_create("user1", "/dir4/file3", 'f');
    assert(!status);

     // now disk is full

    status = fs_writeblock("user1", "/dir4/file3", 0, writedata);
    assert(!status);

    status = fs_readblock("user1", "/dir4/file3", 0, readdata);
    assert(!status);
    // ok now
    status = fs_delete("user1", "/dir4/file2");
    assert(!status);

    status = fs_create("user1", "/dir4/file3", 'f');
    assert(!status);

}
