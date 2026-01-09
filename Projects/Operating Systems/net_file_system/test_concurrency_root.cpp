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

    status = fs_create("user1", "/dir", 'd');
    assert(!status);


    status = fs_create("user1", "/dir/file", 'f');
    assert(!status);

    //at same time change root 2 threads
    status = fs_create("user2", "/file2", 'f');
    assert(!status);

    status = fs_create("user3", "/file3", 'f');
    assert(!status);
    // read write

    status = fs_writeblock("user1", "/dir/file", 0, writedata);
    assert(!status);

    status = fs_readblock("user1", "/dir/file", 0, readdata);
    assert(!status);

    status = fs_delete("user1", "/dir/file");
    assert(!status);

    // create, delete parent, write

    status = fs_create("user3", "/dir/file3", 'f');
    assert(!status);

    status = fs_delete("user1", "/dir");
    assert(!status);

    status = fs_create("user1", "/dir/file", 'f');
    assert(!status);

    // del del no work

    status = fs_create("user3", "/hi3", 'f');
    assert(!status);

    status = fs_create("user3", "/hi3/yo3", 'f');
    assert(!status);

    status = fs_delete("user3", "/hi3/yo3");
    assert(!status);

    status = fs_delete("user3", "/hi3");
    assert(!status);

    status = fs_create("user3", "/ariana", 'f');
    assert(!status);

    status = fs_create("user3", "/dua", 'f');
    assert(!status);
   
    status = fs_writeblock("user3", "/ariana", 0, writedata);
    assert(!status);

    status = fs_writeblock("user3", "/ariana", 1, writedata); // bad
    assert(!status);

    status = fs_readblock("user3", "/ariana", 2, readdata);
    assert(!status);

    status = fs_readblock("user3", "/ariana", 2, readdata); //ok but not while WRITINGGG
    assert(!status);

    status = fs_writeblock("user3", "/ariana", 1, writedata);
    assert(!status);

    status = fs_writeblock("user1", "/ariana", 1, writedata); //BAD USER INCORRECT GUY
    assert(!status);

    status = fs_readblock("evilppl", "/ariana", 1, readdata); //BAD USER INCORRECT GUY
    assert(!status);

    status = fs_readblock("user1", "/dir/file", 0, readdata);
    assert(!status);
    
    status = fs_create("user3", "/ariana", 'f'); //create same file
    assert(!status);

    status = fs_create("user3", "/ariana", 'd'); //create dir with same name
    assert(!status);

    status = fs_delete("user4", "/onedirection"); //non existent delete
    assert(!status);

    
}
