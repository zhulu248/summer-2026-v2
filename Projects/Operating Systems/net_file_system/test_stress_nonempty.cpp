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

    status = fs_writeblock("user1", "/dir1/file", 0, writedata);
    assert(!status);

    status = fs_readblock("user1", "/dir1/file", 0, readdata);
    assert(!status);

    status = fs_writeblock("user1", "/dir1/file", 0, writedata);
    assert(!status);

    status = fs_writeblock("user1", "/dir1/file", 1, writedata);
    assert(!status);

    // should NOT work
    status = fs_writeblock("user1", "/dir1/file", 3, writedata);

    status = fs_writeblock("user1", "/dir1/file", 2, writedata);
    assert(!status);



    // should NOT work
    status = fs_delete("user1", "/dir1");

    // should work
    status = fs_delete("user1", "/dir1/file");
    assert(!status);

    status = fs_delete("user1", "/dir1");
    assert(!status);


    // try to create with a different user -> shouldn't work
    status = fs_create("user2", "/dir2/file100", 'f');

    // delete user 2 -> should now have exactly two blocks
    status = fs_delete("user2", "/dirforuser2");
    assert(!status);

    // create in the root

    status = fs_create("user3", "/dirforuser3", 'd');
    assert(!status);

    status = fs_create("user3", "/fileforuser3", 'f');
    assert(!status);

    // fill a third block
    status = fs_create("user3", "/dirforuser3/dir", 'd');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/dir1", 'd');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/dir2", 'd');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/dir3", 'd');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/file", 'f');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/file1", 'f');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/file2", 'f');
    assert(!status);

    status = fs_create("user3", "/dirforuser3/file3", 'f');
    assert(!status);

    // delete from a prev block
    status = fs_delete("user1", "/dir/file5");
    assert(!status);

    // add a new entry
    status = fs_create("user3", "/dirforuser3/dir4", 'd');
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

    // create a user2 -> one extra thing for root -> should NOT work.
    status = fs_create("user2", "/dir", 'd');

    // this one isn't supposed to work
    status = fs_delete("user1", "/dir2");

    // these are supposed to work
    status = fs_delete("user1", "/dir2/file");
    assert(!status);

    status = fs_delete("user1", "/dir2");
    assert(!status);



}
