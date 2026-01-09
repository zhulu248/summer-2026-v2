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

    // start of testing

    status = fs_create("user1", "/dir", 'd');
    assert(!status);

    status = fs_create("user1", "/dir1", 'd');
    assert(!status);

    status = fs_create("user1", "/dir2", 'd');
    assert(!status);

    status = fs_create("user1", "/file", 'f');
    assert(!status);

    status = fs_create("user1", "/file1", 'f');
    assert(!status);

    status = fs_create("user1", "/file2", 'f');
    assert(!status);

    // we want to fill two blocks of /dir with 8 entries

    status = fs_create("user1", "/dir/dir", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/dir1", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/dir2", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/dir3", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/file", 'f');
    assert(!status);

    status = fs_create("user1", "/dir/file1", 'f');
    assert(!status);

    status = fs_create("user1", "/dir/file2", 'f');
    assert(!status);

    status = fs_create("user1", "/dir/file3", 'f');
    assert(!status);
    
    // one block is filled.

    status = fs_create("user1", "/dir/dir4", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/dir5", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/dir6", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/dir7", 'd');
    assert(!status);

    status = fs_create("user1", "/dir/file4", 'f');
    assert(!status);

    status = fs_create("user1", "/dir/file5", 'f');
    assert(!status);

    status = fs_create("user1", "/dir/file6", 'f');
    assert(!status);

    status = fs_create("user1", "/dir/file7", 'f');
    assert(!status);

    // second block is filled.

    // put one thing in /dir1 -> try to delete it first, THEN delete file THEN that directory

    status = fs_create("user1", "/dir1/file", 'f');
    assert(!status);

    // do the same for dir2 but do it now
    status = fs_create("user1", "/dir2/file", 'f');
    assert(!status);


    // test some read/writes

    status = fs_writeblock("user1", "/dir2/file", 0, writedata);
    assert(!status);

    status = fs_readblock("user1", "/dir2/file", 0, readdata);
    assert(!status);

    status = fs_writeblock("user1", "/dir2/file", 0, writedata);
    assert(!status);

    status = fs_writeblock("user1", "/dir2/file", 1, writedata);
    assert(!status);

    // try to create with a different user -> shouldn't work
    status = fs_create("user2", "/dir2/file100", 'f');

    // create a user2 -> one extra thing for root SHOULDN'T WORK. PATHNAMES MUST BE UNIQUE
    status = fs_create("user2", "/dir", 'd');
    //assert(!status);

    status = fs_create("user2", "/dirforuser2", 'd');
    assert(!status);

    // this one isn't supposed to work
    status = fs_delete("user1", "/dir2");

    // these are supposed to work
    status = fs_delete("user1", "/dir2/file");
    assert(!status);

    status = fs_delete("user1", "/dir2");
    assert(!status);

}
