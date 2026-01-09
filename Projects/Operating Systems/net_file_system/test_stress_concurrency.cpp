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
    status = fs_create("user1", "/dir2", 'd');
    assert(!status);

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




    // VARIOUS COMBINATIONS:
    status = fs_create("u ser4", "/dirfor user4", 'd');
    assert(status == -1);

    status = fs_create("", "/dirforuser4", 'd');
    assert(status == -1);

    status = fs_create("user4", "/dirforuser4", 'n');
    assert(status == -1);

    status = fs_create("user4", "/dirforuser4", 'd');
    assert(!status);


    // create. read.
    status = fs_create("user4", "/dirforuser4/dircreateread", 'd');
    assert(!status);

    status = fs_readblock("user4", "/dirforuser4/filecreateread", 0, readdata);
    assert(status == -1);

    // create. write.
    status = fs_create("user4", "/dirforuser4/filecreatewrite", 'f');
    assert(!status);

    status = fs_writeblock("user4", "/dirforuser4/filecreatewrite", 0, writedata);
    assert(!status);

    // create. create.
    status = fs_create("user4", "/dirforuser4/dircreatecreate1", 'd');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/dircreatecreate2", 'd');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/dircreatecreate3", 'd');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/dircreatecreate3/file", 'f');
    assert(!status);


    // create. delete.
    status = fs_create("user4", "/dirtodelete1", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete2", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete3", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete4", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete5", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete6", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete7", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete8", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete9", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete10", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete11", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete12", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete14", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete15", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete16", 'd');
    assert(!status);

    status = fs_create("user4", "/dirtodelete13", 'd');
    assert(!status);

    // the whole block goes

    status = fs_delete("user4", "/dirtodelete1");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete2");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete3");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete4");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete5");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete6");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete7");
    assert(!status);

    status = fs_delete("user4", "/dirtodelete8");
    assert(!status);




    // read. create.
    status = fs_readblock("user4", "/dirforuser4/filecreateread", 0, readdata);
    assert(status == -1);

    status = fs_create("user4", "/dirforuser4/filecreateread2", 'f');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/filecreateread", 'f');
    assert(!status);

    // read. read.
    status = fs_writeblock("user4", "/dirforuser4/filecreateread", 0, writedata);
    assert(!status);

    status = fs_writeblock("user4", "/dirforuser4/filecreateread2", 0, writedata);
    assert(!status);

    status = fs_readblock("user4", "/dirforuser4/filecreateread", 0, readdata);
    assert(!status);

    status = fs_readblock("user4", "/dirforuser4/filecreateread2", 0, readdata);
    assert(!status);


    // read. write.
    status = fs_readblock("user4", "/dirforuser4/filecreateread", 0, readdata);
    assert(!status);

    status = fs_writeblock("user4", "/dirforuser4/filecreateread2", 0, writedata);
    assert(!status);


    // read. delete.
    status = fs_readblock("user4", "/dirforuser4/filecreateread", 0, readdata);
    assert(!status);

    status = fs_delete("user4", "/dirforuser4/filecreateread2");
    assert(!status);


    status = fs_create("user4", "/dirforuser4/filewritecreate", 'f');
    assert(!status);
    
    // write. create.
    status = fs_writeblock("user4", "/dirforuser4/filewritecreate", 0, writedata);
    assert(!status);

    status = fs_create("user4", "/dirforuser4/filewritecreate2", 'f');
    assert(!status);

    // write. read.
    status = fs_writeblock("user4", "/dirforuser4/filewritecreate2", 0, writedata);
    assert(!status);

    status = fs_writeblock("user4", "/dirforuser4/filewritecreate", 0, writedata);
    assert(!status);

    status = fs_readblock("user4", "/dirforuser4/filewritecreate", 0, readdata);
    assert(!status);

    status = fs_readblock("user4", "/dirforuser4/filewritecreate2", 0, readdata);
    assert(!status);


    // write. write.
    status = fs_writeblock("user4", "/dirforuser4/filewritecreate", 0, writedata);
    assert(!status);

    status = fs_writeblock("user4", "/dirforuser4/filewritecreate2", 0, writedata);
    assert(!status);


    // write. delete.
    status = fs_writeblock("user4", "/dirforuser4/filewritecreate", 0, writedata);
    assert(!status);

    status = fs_delete("user4", "/dirforuser4/filewritecreate2");
    assert(!status);


    status = fs_create("user4", "/dirforuser4/todelete1", 'f');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/todelete2", 'd');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/todelete3", 'f');
    assert(!status);

    status = fs_create("user4", "/dirforuser4/todelete4", 'd');
    assert(!status);

    
    // delete. write.
    status = fs_delete("user4", "/dirforuser4/todelete2");
    assert(!status);

    status = fs_writeblock("user4", "/dirforuser4/todelete3", 0, writedata);
    assert(!status);

    // delete. read.
    status = fs_delete("user4", "/dirforuser4/todelete1");
    assert(!status);

    status = fs_readblock("user4", "/dirforuser4/todelete3", 0, readdata);
    assert(!status);

    // delete. create.
    status = fs_delete("user4", "/dirforuser4/todelete3");
    assert(!status);

    status = fs_create("user4", "/dirforuser4/todelete5", 'f');
    assert(!status);

    // delete. delete.
    status = fs_delete("user4", "/dirforuser4/todelete4");
    assert(!status);

    status = fs_delete("user4", "/dirforuser4/todelete5");
    assert(!status);



    // just a lot of things

    status = fs_create("user4", "/randomdir", 'd');
    assert(!status);

    status = fs_create("user4", "/randomfile1", 'f');
    assert(!status);

    status = fs_writeblock("user4", "/randomfile1", 0, writedata);
    assert(!status);

    status = fs_readblock("user4", "/randomfile1", 0, readdata);
    assert(!status);

    status = fs_create("user4", "/randomdir2", 'd');
    assert(!status);

    fs_delete("user4", "/randomfile1");
    assert(!status);

    status = fs_create("user4", "/randomfile1", 'f');
    assert(!status);

    status = fs_writeblock("user4", "/randomfile1", 0, writedata);
    assert(!status);

    status = fs_create("user4", "/randomdir/randomdir", 'd');
    assert(!status);

    status = fs_readblock("user4", "/randomfile1", 0, readdata);
    assert(!status);

    status = fs_create("user4", "/randomdir/randomfile1", 'f');
    assert(!status);

    status = fs_writeblock("user4", "/randomdir/randomfile1", 0, writedata);
    assert(!status);

    status = fs_readblock("user4", "/randomdir/randomfile1", 0, readdata);
    assert(!status);

    status = fs_create("user4", "/randomdir2/randomdir2", 'd');
    assert(!status);

    status = fs_delete("user4", "/randomdir/randomfile1");
    assert(!status);


    status = fs_create("user4", "/randomdir/randomdir/randomdir", 'd');
    assert(!status);

    status = fs_create("user4", "/randomdir/randomdir/randomfile", 'f');
    assert(!status);

    status = fs_create("user4", "/randomdir/randomdir/randomdir/randomdir", 'd');
    assert(!status);

    status = fs_writeblock("user4", "/randomdir/randomdir/randomfile", 0, writedata);
    assert(!status);

    status = fs_create("user4", "/randomdir/randomdir/randomdir/randomdir/randomdir", 'd');
    assert(!status);

    status = fs_writeblock("user4", "/randomdir/randomdir/randomfile", 0, readdata);
    assert(!status);

    status = fs_delete("user4", "/randomdir/randomdir/randomfile");
    assert(!status);

    status = fs_delete("user4", "/randomdir/randomdir/randomdir/randomdir/randomdir");
    assert(!status);

}
