// Code for file server
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string>
#include <iostream>
#include <set>
#include <map>
#include <queue>
#include <numeric>
#include <utility>
#include "fs_param.h"
#include "fs_server.h"

// FOR TESTING, remove when not needed anymore:
//#include <iostream>
//#include <iomanip>

// The unused disk blocks (never should have 0)
std::set<int> free_blocks;

// Map from inode disk block -> weak ptr to boost::shared_mutex
std::map<int, std::weak_ptr<boost::shared_mutex>> disk_locks;

// A shared mutex for the 0 block (home inode) to prevent deadlocks
boost::shared_mutex zero_lock;

// Normal locks for protecting the in-memory data structures
boost::mutex free_blocks_lock;
boost::mutex disk_locks_lock;


// For this function no need to hold locks because main is the only one modifying anything
void get_free_blocks(std::set<int> &free_blocks){

    // Set containing every used block
    std::set<int> used_blocks;

    // Traverse queue
    std::queue<int> search;

    used_blocks.insert(0);
    search.push(0);

    while(!search.empty()){

        // Get the first inode block
        int current_block = search.front();
        search.pop();

        // Add it to the map (if not 0)
        if(current_block != 0){
            disk_locks.try_emplace(current_block);
        }

        // Read disk at block zero (there will always be the root inode no matter what)
        char block_info[FS_BLOCKSIZE];
        disk_readblock(current_block, block_info);
        fs_inode* inode = reinterpret_cast<fs_inode*>(block_info);

        // if there are blocks in this inode, add them to the queue
        if(inode->size != 0){

            if(inode->type == 'f'){

                // if a file, add all the used blocks to the used_blocks set

                for(int block = 0; block < int(inode->size); ++block){

                    // don't need to add to search 
                    // since only directories can contain blocks
                    // that are capable of being searched
                    used_blocks.insert(inode->blocks[block]);

                }

            }
            else{ 

                // for each block
                for(int block = 0; block < int(inode->size); ++block){

                    // Add the direntry array block to used blocks
                    used_blocks.insert(inode->blocks[block]);

                    // read in from memory the direntries in that block
                    fs_direntry entries[FS_DIRENTRIES];
                    disk_readblock(inode->blocks[block], entries);



                    // for each dir entry, if inode_block is not 0, 
                    // add to used_blocks and search queue
                    for(auto &entry : entries){

                        if(entry.inode_block != 0){

                            used_blocks.insert(entry.inode_block);
                            search.push(entry.inode_block);

                        }

                    }

                }

            }


        }

    }

    // the set of free blocks is the set of all blocks set minus the set of used blocks

    // first, make the set of all blocks
    std::vector<int> all_blocks_vec(FS_DISKSIZE);
    std::iota(all_blocks_vec.begin(), all_blocks_vec.end(), 0);

    std::set<int> all_blocks(all_blocks_vec.begin(), all_blocks_vec.end());

    // then, take the set difference and put it into the free_blocks set
    std::set_difference(all_blocks.begin(), all_blocks.end(), 
                        used_blocks.begin(), used_blocks.end(),
                        std::inserter(free_blocks, free_blocks.begin()));

}

// This is independent to each thread, so it does not need locks
bool keep_looping(std::string &buf){

    if(buf.empty()) {return true;}
    if(buf.size() >= (13 + 3 + FS_MAXUSERNAME + FS_MAXPATHNAME + 3 + 1)) {return false;}
    if(buf.back() != '\0') {return true;}
    return false;

}

// for returning message
void return_message(std::string buf, int connect_fd){

    std::string msg = buf;
    size_t msg_sent = 0;

    // Keep looping until the entire msg has been sent
    while(msg.size() - msg_sent > 0){
        int num_sent = send(connect_fd, msg.c_str() + msg_sent, msg.size() - msg_sent, MSG_NOSIGNAL);
        if(num_sent <= 0){
            return;
        }
        msg_sent += num_sent;
    }
}


int traversal(std::string username, std::vector<std::string> filenames, 
                boost::shared_lock<boost::shared_mutex> &m_read, 
                boost::upgrade_lock<boost::shared_mutex> &m_upgradeable,
                std::shared_ptr<boost::shared_mutex> &shared_mtx_ptr,
                char request_type){


    // To make sure mutexes don't get destructed before we want them to
    std::vector<std::shared_ptr<boost::shared_mutex>> traversed;

    // Special Case (filenames is empty) 
    if(filenames.empty()){

        // If the request type is a read, get a shared lock for 0 and swap it with m_read
        if(request_type == 'r'){

            boost::shared_lock<boost::shared_mutex> s2(zero_lock);
            m_read.swap(s2);
            return 0;

        } 
        
        // If request type is not read, get a unique lock for 0 and swap it with m_write
        else {

            boost::upgrade_lock<boost::shared_mutex> s2(zero_lock);
            m_upgradeable.swap(s2);
            return 0;

        }
    }


    // Start with the root inode
    int current_block = 0;

    // Make a shared lock for the home directory
    boost::shared_lock<boost::shared_mutex> s1(zero_lock);

    // For every dir/file in the pathname
    for(size_t i = 0; i < filenames.size(); ++i){

        // The inode for the current dir/file in the path
        fs_inode inode;

        // Were you able to find the next dir/file in the path
        bool match = false;

        // Read into the inode from disk
        disk_readblock(current_block, &inode);

        // If any of the filenames in the path are owned by a different user, end immediately.
        // Otherwise you are reading another user's data and using extra disk IO
        std::string inode_owner(inode.inowner, strnlen(inode.owner, FS_MAXUSERNAME + 1));
        if(!inode_owner.empty() && inode_owner != username){
            return FS_DISKSIZE + 1;
        }

        // If inode type is directory
        if(inode.type == 'd'){

            // Look at each block 
            for(int block = 0; block < int(inode.size); ++block){

                // Look at each direntry for that block
                fs_direntry entries[FS_DIRENTRIES];
                disk_readblock(inode.blocks[block], entries);

                // See if any entries match the current name
                for(auto &entry : entries){
                    
                    std::string entry_name(entry.name, strnlen(entry.name, FS_MAXFILENAME + 1));
                    std::string filename = filenames[i];
                    size_t null_pos = filename.find('\0');
                    if (null_pos != std::string::npos) filename.erase(null_pos);

                    if((entry.inode_block != 0) && (entry_name == filename)){
                        current_block = entry.inode_block;
                        match = true;
                    }

                }

                // If you have found a match for the next file/dir stop looping though direntry array
                if(match == true){
                    break;
                }
            }
        }

        // If the match was not found return the error output
        // Otherwise get the lock for the next inode you are traversing and switch the scopes
        if(!match){

            return FS_DISKSIZE + 1;

        } else {

            // You are not at the target file/dir
            // Just get the reader lock (s2) and do a scope swap with s1
            if(i < filenames.size() - 1){

                // ptr to a shared mutex
                boost::shared_mutex* mtx_ptr = nullptr;

                // shared ptr to the shared mutex
                std::shared_ptr<boost::shared_mutex> shared_mtx_ptr_replacement = nullptr; 

                // This guards only the map lookup (map lock dropped before waiting for inode)
                {

                    // RAII Lock for the map
                    boost::unique_lock<boost::mutex> lock(disk_locks_lock);

                    // Not already in the map
                    if(disk_locks.find(current_block) == disk_locks.end()){

                        // Create a shared_ptr to a mutex
                        shared_mtx_ptr_replacement = std::make_shared<boost::shared_mutex>();

                        // Get the shared_mutex ptr from that
                        mtx_ptr = shared_mtx_ptr_replacement.get();

                        // Create a weak_ptr to put in the map
                        std::weak_ptr<boost::shared_mutex> weak_mtx_ptr = shared_mtx_ptr_replacement;

                        // Create the key value pair in the map
                        disk_locks.try_emplace(current_block, weak_mtx_ptr);                        

                    }

                    // Has been in the map
                    // Is true if the shared reference count is 0 
                    // (if there is not currently a lock for current_block)
                    else if(disk_locks[current_block].expired()){

                        // Create a shared_ptr to a mutex
                        shared_mtx_ptr_replacement = std::make_shared<boost::shared_mutex>();

                        // Get the shared_mutex ptr from that
                        mtx_ptr = shared_mtx_ptr_replacement.get();

                        // Create a weak_ptr to put in the map
                        std::weak_ptr<boost::shared_mutex> weak_mtx_ptr = shared_mtx_ptr_replacement;

                        // Replace the destroyed mutex in the map
                        disk_locks[current_block] = weak_mtx_ptr;

                    }

                    // Already in the map
                    else{

                        // Promote the weak ptr in the map to a shared ptr
                        shared_mtx_ptr_replacement = disk_locks[current_block].lock();

                        // Get the shared_mutex ptr from that
                        mtx_ptr = shared_mtx_ptr_replacement.get();
                        
                    }

                }

                // Lock the next inode on the path
                boost::shared_lock<boost::shared_mutex> s2(*mtx_ptr);
                s1.swap(s2);

                traversed.push_back(shared_mtx_ptr_replacement);

            }

            // You are at the target file/dir
            // If the request type is read get the reader lock for current and swap scope with m_read
            // If the request type is not read get the writer lock for current and swap scope with m_write
            if(i >= filenames.size() - 1){


                // Cannot hold disk_locks_lock while waiting to get an inode lock
                // This causes a deadlock

                // ptr to a shared mutex
                boost::shared_mutex* mtx_ptr = nullptr;

                // shared ptr to the shared mutex
                std::shared_ptr<boost::shared_mutex> shared_mtx_ptr_replacement = nullptr; 

                // This guards only the map lookup (map lock dropped before waiting for inode)
                {

                    // RAII Lock for the map
                    boost::unique_lock<boost::mutex> lock(disk_locks_lock);

                    // Not already in the map
                    if(disk_locks.find(current_block) == disk_locks.end()){

                        // Create a shared_ptr to a mutex
                        shared_mtx_ptr_replacement = std::make_shared<boost::shared_mutex>();

                        // Get the shared_mutex ptr from that
                        mtx_ptr = shared_mtx_ptr_replacement.get();

                        // Create a weak_ptr to put in the map
                        std::weak_ptr<boost::shared_mutex> weak_mtx_ptr = shared_mtx_ptr_replacement;

                        // Create the key value pair in the map
                        disk_locks.try_emplace(current_block, weak_mtx_ptr);                        

                    }

                    // Has been in the map
                    // Is true if the shared reference count is 0 
                    // (if there is not currently a lock for current_block)
                    else if(disk_locks[current_block].expired()){

                        // Create a shared_ptr to a mutex
                        shared_mtx_ptr_replacement = std::make_shared<boost::shared_mutex>();

                        // Get the shared_mutex ptr from that
                        mtx_ptr = shared_mtx_ptr_replacement.get();

                        // Create a weak_ptr to put in the map
                        std::weak_ptr<boost::shared_mutex> weak_mtx_ptr = shared_mtx_ptr_replacement;

                        // Replace the destroyed mutex in the map
                        disk_locks[current_block] = weak_mtx_ptr;

                    }

                    // Already in the map
                    else{

                        // Promote the weak ptr in the map to a shared ptr
                        shared_mtx_ptr_replacement = disk_locks[current_block].lock();

                        // Get the shared_mutex ptr from that
                        mtx_ptr = shared_mtx_ptr_replacement.get();
                        
                    }

                }

                if(request_type == 'r'){

                    boost::shared_lock<boost::shared_mutex> s2(*mtx_ptr);
                    m_read.swap(s2);
                    traversed.push_back(shared_mtx_ptr_replacement);
                    shared_mtx_ptr = shared_mtx_ptr_replacement;

                } else {

                    boost::upgrade_lock<boost::shared_mutex> s2(*mtx_ptr);
                    m_upgradeable.swap(s2);
                    traversed.push_back(shared_mtx_ptr_replacement);
                    shared_mtx_ptr = shared_mtx_ptr_replacement;

                }
            }
        }
    }

    return current_block;

}

// for FS_READ
bool fs_read(int connect_fd, std::istringstream &iss, std::string &buf, 
            std::string &command, std::string &username, 
            std::string &pathname, std::vector<std::string> &filenames){

    // Read in the block number and check if the request is formatted correctly
    std::string block_string;
    iss >> block_string;

    if(!block_string.empty() && block_string.back() == '\0') block_string.pop_back();
    std::string hdr = buf;
    if(!hdr.empty() && hdr.back() == '\0') hdr.pop_back();
    std::string reconstruction = command + ' ' + username + ' ' + pathname + ' ' + block_string;
    if(reconstruction != hdr){
        return false;
    }

    // Check if block string is empty
    if(block_string.empty()){
        return false;
    }

    // Check that buf does not exceed max size for FS_READBLOCK command
    // (command chars, space chars, max username chars, max pathname chars, max block chars)
    if(buf.size() > 12 + 3 + FS_MAXUSERNAME + FS_MAXPATHNAME + 3 + 1){
        return false;
    }

    // Make sure each char in block_string is a digit
    for(size_t i = 0; i < block_string.size(); ++i){
        if(!isdigit(block_string[i]) && block_string[i] != '\0'){
            return false;
        }
    }

    // Check for leading zeroes in block string
    if((block_string.size() > 1) && (block_string[0] == '0') && (block_string[1] != '\0')){
        return false;
    }

    // This is the block (wrt to the file: block 0 is the first block of the file)
    int block = stoi(block_string);

    // Checks block is valid
    if(static_cast<const unsigned int>(block) >= FS_MAXFILEBLOCKS || block < 0){
        return false;
    }

    // Ensures the mutex has a shared_ptr when traversal returns
    std::shared_ptr<boost::shared_mutex> shared_mtx_ptr;

    // Create a RAII shared lock (this will lock the file you want to read)
    boost::shared_lock<boost::shared_mutex> reader_lock;

    // Create a RAII upgradeable lock (you don't actually need this but you need to pass it into traversal)
    boost::upgrade_lock<boost::shared_mutex> upgradeable_lock;

    // Call traversal (this should lock the file you want to read if it successfully returns)
    int block_from_traversal = traversal(username, filenames, reader_lock, upgradeable_lock, shared_mtx_ptr, 'r');

    // This is for error handling: if the file does not exist
    if(block_from_traversal == (FS_DISKSIZE + 1)){
        return false;
    }

    // Get the inode for the file being read
    fs_inode inode;
    disk_readblock(block_from_traversal, &inode);

    // Special Case Error Handling
    if(filenames.size() == 1){
        std::string inode_owner(inode.owner, strnlen(inode.owner, FS_MAXUSERNAME + 1));
        if((block_from_traversal != 0) && (inode_owner != username)){
            return false;
        }
    }

    // Make sure the inode is for a file
    if(inode.type != 'f'){
        return false;
    }

    // Check that block is valid
    if(block >= int(inode.size) || block < 0){
        return false;
    }

    // Data to be returned
    char data[FS_BLOCKSIZE];

    // Read the file block into data
    disk_readblock(inode.blocks[block], data);

    // Combine buf with data
    buf.append(data, FS_BLOCKSIZE);

    return true;
}

// for FS_WRITE 
bool fs_write(int connect_fd, std::istringstream &iss, std::string &buf, 
                std::string &command, std::string &username, 
                std::string &pathname, std::vector<std::string> &filenames){


    // Read in the block number and check if the request is formatted correctly
    std::string block_string;
    iss >> block_string;

    if(!block_string.empty() && block_string.back() == '\0') block_string.pop_back();
    std::string hdr = buf;
    if(!hdr.empty() && hdr.back() == '\0') hdr.pop_back();
    std::string reconstruction = command + ' ' + username + ' ' + pathname + ' ' + block_string;
    if(reconstruction != hdr){
        return false;
    }

    // Check if block string is empty
    if(block_string.empty()){
        return false;
    }

    // Check that buf does not exceed max size for FS_READBLOCK command
    // (command chars, space chars, max username chars, max pathname chars, max block chars)
    if(buf.size() > 13 + 3 + FS_MAXUSERNAME + FS_MAXPATHNAME + 3 + 1){
        return false;
    }

    // Make sure each char in block_string is a digit
    for(size_t i = 0; i < block_string.size(); ++i){
        if(!isdigit(block_string[i]) && block_string[i] != '\0'){
            return false;
        }
    }

    // Check for leading zeroes in block string
    if((block_string.size() > 1) && (block_string[0] == '0') && (block_string[1] != '\0')){
        return false;
    }

    // This is the block (with respect to the file: block 0 is the first block of the file)
    int block = stoi(block_string);

    // Checks block is valid
    if(static_cast<const unsigned int>(block) >= FS_MAXFILEBLOCKS || block < 0){
        return false;
    }

    // Receive the data you want to write to file
    std::string data;
    data.resize(FS_BLOCKSIZE, ' ');
    size_t data_rec = 0;

    // Keep looping until the entire msg has been received
    while(data.size() - data_rec > 0){
        int bytes_rec = recv(connect_fd, data.data() + data_rec, data.size() - data_rec, 0);
        if(bytes_rec <= 0){
            return false;
        }
        data_rec += bytes_rec;
    }

    // Ensures the mutex has a shared_ptr when traversal returns
    std::shared_ptr<boost::shared_mutex> shared_mtx_ptr;

    // Create a RAII shared lock (you don't actually need this but you need to pass it into traversal)
    boost::shared_lock<boost::shared_mutex> reader_lock;

    // Create a RAII unique lock (this will upgradeable lock the file you want to write)
    boost::upgrade_lock<boost::shared_mutex> upgradeable_lock;

    // Call traversal (this should upgradeable lock the file you want to write if it successfully returns)
    int block_from_traversal = traversal(username, filenames, reader_lock, upgradeable_lock, shared_mtx_ptr, 'w');

    // This is for error handling: if the file does not exist
    if(block_from_traversal == (FS_DISKSIZE + 1)){
        return false;
    }


    // Get the inode for the file being written to
    fs_inode inode;
    disk_readblock(block_from_traversal, &inode);

    // Special Case Error Handling
    if(filenames.size() == 1){
        std::string inode_owner(inode.owner, strnlen(inode.owner, FS_MAXUSERNAME + 1));
        if((block_from_traversal != 0) && (inode_owner != username)){
            return false;
        }
    } 

    // Check if the block already exists or is one greater than the last existing block
    if(block > int(inode.size)){
        return false;
    }

    // Check that inode is for a file
    if(inode.type != 'f'){
        return false;
    }

    // The block is already in the file
    if(block < int(inode.size)){

        // Ugrade to writer_lock
        boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock(upgradeable_lock);

        disk_writeblock(inode.blocks[block], data.c_str());

    } 

    // The block is a new block immediately after the end of the file
    else if(block == int(inode.size)){

        // This is the disk block being added to the end of the file
        int new_file_block;

        // Checks if there is space on file 
        if(inode.size == FS_MAXFILEBLOCKS){
            return false;
        }


        {

            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Check if there is any free space on disk
            if(free_blocks.size() == 0){
                return false;
            }

            // Get the first available free block
            new_file_block = *free_blocks.begin();

            // Remove the first free block
            free_blocks.erase(new_file_block);

        }

        // Write to the newly added block at the end of the file
        disk_writeblock(new_file_block, data.c_str());

        // Update the file by adding the newly written block and increment inode.size
        inode.blocks[inode.size] = new_file_block;
        inode.size++;

        // Ugrade to writer_lock
        boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock(upgradeable_lock);

        disk_writeblock(block_from_traversal, &inode);

    }

    // Not a valid request
    else{ 

        return false;

    }

    return true;

}

// for FS_CREATE
bool fs_create(std::istringstream &iss, std::string &buf,
                std::string &command, std::string &username,
                std::string &pathname, std::vector<std::string> &filenames){

    // Read in the type and check if the request is formatted correctly
    char type;
    iss >> type;

    std::string hdr = buf;
    if(!hdr.empty() && hdr.back() == '\0') hdr.pop_back();
    std::string reconstruction = command + ' ' + username + ' ' + pathname + ' ' + type;
    if(reconstruction != hdr){
        return false;
    }


    // Check if type is 'f' or 'd'. 
    if(type != 'f' && type != 'd'){
        return false;
    }

    // Check that buf does not exceed max size for FS_READBLOCK command
    // (command chars, space chars, max username chars, max pathname chars, type char)
    if(buf.size() > 9 + 3 + FS_MAXUSERNAME + FS_MAXPATHNAME + 1 + 1){
        return false;
    }

    // Get the inode of the directory the new file/dir will be inserted in
    std::vector<std::string> filenames_without_new(filenames.begin(), filenames.end() - 1);

    // Ensures the mutex has a shared_ptr when traversal returns
    std::shared_ptr<boost::shared_mutex> shared_mtx_ptr;

    // Create a RAII shared lock (you don't actually need this but you need to pass it into traversal)
    boost::shared_lock<boost::shared_mutex> reader_lock;

    // Create a RAII upgradeable lock (this will unique lock the parent directory)
    boost::upgrade_lock<boost::shared_mutex> upgradeable_lock;

    // Call traversal (this should writer lock the file you want to write if it successfully returns)
    int block_from_traversal = traversal(username, filenames_without_new, reader_lock, upgradeable_lock, shared_mtx_ptr, 'c');

    // Check if traversal was successful
    if(block_from_traversal == (FS_DISKSIZE + 1)){
        return false;
    }
    
    // Read the parent inode from disk
    fs_inode inode;
    disk_readblock(block_from_traversal, &inode);

    // Check that the parent is a directory
    if(inode.type != 'd'){
        return false;
    }

    // Special Case Error Handling
    if(filenames_without_new.size() == 1){
        std::string inode_owner(inode.owner, strnlen(inode.owner, FS_MAXUSERNAME + 1));
        if((block_from_traversal != 0) && (inode_owner != username)){
            return false;
        }
    }

    // This is the disk block containing the unused direntry that will be written to
    int block_to_update = -1;

    // This is the array of direntry (from block_to_update) that will be updated
    fs_direntry entries_to_update[FS_DIRENTRIES];

    // This is the entry in entries_to_update that will be updated
    int entry_to_update;

    // Look at each block in the parent directory
    for(int block = 0; block < int(inode.size); ++block){

        // Look at each direntry for that block
        fs_direntry entries[FS_DIRENTRIES];
        disk_readblock(inode.blocks[block], entries);

        // See if any entries match the current name
        for(int entry = 0; entry < int(FS_DIRENTRIES); ++entry){

            // Get the first available unused direntry in the parent directory
            if((entries[entry].inode_block == 0) && (block_to_update == -1)){
                block_to_update = block;
                memcpy(entries_to_update, entries, sizeof(entries));
                entry_to_update = entry;
            }

            // If the file/dir already exists in parent directory immediately return false
            std::string entry_name(entries[entry].name, strnlen(entries[entry].name, FS_MAXFILENAME + 1));
            std::string filename = filenames.back();
            size_t null_pos = filename.find('\0');
            if (null_pos != std::string::npos) filename.erase(null_pos);
            if((entries[entry].inode_block != 0) && (entry_name == filename)){
                return false;
            }
        }
    }
    

    // Checks if there is no opening and the size is the max
    if(block_to_update == -1 && inode.size == FS_MAXFILEBLOCKS){
        return false;
    }

    // There is a block we can add the new direntry into
    if(block_to_update != -1){ 

        // This is the block location for the inode of file/dir we want to create
        int new_block_location;

        {
            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Should have at least one free block available
            if(free_blocks.size() < 1){
                return false;
            }

            // Get the first available free disk block
            new_block_location = *free_blocks.begin();
            free_blocks.erase(new_block_location);

        }

        // Create the new inode that will be written to disk
        fs_inode new_inode;
        new_inode.size = 0;
        new_inode.type = type;
        std::strcpy(new_inode.owner, username.c_str());
        for(int i = 0; i < int(FS_MAXFILEBLOCKS); i++){new_inode.blocks[i] = 0;}

        // Write the inode for the newly created file/directory to disk
        disk_writeblock(new_block_location, &new_inode);

        // Fill the unused direntry with the direntry for the newly created file/dir
        std::strcpy(entries_to_update[entry_to_update].name, filenames[filenames.size() - 1].c_str());
        entries_to_update[entry_to_update].inode_block = new_block_location;

        // Ugrade to writer_lock
        boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock(upgradeable_lock);

        // write the updated information to memory
        disk_writeblock(inode.blocks[block_to_update], entries_to_update);

    }

    // There is no block in inode that has an unused direntry so you need to add a new block to inode.blocks[]
    else{ 

        // This is the block location for the inode of file/dir we want to create
        int new_block_location;

        // This is the block location for the new direntry block we want to add to the parent
        int new_block_for_direntries;


        {
            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Should have at least two free blocks available
            if(free_blocks.size() < 2){
                return false;
            }

            // Get disk block for new_block_location 
            new_block_location = *free_blocks.begin();
            free_blocks.erase(new_block_location);

            // Get disk block for new_block_for_direntries
            new_block_for_direntries = *free_blocks.begin();
            free_blocks.erase(new_block_for_direntries);

        }

        // Update the parent inode
        inode.blocks[inode.size] = new_block_for_direntries;
        inode.size++;

        // direntry inode blocks for this block should all be 0 since it's coming from free blocks
        fs_direntry entries[FS_DIRENTRIES];

        // This is making a copy of entry it is not changing the entries
        // I also made the entry.name empty for safety
        for(auto &entry : entries){
            entry.name[0] = '\0';
            entry.inode_block = 0;
        }

        // make the first entry the new inode
        std::strcpy(entries[0].name, filenames[filenames.size() - 1].c_str());
        entries[0].inode_block = new_block_location;

        // Create the new inode that will be written to disk
        fs_inode new_inode;
        new_inode.size = 0;
        new_inode.type = type;
        std::strcpy(new_inode.owner, username.c_str());
        for(int i = 0; i < int(FS_MAXFILEBLOCKS); i++){new_inode.blocks[i] = 0;}

        // Write the new inode into a disk block
        disk_writeblock(new_block_location, &new_inode);

        // Write the new direntry block into a disk block
        disk_writeblock(new_block_for_direntries, entries);

        // Ugrade to writer_lock
        boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock(upgradeable_lock);

        // Write the updated version of inode to the disk
        disk_writeblock(block_from_traversal, &inode);

    }

    return true;

}

// for FS_DELETE
bool fs_delete(std::string &buf, std::string &command, 
                std::string &username, std::string &pathname,
                std::vector<std::string> &filenames){

    // Check that the user is not trying to delete the home directory
    if(filenames.empty()){
        return false;
    }

    // Check if the request was properly formatted
    std::string hdr = buf;
    if(!hdr.empty() && hdr.back() == '\0') hdr.pop_back();
    std::string reconstruction = command + ' ' + username + ' ' + pathname;
    if(reconstruction != hdr){
        return false;
    }

    // Check that buf does not exceed max size for FS_READBLOCK command
    // (command chars, space chars, max username chars, max pathname chars)
    if(buf.size() > 9 + 2 + FS_MAXUSERNAME + FS_MAXPATHNAME + 1){
        return false;
    }

    // Get the parent inode for the to-be-deleted file/directory
    std::vector<std::string> filenames_without_old(filenames.begin(), filenames.end() - 1);

    // Ensures the mutex has a shared_ptr when traversal returns
    std::shared_ptr<boost::shared_mutex> shared_mtx_ptr;

    // Create a RAII shared lock (you don't actually need this but you need to pass it into traversal)
    boost::shared_lock<boost::shared_mutex> reader_lock;

    // Create a RAII upgradeable lock (this will unique lock the parent directory)
    boost::upgrade_lock<boost::shared_mutex> upgradeable_lock;

    // Call traversal (this should writer lock the file you want to write if it successfully returns)
    int block_from_traversal = traversal(username, filenames_without_old, reader_lock, upgradeable_lock, shared_mtx_ptr, 'd');

    // This is for error handling: if the file does not exist
    if(block_from_traversal == (FS_DISKSIZE + 1)){
        return false;
    }

    // Get the parent inode for the to-be-deleted file/directory
    fs_inode inode;
    disk_readblock(block_from_traversal, &inode);

    // Special Error Handling
    if(filenames_without_old.size() == 1){
        std::string inode_owner(inode.owner, strnlen(inode.owner, FS_MAXUSERNAME + 1));
        if((block_from_traversal != 0) && (inode_owner != username)){
            return false;
        }
    }

    // Inode should be a parent directory
    if(inode.type != 'd'){
        return false;
    }

    // this is the disk block id of the inode we are deleting
    int block_to_be_deleted = 0;

    // this is the block index of the block containing the to-be-deleted file/directory (with respect to inode)
    // Note: this is not the actual data block (that is block to update)
    int block_to_update_index;

    // This is the direntry array block in inode that contains the direntry corresponding 
    // to the inode that is being deleted
    int block_to_update;

    // This is used to determine if the delete leaves block_to_update empty
    bool block_to_update_is_empty = false;

    // This is the array of direntries that corresponds to block_to_update
    fs_direntry entries[FS_DIRENTRIES];

    // Which entry in entries to turn into an unused direntry (the entry containing the deleted file/dir)
    int entry_to_update;


    // look through the direntry array and try to find the file/directory to delete
    for(int block = 0; block < int(inode.size); ++block){

        // count the number of direntries per block
        int num_entries = 0;

        // read in from memory the direntries in that block
        disk_readblock(inode.blocks[block], entries);

        // iterate through the fs_direntries in the block
        for(int entry = 0; entry < int(FS_DIRENTRIES); ++entry){   
                
            // if one of the dir_entries has inode_block != 0, increment num_entries
            if(entries[entry].inode_block != 0){
                num_entries++;
            }

            // Get the name of the entry
            std::string entry_name(entries[entry].name, strnlen(entries[entry].name, FS_MAXFILENAME + 1));
            std::string filename = filenames.back();
            size_t null_pos = filename.find('\0');
            if (null_pos != std::string::npos) filename.erase(null_pos);

            // Check if entry name is equivalent to the name of the file/dir you want to delete
            if((entry_name == filename) && (entries[entry].inode_block != 0)){
                block_to_update_index = block;
                block_to_be_deleted = entries[entry].inode_block;
                block_to_update = inode.blocks[block];
                entry_to_update = entry;
            }
        }

        if(block_to_be_deleted != 0){

            // If there are more than one entries in the block, the deletion will not cause an empty block
            // if there is only one direntry or less, the deletion will create an empty block
            if(num_entries <= 1){ 
                block_to_update_is_empty = true;
            }

            break;
        }
    }

    // The file/dir to be deleted did not exist
    if(block_to_be_deleted == 0){
        return false;
    }
    
    // ptr to the file/dir lock you want to delete
    boost::shared_mutex* ptr = nullptr;

    // shared ptr to the shared mutex
    std::shared_ptr<boost::shared_mutex> next_shared_mtx_ptr = nullptr; 

    {
        // lock the map
        boost::unique_lock<boost::mutex> lock(disk_locks_lock);

        // Not already in the map
        if(disk_locks.find(block_to_be_deleted) == disk_locks.end()){

            // Create a shared_ptr to a mutex
            next_shared_mtx_ptr = std::make_shared<boost::shared_mutex>();

            // Get the shared_mutex ptr from that
            ptr = next_shared_mtx_ptr.get();

            // Create a weak_ptr to put in the map
            std::weak_ptr<boost::shared_mutex> weak_mtx_ptr = next_shared_mtx_ptr;

            // Create the key value pair in the map
            disk_locks.try_emplace(block_to_be_deleted, weak_mtx_ptr);                        

        }

        // Has been in the map
        // Is true if the shared reference count is 0 
        // (if there is not currently a lock for current_block)
        else if(disk_locks[block_to_be_deleted].expired()){

            // Create a shared_ptr to a mutex
            next_shared_mtx_ptr = std::make_shared<boost::shared_mutex>();

            // Get the shared_mutex ptr from that
            ptr = next_shared_mtx_ptr.get();

            // Create a weak_ptr to put in the map
            std::weak_ptr<boost::shared_mutex> weak_mtx_ptr = next_shared_mtx_ptr;

            // Replace the destroyed mutex in the map
            disk_locks[block_to_be_deleted] = weak_mtx_ptr;

        }

        // Already in the map
        else{

            // Promote the weak ptr in the map to a shared ptr
            next_shared_mtx_ptr = disk_locks[block_to_be_deleted].lock();

            // Get the shared_mutex ptr from that
            ptr = next_shared_mtx_ptr.get();
                        
        }

    }

    // Ugrade to writer_lock
    boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock(upgradeable_lock);

    // Lock the file/dir you want to delete
    boost::upgrade_lock<boost::shared_mutex> child_lock(*ptr);

    // This is the inode of the file/directory we are deleting
    fs_inode delete_inode;
    disk_readblock(block_to_be_deleted, &delete_inode);

    // Check if the to be deleted matches
    std::string delete_inode_owner(delete_inode.owner, strnlen(delete_inode.owner, FS_MAXUSERNAME + 1));

    if((delete_inode_owner != username)){
        return false;
    }

    if(delete_inode.type == 'd'){

        // IF DELETING DIRECTORY: Check that it contains no files or sub-directories
        if(delete_inode.size != 0){
            return false;
        }

    }

    // The deletion causes an empty block, update inode
    if(block_to_update_is_empty){

        // Upgrade to writer_lock
        boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock2(child_lock);

        // Remove the block and scoot all of the blocks after the deleted block up
        for(int i = block_to_update_index; i < int(inode.size) - 1; ++i) {
            inode.blocks[i] = inode.blocks[i+1];
        }

        // Update the inode and return the freed block
        inode.size--;

        // write updated version of inode to disk
        disk_writeblock(block_from_traversal, &inode);

        // free blocks here
        if(delete_inode.type == 'd'){

            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Free the block
            free_blocks.insert(block_to_be_deleted);

        }

        if(delete_inode.type == 'f'){

            // Need to free all of the blocks being used to store the file (including block_to_be_deleted)
            for(int i = 0; i < int(delete_inode.size); i++){

                if(delete_inode.blocks[i] != 0){
                    // RAII Lock for the free blocks
                    boost::unique_lock<boost::mutex> lock(free_blocks_lock);
                    free_blocks.insert(delete_inode.blocks[i]);
                }
            }

            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Free the block
            free_blocks.insert(block_to_be_deleted);

        }

        // RAII Lock for the free blocks
        boost::unique_lock<boost::mutex> lock(free_blocks_lock);

        // Free the block
        free_blocks.insert(block_to_update);

    } 

    // The deletion does not cause an empty block, update block_to_update
    else {

        // update the dir_entry to unused
        entries[entry_to_update].name[0] = '\0';
        entries[entry_to_update].inode_block = 0;

        // Upgrade to writer_lock
        boost::upgrade_to_unique_lock<boost::shared_mutex> writer_lock2(child_lock);

        // updated the block whose entries were updated
        disk_writeblock(block_to_update, entries);

        // free blocks here
        if(delete_inode.type == 'd'){

            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Free the block
            free_blocks.insert(block_to_be_deleted);

        }

        if(delete_inode.type == 'f'){

            // Need to free all of the blocks being used to store the file (including block_to_be_deleted)
            for(int i = 0; i < int(delete_inode.size); i++){

                if(delete_inode.blocks[i] != 0){
                    // RAII Lock for the free blocks
                    boost::unique_lock<boost::mutex> lock(free_blocks_lock);
                    free_blocks.insert(delete_inode.blocks[i]);
                }
            }

            // RAII Lock for the free blocks
            boost::unique_lock<boost::mutex> lock(free_blocks_lock);

            // Free the block
            free_blocks.insert(block_to_be_deleted);

        }

    }

    return true;
}



// parsing function
void parsing(int connect_fd){

    // This is used to receive the message from the client
    std::string buf = "";
    char next_char;

    // Keep looping until the null terminator is reached
    while(keep_looping(buf)){
        int n = recv(connect_fd, &next_char, 1, 0);
        if(n <= 0){
            return;
        }
        buf.push_back(next_char);
    }

    // Start by parsing the string and compare command word

    // LOOK OVER THIS AND TEST BC NOT CONFIDENT THAT WE DO THIS:
    // The owner field must be non-empty (except for the root directory), and must not contain whitespace characters.

    std::istringstream iss(buf);

    std::string command, username, pathname;

    // Check for iss failure
    if(!(iss >> command)){
        return;
    }
    
    if(!(iss >> username)){
        return;
    }

    if(!(iss >> pathname)){
        return;
    }

    if(!pathname.empty() && pathname.back() == '\0') pathname.pop_back();
    if(!username.empty() && username.back() == '\0') username.pop_back();

    // Checks size requirements for username and pathname
    if(username.size() > FS_MAXUSERNAME
        || pathname.size() > FS_MAXPATHNAME
        || username.size() == 0
        || pathname.size() == 0){
        return;
    }

    // Checks pathname requirements
    if((pathname[0] != '/') || (pathname[pathname.size() - 1] == '/')){
        return;
    }

    // Checks size requirements for individual filenames
    std::vector<std::string> filenames;
    std::string single_filename;

    std::stringstream ss(pathname);

    bool first = true;

    while(getline(ss, single_filename, '/')){
        if(!first){
            filenames.push_back(single_filename);
        }
        first = false;
    }

    for(size_t i = 0; i < filenames.size(); ++i){
        if(filenames[i].size() > FS_MAXFILENAME){
            return;
        }
    }


    bool success = true;

    if(command == "FS_READBLOCK"){

        success = fs_read(connect_fd, iss, buf, command, username, pathname, filenames);

    }
    else if(command == "FS_WRITEBLOCK"){

        success = fs_write(connect_fd, iss, buf, command, username, pathname, filenames);

    }
    else if(command == "FS_CREATE"){

        success = fs_create(iss, buf, command, username, pathname, filenames);

    }
    else if(command == "FS_DELETE"){

        success = fs_delete(buf, command, username, pathname, filenames);

    }
    else{
        return;
    }

    if(!success){
        return;
    }

    // Do this for all the successfully processed requests 
    return_message(buf, connect_fd);
}

// start of breaking up the big function
void request(int connect_fd){

    try { 
        parsing(connect_fd);
    } catch (...) {}

    // Close the connection
    close(connect_fd);
}



// file server should be called with 0 or 1 command line args
int main(int argc, char* argv[]) {

    // Get the free blocks
    get_free_blocks(free_blocks);

    

    // Port is just a number that specifies a program
    // IP address specifies a machine/network interface
    // Use them together to specify which program on a machine to communicate to

    // Initialize port number
    int port_number = 0;

    // If the port number is given, use it
    if(argc == 2){
        port_number = atoi(argv[1]);
    } 

    // Start a socket
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(sock_fd < 0) {return -1;}

    // Allow reuse of local address after restarting the file server
    int optval = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) < 0) {return -1;}

    // Initializes sockaddr_in with zeroes
    sockaddr_in addr{};  
    
    // Tells OS the address is an IPv4 Internet address
    addr.sin_family = AF_INET;

    // Listen using every IP on the machine
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    // Set up the port number, just 0 if there is no given port number
    // Bind will get a valid port number if no port number was inputted
    addr.sin_port = htons(port_number);

    // Bind the socket with the IP address and the port number
    if(bind(sock_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {return -1;}

    // Use getsockname() to find the actual IP address and port number
    sockaddr_in real_addr{};
    socklen_t real_addr_size = sizeof(real_addr);
    if(getsockname(sock_fd, reinterpret_cast<sockaddr*>(&real_addr), &real_addr_size) < 0) {return -1;}

    // Call listen so that the server starts accepting connections (allows queue of 30)
    if(listen(sock_fd, 30) < 0) {return -1;}

    // Call print port number
    print_port(ntohs(real_addr.sin_port));

    // One request being handled
    while(true){ 

        // THIS IS WHERE CONCURRENCY STARTS

        // Create a new socket connect_fd to use for send and receive
        sockaddr_in connect_addr{};
        socklen_t connect_addr_size = sizeof(connect_addr);
        int connect_fd = accept(sock_fd, reinterpret_cast<sockaddr*>(&connect_addr), &connect_addr_size);

        // If the connection was successfully made, service the request by creating a boost thread for it
        // Call detach immediately after creating the thread so main thread can keep running
        if(connect_fd >= 0) {
            boost::thread t(request, connect_fd);
            t.detach();
        }

    } 
} 