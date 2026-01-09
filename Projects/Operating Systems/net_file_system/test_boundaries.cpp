#include <iostream>
#include <cstdlib>
#include <cassert>
#include <string>
#include "fs_client.h"

int main(int argc, char* argv[])
{
    char* server;
    int server_port;

    const char* writedata = "We hold these truths to be self-evident, that all men are created equal, that they are endowed by their Creator with certain unalienable Rights, that among these are Life, Liberty and the pursuit of Happiness. -- That to secure these rights, Governments are instituted among Men, deriving their just powers from the consent of the governed, -- That whenever any Form of Government becomes destructive of these ends, it is the Right of the People to alter or to abolish it, and to institute new Government, laying its foundation on such principles and organizing its powers in such form, as to them shall seem most likely to effect their Safety and Happiness.";

    char buffer[512]; 

    // Optional: initialize the memory (e.g., to all zeros)
    // This ensures all 512 bytes have a defined value.
    memset(buffer, 0, sizeof(buffer)); //
    
    const char* writedata512 = buffer;


    char buf[520]; 

    // Optional: initialize the memory (e.g., to all zeros)
    // This ensures all 512 bytes have a defined value.
    memset(buf, 1, sizeof(buf)); //

    const char* writedata520 = buf;
    char readdata[FS_BLOCKSIZE];
    int status;

    if (argc != 3) {
        std::cout << "error: usage: " << argv[0] << " <server> <serverPort>\n";
        exit(1);
    }
    server = argv[1];
    server_port = atoi(argv[2]);

    fs_clientinit(server, server_port);

    /*
    * Maximum length of a user name, not including the null terminator
    static constexpr unsigned int FS_MAXUSERNAME = 10;
    */

    
    status = fs_create("aaaaaaaaaa", "/dir", 'd'); //10 letters
    assert(!status);

    status = fs_create("uu", "/dir/file", 'f'); //<10
    assert(!status);

    status = fs_create("aaaaaaaaaaaa", "/dir/file2", 'f'); //>10 letters
    assert(!status);


    /*
    * Maximum length of a file or directory name, not including the null terminator
    static constexpr unsigned int FS_MAXFILENAME = 59;
    */


    status = fs_create("user", "/dir/"+ ('x' * 59), 'f'); 
    assert(!status);

    status = fs_create("user",  "/dir/"+ ('y' * 70), 'f'); //bad
    assert(!status);

    status = fs_create("user",  "/dir/"+ ('z' * 4), 'f'); 
    assert(!status);


    /*
    * Maximum length of a full pathname, not including the null terminator
    static constexpr unsigned int FS_MAXPATHNAME = 128;
    */

    status = fs_create("user", "/"+('p' * 127), 'd');
    assert(!status);

    status = fs_create("user", "/"+('q' * 132), 'd'); 
    assert(!status);

    status = fs_writeblock("uu", "/dir/file", 0, writedata); // error
    assert(!status);

    status = fs_readblock("user1", "/dir/file", 0, readdata);
    assert(!status);
    status = fs_writeblock("aaaaaaaaaaa", "/dir/file", 0, writedata); //error
    assert(!status);

    status = fs_delete("user1", "/dir/file");
    assert(!status);

    status = fs_delete("user1", "/dir");
    assert(!status);


    /*
    * Size of a disk block (in bytes)
     static constexpr unsigned int FS_BLOCKSIZE = 512;
    */
   

    /*
    * Maximum # of data blocks in a file or directory.  Computed so that
    * an inode is exactly 1 block.
    * static constexpr unsigned int FS_MAXFILEBLOCKS = 124;


    static constexpr unsigned int FS_DISKSIZE = 4096; //already tested by eva
    */
    

    status = fs_create("user1", "/newdir", 'd');
    assert(!status);

    
    status = fs_create("user1", "/newdir/dir124", 'd');
    assert(!status);

    status = fs_writeblock("user1", "/newdir/dir124", 0, writedata);
    assert(!status);

    status = fs_readblock("user1", "/newdir/dir124", 0, readdata);
    assert(!status);

    for (int i=0;i<123;++i){//1 block already there
        status = fs_create("user1", "/newdir/file"+char(i), 'f');
        assert(!status);
    }

    status = fs_writeblock("user1", "/newdir/file44", 0, writedata);
    assert(!status);
    //file 512 blocksize
    
    status = fs_writeblock("user1", "/newdir/file3", 0, writedata512);
    assert(!status);

     status = fs_writeblock("user1", "/newdir/file31", 0, writedata520);//bad
    assert(!status);

    status = fs_readblock("user1", "/newdir/file67", 0, readdata);
    assert(!status);



    status = fs_create("user1", "/newdir/dir125", 'd'); //bad block is overfull
    assert(!status);



    status = fs_delete("user1", "/dir/file");
    assert(!status);

    status = fs_delete("user1", "/dir");
    assert(!status);

}
