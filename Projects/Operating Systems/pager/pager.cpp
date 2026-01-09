// Code for pager
#include "vm_pager.h"
#include "vm_arena.h"
#include <vector>
#include <queue>
#include <cstring>
#include <string>
#include <unordered_map>
#include <list>
#include <stdlib.h>
#include <memory>

// Maintains the process and the vpn of that process's page table 
// This is used in mem_used and swap_used
struct user{
    pid_t pid;
    int vpn;
};

// Use the process id as the key for the map. 
// The value is the page table.
std::unordered_map<pid_t, std::vector<page_table_entry_t>> processes;

// Use the process id as the key for the outer map. 
// Use the vpn as the key for the inner map.
// The char value is 'S' for swap and 'F' for file
std::unordered_map<pid_t, std::unordered_map<int, char>> type;

// Use the process id as the key for the outer map.
// Use the vpn as the key for the inner map.
// The value is the index of the swap block being used.
std::unordered_map<pid_t, std::unordered_map<int, int>> swap_find;

// Use the process id as the key for the outer map.
// Use the vpn as the key for the inner map.
// The value is the index of the memory block being used.
std::unordered_map<pid_t, std::unordered_map<int, int>> mem_find;

// Use the memory block (from mem_find) as the key to mem_used
// The value is the list of (processes and their vpn) using the memory block
// The key should only exist if the memory block is actually being used.
std::unordered_map<int, std::list<user>> mem_used;

// Use the swap block (from swap_find) as the key to swap_used
// The value is the list of (processes and their vpn) using the swap block
// The key should only exist if the swap block is actually being used.
std::unordered_map<int, std::list<user>> swap_used;

// This queue keeps all of the free memory space blocks
std::queue<int> mem_free;

// This queue keeps all of the free swap space blocks
std::queue<int> swap_free;

// This is the current process being used
pid_t current;

// This is the queue of evictable memory space blocks
std::queue<int> clock_queue;

// This is the total number of available swap blocks (eager reservation)
int available_swap;


// Maintains the file and the block (this is for file-backed)
struct file_info{
    std::string filename_string;
    int block;
};

// file_read(stored_string.c_str(), block, buf)
// Use the process id as the key for the outer map.
// Use the vpn as the key for the inner map.
// The value is the information of the file being used.
// Use at vm_map
std::unordered_map<pid_t, std::unordered_map<int, file_info>> file_find;

// Use the filename as the key for the outer map
// Use the block as the key for the inner map
// The value is the list of users using that file's block
// Use at vm_map
std::unordered_map<std::string, std::unordered_map<int, std::list<user>>> file_used;

// Use the filename as the key for the outer map
// Use the block as the key for the inner map
// The value is the memory block being used 
// IMPORTANT: entry should only exist if the file page is in physcial memory
std::unordered_map<std::string, std::unordered_map<int, int>> file_to_mem;

// Use the memory block as the outer key
// The value is the value info for the file and block using the memory page
// IMPORTANT: entry dhould only exist if the file page is in physcial memory
std::unordered_map<int, file_info> mem_to_file;

// IMPORTANT (This is for file_used[filename][block] is empty)
// Use the physical memory block corresponding to the file block as the key
// The value is the referenced bit 
// Turn to 0 when the file block is evicted
// This only exists when no one is using the physical memory block corresponding to the file
std::unordered_map<int, int> file_referenced;

// IMPORTANT (This is for file_used[filename][block] is empty)
// Use the physical memory block corresponding to the file block as the key
// The value is the dirty bit 
// Turn to 0 when the file block is evicted
// This only exists when no one is using the physical memory block corresponding to the file
std::unordered_map<int, int> file_dirty;




// (HELPER FUNCTIONS)

// Go from the virtual address to the virtual page number (Use when indexing into page table)
uintptr_t vpn_from_va(const void* va) {
    return (reinterpret_cast<uintptr_t>(va) - reinterpret_cast<uintptr_t>(VM_ARENA_BASEADDR)) / VM_PAGESIZE;
}

// Use for vm_map
void* va_from_vpn(unsigned vpn) {
    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(VM_ARENA_BASEADDR) + vpn * VM_PAGESIZE);
}

// Get buf from the ppn, this will be good for page faults when calling file_read or file_write
void* buf_from_ppn(uintptr_t ppn){
    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(vm_physmem) + ppn * VM_PAGESIZE);
}

// Get the number of swap blocks that are reserved for a process (use for eager swap reservation)
int get_num_swap_blocks_for_process(pid_t process){
    int num_swap_blocks = 0;
    if(type[process].empty()) {return 0;}
    for (const auto &p : type[process]) { if(p.second == 'S'){num_swap_blocks++;} }
    return num_swap_blocks;
}

// Updates the page table for a single user with the given pid and vpn
void update_pt_for_one(pid_t pid, int vpn, 
                        bool w_ppage, bool w_read_enable, bool w_write_enable, 
                        bool w_dirty, bool w_referenced, int ppage, int read_bit, 
                        int write_bit, int dirty_bit, int referenced_bit)
                       
{   
    if(w_ppage)             {processes[pid][vpn].ppage = ppage;}
    if(w_read_enable)       {processes[pid][vpn].read_enable = read_bit;}
    if(w_write_enable)      {processes[pid][vpn].write_enable = write_bit;}
    if(w_dirty)             {processes[pid][vpn].dirty = dirty_bit;}
    if(w_referenced)        {processes[pid][vpn].referenced = referenced_bit;}
}

// Adds a single user with the given pid and vpn to the list
void push_one_into_user_list(pid_t pid, int vpn, std::list<user>& userList) 
{
    user new_user;
    new_user.pid = pid;
    new_user.vpn = vpn;
    userList.push_back(new_user);
}

// Removes the user with the given pid and vpn from the list
void remove_one_from_user_list(pid_t pid, int vpn, std::list<user>& userList)
{
    auto it = userList.begin();
    while (it != userList.end()) {
        if (it->pid == pid && it->vpn == vpn) {
            it = userList.erase(it); 
            break;
        } else {
            ++it;
        }
    }
}

// Updates the page table for every user in the list
void update_pt_for_many(const std::list<user>& userList,
                        bool w_ppage, bool w_read_enable, bool w_write_enable, 
                        bool w_dirty, bool w_referenced, int ppage, int read_bit, 
                        int write_bit, int dirty_bit, int referenced_bit)
{
    auto it = userList.begin();

    while(it != userList.end()){
        pid_t pid = it->pid;
        int vpn = it->vpn;

        if(w_ppage)             {processes[pid][vpn].ppage = ppage;}
        if(w_read_enable)       {processes[pid][vpn].read_enable = read_bit;}
        if(w_write_enable)      {processes[pid][vpn].write_enable = write_bit;}
        if(w_dirty)             {processes[pid][vpn].dirty = dirty_bit;}
        if(w_referenced)        {processes[pid][vpn].referenced = referenced_bit;}
        ++it;
    }
}

// Finds out if a memory block is referenced
bool block_is_referenced(const std::list<user>& userList)
{

    bool is_referenced = false;
    auto it = userList.begin();
    
    while(it != userList.end()){
        if(processes[it->pid][it->vpn].referenced == 1) {is_referenced = true;}
        ++it;
    }

    return is_referenced;
}

// Finds out if a memory block is dirty
bool block_is_dirty(const std::list<user>& userList)
{
    bool is_dirty = false;
    auto it = userList.begin();

    while(it != userList.end()){
        if(processes[it->pid][it->vpn].dirty == 1) {is_dirty = true;}
        ++it;
    }

    return is_dirty;
}

// returns -1 if there is no swap block
int get_swap_block_of_mem_page(int mem_block)
{
    // Assumes mem_block is in mem_used (not mem_free)
    // Assumes there is at least one user of the mem_block
    pid_t pid = mem_used[mem_block].begin()->pid;
    int vpn = mem_used[mem_block].begin()->vpn;

    // Check if there is a swap block corresponding to mem_block
    if(swap_find[pid].contains(vpn)){
        return swap_find[pid][vpn];
    } else {
        return -1;
    }
}

// returns the type of a memory block
char get_type_of_mem_page(int mem_block)
{
    // Special Case: Empty File Backed Page
    if(file_dirty.contains(mem_block) && file_referenced.contains(mem_block)){
        return 'F';
    }

    pid_t pid = mem_used[mem_block].begin()->pid;
    int vpn = mem_used[mem_block].begin()->vpn;

    // Return the type
    return type[pid][vpn];

}

// removes all the users in the list from swap_find
void remove_users_from_swap_find(const std::list<user>& userList)
{
    auto it = userList.begin();
    while(it != userList.end()) {
        swap_find[it->pid].erase(it->vpn);
        it++;
    }
}

// removes all the users in the list from mem_find
void remove_users_from_mem_find(const std::list<user>& userList)
{
    auto it = userList.begin();
    while(it != userList.end()) {
        mem_find[it->pid].erase(it->vpn);
        it++;
    }
}

// add all the users in the list to swap_find
void add_users_to_swap_find(const std::list<user>& userList, int swap_block)
{
    auto it = userList.begin();
    while(it != userList.end()) {
        swap_find[it->pid][it->vpn] = swap_block;
        it++;
    }
}

// add all the users in the list to mem_find
void add_users_to_mem_find(const std::list<user>& userList, int mem_block)
{
    auto it = userList.begin();
    while(it != userList.end()) {
        mem_find[it->pid][it->vpn] = mem_block;
        it++;
    }
}

// Evicts a block from physical memory using the clock algorithm
void evict() {

    // Keep looping until an eviction occurs
    while(true){

        // Get the front of the queue
        int victim = clock_queue.front();
        clock_queue.pop();

        // These are for checking if pot_victim is referenced and/or dirty
        bool was_referenced = block_is_referenced(mem_used[victim]);
        bool was_dirty = block_is_dirty(mem_used[victim]);

        // In case victim is being used by an unused file block must update was_referenced
        if(file_referenced.contains(victim)){
            if(file_referenced[victim] == 1){

                was_referenced = true;

                // If the block is being used by a file block must change file_referenced[victim] = 0
                file_referenced[victim] = 0;

            } else {

                was_referenced = false;

            }
        }

        // In case victim is being used by an unused file block must update was_dirty
        if(file_dirty.contains(victim)){
            if(file_dirty[victim] == 1){

                was_dirty = true;

            } else {

                was_dirty = false;

            }
        }

        // Reset the referenced bits for the users pot_victim to 0
        update_pt_for_many(mem_used[victim], false, false, false, false, true, 0, 0, 0, 0, 0);

        // If the block was referenced, push the block back into the clock queue
        if(was_referenced){ clock_queue.push(victim); }

        // If the block was not referenced, evict it from the clock queue and "free" the block
        if(!was_referenced){

            // Update the page table for all users of the evicted block (same for file backed and swap backed)
            // (update dirty = 0, referenced = 0, write_enable = 0, read_enable = 0)
            update_pt_for_many(mem_used[victim], false, true, true, true, true, 0, 0, 0, 0, 0);
            char victim_type = get_type_of_mem_page(victim);

            // Swap Backed Eviction
            if(victim_type == 'S'){     

                if(was_dirty){

                    // Find out if there is a swap block already allocated
                    int swap_block = get_swap_block_of_mem_page(victim);

                    // Swap block not allocated yet
                    if(swap_block == -1){   

                        swap_block = swap_free.front();
                        swap_free.pop();
                        swap_used[swap_block] = mem_used[victim];
                        add_users_to_swap_find(swap_used[swap_block], swap_block);

                    }

                    // Write to the swap file at swap block
                    file_write(nullptr, swap_block, buf_from_ppn(victim));
                }


            }                   
            
            // File Backed Eviction
            if(victim_type == 'F'){

                // Find the filename and block
                std::string filename = mem_to_file[victim].filename_string;
                int file_block = mem_to_file[victim].block;

                // If the mem block is dirty write it to the file
                if(was_dirty){

                    file_write(filename.c_str(), file_block, buf_from_ppn(victim));

                }

                // Case 1: The memory block is being used by a file block with users
                // Remove from mem_to_file, file_to_mem (Note file_dirty and file_referenced should not exist at this point)
                if(!file_referenced.contains(victim) && !file_dirty.contains(victim)){
                    mem_to_file.erase(victim);
                    file_to_mem[filename].erase(file_block);
                }

                // Case 2: The memory block is being used by a file block with no users
                // Remove from mem_to_file, file_to_mem, file_dirty, file_referenced
                if(file_referenced.contains(victim) && file_dirty.contains(victim)){
                    mem_to_file.erase(victim);
                    file_to_mem[filename].erase(file_block);
                    file_referenced.erase(victim);
                    file_dirty.erase(victim);
                }

            }

            // Remove the users from mem_find
            remove_users_from_mem_find(mem_used[victim]);

            // Remove the evicted block and its users
            mem_used.erase(victim);

            // Mark the block as free
            mem_free.push(victim);

            // Break cleanly
            return;
        }
    }
}





// (ACTUAL FUNCTIONS)

void vm_init(unsigned int memory_pages, unsigned int swap_blocks){

    // Set available_swap 
    available_swap = swap_blocks;

    // Pin zero page in physical memory
    std::memset(vm_physmem, 0, VM_PAGESIZE);

    // Initialize mem_free 
    // (start i at 1 because the mem at index 0 is already used by zero page)
    for(int i = 1; i < static_cast<int>(memory_pages); i++) {mem_free.push(i);}

    // Initialize swap_free
    for(int i = 0; i < static_cast<int>(swap_blocks); i++){swap_free.push(i);}
}

int vm_create(pid_t parent_pid, pid_t child_pid){

    std::vector<page_table_entry_t> child_table;

    // Check if pager knows parent process
    if(processes.find(parent_pid) == processes.end()){

        // The parent process is not known to pager, assume empty arena
        int num_vp = VM_ARENA_SIZE/VM_PAGESIZE; 

        page_table_entry_t empty;
        empty.ppage = 0;
        empty.read_enable = 0;
        empty.write_enable = 0;
        empty.dirty = 0;
        empty.referenced = 0;

        child_table.resize(num_vp, empty);

        // Put the child process in processes, type, swap_find, and mem_find
        processes[child_pid] = child_table;
        type[child_pid];
        swap_find[child_pid];
        mem_find[child_pid];
        file_find[child_pid];

    } else {

        // The parent process is known to the pager, copy from the parents arena

        // Handle Eager Swap Reservation
        int parent_num_swap = get_num_swap_blocks_for_process(parent_pid);
        if(available_swap - parent_num_swap < 0) {return -1;}
        available_swap = available_swap - parent_num_swap;

        // Put the child process in type, swap_find, and mem_find
        type[child_pid];
        swap_find[child_pid];
        mem_find[child_pid];
        file_find[child_pid];

        // Disable write for all the swap pages in the parent table (since child is now sharing)
        for(size_t i = 0; i < processes[parent_pid].size(); i++){
            int vpn = int(i);
            
            // First check if the page table entry is valid (has a type 'S' or 'P')
            if(type[parent_pid].find(vpn) != type[parent_pid].end()){

                // The child pte should have the same type as the parent pte
                type[child_pid][vpn] = type[parent_pid][vpn];

                // The child should share the same physical memory blocks as the parent
                if(mem_find[parent_pid].find(vpn) != mem_find[parent_pid].end()){

                    int mem_block = mem_find[parent_pid][vpn];
                    mem_find[child_pid][vpn] = mem_block;
                    
                    // If the parent pte is not pointing to zero page, push the child pte into list of mem block users
                    if(mem_block != 0)  {push_one_into_user_list(child_pid, vpn, mem_used[mem_block]);}

                }

                // Second check if the page table entry is a swap backed page
                if(type[parent_pid][vpn] == 'S'){

                    // Disable write_enable for copy on write
                    processes[parent_pid][vpn].write_enable = 0;

                    // The child should share the same swap blocks as the parent
                    if(swap_find[parent_pid].find(vpn) != swap_find[parent_pid].end()){

                        int swap_block = swap_find[parent_pid][vpn];
                        swap_find[child_pid][vpn] = swap_block;
                        
                        // Push the child pte into the list of swap block users
                        push_one_into_user_list(child_pid, vpn, swap_used[swap_block]);
                    }

                }

                // Third check if the page table entry is a file backed page
                if(type[parent_pid][vpn] == 'F'){

                    // Get the filename and block for the parent's page table entry
                    std::string filename = file_find[parent_pid][vpn].filename_string;
                    int block = file_find[parent_pid][vpn].block;

                    // Update the child's file_find to match the parent
                    file_find[child_pid][vpn] = file_find[parent_pid][vpn];

                    // Add child to the list of users for that file page in file_used
                    push_one_into_user_list(child_pid, vpn, file_used[filename][block]);
                }
            }
        }

        // Create a copy of the parent's page table for the child
        processes[child_pid] = processes[parent_pid];
    }

    // Successfully created the child process
    return 0;
}

void vm_switch(pid_t pid){

    // current updated to pid
    current = pid;

    // PTBR updated to point to PTE for first page in current process's arena
    page_table_base_register = processes[pid].data();
}

std::string get_filename_string(const char* filename){

    // Step 1: get the vpn of the virtual address filename
    int vpn = vpn_from_va(filename);

    // Step 2: Determine if filename points to an invalid virtual address and return 
    if(type[current].find(vpn) == type[current].end()){
        return ""; // return an empty string
    }

    // Step 3: Valid virtual address so you need to find the offset into the virtual page
    char* page_va = static_cast<char*>(va_from_vpn(vpn));
    uintptr_t va_base = reinterpret_cast<uintptr_t>(page_va);
    uintptr_t va_filename = reinterpret_cast<uintptr_t>(filename);
    int offset = static_cast<int>(va_filename - va_base);

    // Step 4: Get how far filename is from the end of the page
    int dist_from_end = VM_PAGESIZE - offset;

    // Step 5: We need to iterate though the first page but we need to ensure that the first page is in physical memory
    if(mem_find[current].find(vpn) == mem_find[current].end()){

        
        int output = vm_fault(va_from_vpn(vpn), false);
        
        if(output == -1){
            return "";
        }

    }

    processes[current][vpn].referenced = 1;

    // Step 6: We can now safely look through the first page from filename (the va pointer) to the end of the page

    // Getting the memory block corresponding to the page table entry
    int mem_block = mem_find[current][vpn];

    // This is the string for the filename (this is what we return if we successfully find the string)
    std::string str = "";

    // Dummy character for reading from phys_mem
    char ch;

    // Must update this for every new page we use
    int physical_address = mem_block * VM_PAGESIZE + offset;
    for(int i = 0; i < dist_from_end; i++){

        // Get the next char
        ch = static_cast<char *>(vm_physmem)[physical_address + i];

        // Add ch to the string
        str += ch;

        // If ch is a null character the file name has been found
        if(ch == '\0'){
            return str;
        }
    }

    // Step 7: If the first physical page has been read through we have to read through the rest of the valid virtual memory
    while(type[current].contains(vpn + 1)){

        // Increment the vpn
        vpn++; 

        // Find memory block if it exists, if it doesn't use vm_fault
        if(mem_find[current].find(vpn) == mem_find[current].end()){

            int output = vm_fault(va_from_vpn(vpn), false);

            if(output == -1){
                return "";
            }

        }

        processes[current][vpn].referenced = 1;

        // At this point update the physical address to start at the beginning of the next page
        mem_block = mem_find[current][vpn];
        physical_address = mem_block * VM_PAGESIZE;


        // Keep looping through each byte of the new page until a valid string has been found
        for(int i = 0; i < static_cast<int>(VM_PAGESIZE); i++){

            // Get the next char
            ch = static_cast<char *>(vm_physmem)[physical_address + i];

            // Add ch to the string
            str += ch;

            // If ch is a null character the file name has been found
            if(ch == '\0'){
                return str;
            }

        }
    }

    // If the program has gotten to this point, you have traversed all of valid virtual memory and found nothing
    return "";

}

void* vm_map(const char* filename, unsigned int block){

    // Check if the VM arena is FULL.
    // If the arena is full, every page table entry will have a valid type
    if(processes[current].size() == type[current].size()) {return nullptr;}

    size_t vpn = type[current].size();

    // Case 1: Swap Backed Page
    if(filename == nullptr){    

        // Check if there are enough available swap blocks (EAGER SWAP RESERVATION)
        if(available_swap - 1 < 0) {return nullptr;}
        available_swap--;

        // Set to zero page, readable because zero page always resident
        processes[current][vpn].ppage = 0;           
        processes[current][vpn].read_enable = 1;     

        // It nows points to the zero page
        mem_find[current][vpn] = 0;

        // Add the type 
        type[current][vpn] = 'S';
    }

    // Case 2: File Backed Page
    if(filename != nullptr){

        // Check that the virtual address is in the arena bounds. 
        // IMPORTANT: Check lab to make sure address in range (there was some weird overflow case mentioned in lab) !!!
        uintptr_t v_base = reinterpret_cast<uintptr_t>(VM_ARENA_BASEADDR);
        uintptr_t v_filename = reinterpret_cast<uintptr_t>(filename);

        // addr < beginArena || addr + len > endArena || addr + len < addr
        if (v_filename < v_base || v_filename >= v_base + VM_ARENA_SIZE) {
            return nullptr;
        }

        // Get the filename string, if the filename string is not valid return a nullptr
        std::string filename_string = get_filename_string(filename);

        // the filename string is not in the arena
        if(filename_string.empty()){
            return nullptr;
        }

        // Check if that filename and that block is already in file_used
        // Check if that file block has a physical block already allocated to it using file_to_mem

        // Create new file_info
        file_info file;
        file.filename_string = filename_string;
        file.block = block;

        // Update file_find
        file_find[current][vpn] = file;

        // Update file_used
        if(file_used.find(filename_string) == file_used.end()){

            file_used[filename_string];
            file_used[filename_string][block];

        } else {

            if(file_used[filename_string].find(block) == file_used[filename_string].end()){

                file_used[filename_string][block];

            }
        }

        // Push the new user into the list of file block users
        push_one_into_user_list(current, vpn, file_used[filename_string][block]);

        // Find out if the the file block has a corresponding memory block
        // If it has a memory block, need to update pte (ppage, read_enable, write_enable) and add to mem_used

        // Check if file block is in physical memory
        if(file_to_mem.contains(filename_string)){

            if(file_to_mem[filename_string].contains(block)){
                
                // Getting the memory block corresponding to the file block
                int mem_block = file_to_mem[filename_string][block];

                // Adding to mem_used
                push_one_into_user_list(current, vpn, mem_used[mem_block]);

                // Updating the page table entry (update ppage, read_enable, write_enable)
                update_pt_for_one(current, vpn, true, true, true, false, false, mem_block, 1, 1, 0, 0);

                // Update mem_find as well
                mem_find[current][vpn] = mem_block;

                // Special Case: the mem block used by the file block had no users 
                // (has entry in file_dirty and file_referenced)
                // We will update the pte to reflect this and remove entry from file_dirty and file_referenced
                // This indicates that the memory block used by a file page is no longer empty
                if(file_referenced.contains(mem_block) && file_dirty.contains(mem_block)){

                    int dirty_bit = file_dirty[mem_block];
                    int referenced_bit = file_referenced[mem_block];

                    update_pt_for_one(current, vpn, false, false, false, true, true, 0, 0, 0, dirty_bit, referenced_bit);

                    file_dirty.erase(mem_block);
                    file_referenced.erase(mem_block);

                }
            }

        }

        // Add the type
        type[current][vpn] = 'F';

    }

    return va_from_vpn(vpn);

}

int vm_fault(const void* addr, bool write_flag){

    // Part 1: Error Checking

    // Check that the virtual address is in range. 
    // IMPORTANT: Check lab to make sure address in range (there was some weird overflow case mentioned in lab) !!!
    uintptr_t v_base = reinterpret_cast<uintptr_t>(VM_ARENA_BASEADDR);
    uintptr_t v_addr = reinterpret_cast<uintptr_t>(addr);

    if (v_addr < v_base || v_addr >= v_base + VM_ARENA_SIZE) {
        return -1;
    }
    
    // Check that the virtual address has a vpn to a valid page table entry. 
    if(type[current].find(vpn_from_va(addr)) == type[current].end()){ return -1; }

    // Get the vpn
    int vpn = vpn_from_va(addr);

    // Either swap backed ('S') or file backed ('F')
    char fault_type = type[current][vpn];



    // Part 2: Collect information for finding out the type of fault

    // Find out if there is a swap page for this fault
    // Find out if multiple processes use this swap block
    int fault_swap_block = -1;
    bool swap_mult_users = false;
    if(swap_find[current].find(vpn) != swap_find[current].end()){
        fault_swap_block = swap_find[current][vpn];
        if(swap_used[fault_swap_block].size() > 1){
            swap_mult_users = true;
        }
    }
    
    // Find out if there is a physical page for this fault
    // Find out if multiple processes use this physical block
    int fault_mem_block = -1;
    if(mem_find[current].find(vpn) != mem_find[current].end()){
        fault_mem_block = mem_find[current][vpn];
        if(mem_used[fault_mem_block].size() > 1){
        }
    }


    // Part 3: Find out what kind of page fault occurred (7 categories)

    // 1. zero              (tried to write to a pte pointing to a zero page)
    // 2. cow_y_mem         (tried to write to a shared swap page in physical memory)
    // 3. cow_n_mem_write   (tried to write to a shared swap page in swap file, not in physical memory)
    // 4. cow_n_mem_read    (tried to read to a shared swap page in swap file, not in physical memory)
    // 5. n_mem_write       (tried to write to a single user swap page not in physical memory)
    // 6. n_mem_read        (tried to read to a single user swap page not in physical memory)
    // 7. file              (tried to read/write to a file backed page not in physical memory)

    // Use this string to determine the fault category
    std::string fault;

    if(fault_type == 'S'){

        if(fault_mem_block == 0)    {fault = "zero";}
        if(fault_mem_block > 0)     {fault = "cow_y_mem";}

        if(fault_mem_block == -1){
            if(swap_mult_users){
                if(write_flag){
                    fault = "cow_n_mem_write";
                } else {
                    fault = "cow_n_mem_read";
                } 
            } else {
                if(write_flag){
                    fault = "n_mem_write";
                } else {
                    fault = "n_mem_read";
                }
            }
        }
    }

    if(fault_type == 'F'){
        fault = "file";
    }

    // Part 4: Handling the fault depending on the category

    if(fault == "zero" || fault == "n_mem_write" || fault == "n_mem_read" || fault == "cow_y_mem"){

        // If cow_y_mem is in physical memory find out if its shared swap page has been referenced and update other users
        if(fault == "cow_y_mem"){
            //if(block_is_referenced(mem_used[fault_mem_block])){
            update_pt_for_many(mem_used[fault_mem_block], false, false, false, false, true, 0, 0, 0, 0, 1);
            //}
            if(block_is_dirty(mem_used[fault_mem_block])){
                update_pt_for_many(mem_used[fault_mem_block], false, false, false, true, false, 0, 0, 0, 1, 0);
            }
        }

        // Evict a page from physical memory if needed
        if(mem_free.size() == 0) {evict();}

        // Allocate a new page in physical memory
        int mem_block = mem_free.front();
        mem_free.pop();
        clock_queue.push(mem_block);

        // Update the user information
        mem_find[current][vpn] = mem_block;
        push_one_into_user_list(current, vpn, mem_used[mem_block]);
        update_pt_for_one(current, vpn, true, true, true, true, true, mem_block, 1, 1, 0, 1);

        // Copy from the zero page to the newly allocated memory page
        if(fault == "zero"){
            char* phys = static_cast<char*>(vm_physmem);
            std::memcpy(phys + mem_block * VM_PAGESIZE, phys, VM_PAGESIZE);
        }

        // Copy from the shared swap page to the newly allocated memory page
        if(fault == "cow_y_mem"){
            char* phys = static_cast<char*>(vm_physmem);
            std::memcpy(phys + mem_block * VM_PAGESIZE, phys + fault_mem_block * VM_PAGESIZE, VM_PAGESIZE);
        }

        // Read from the swap file to the newly allocated memory page
        if(fault == "n_mem_write" || fault == "n_mem_read"){
            file_read(nullptr, fault_swap_block, buf_from_ppn(mem_block));
        }
        
        // Clean up for cow_y_mem, remove from the faulty mem_block and faulty swap_block (if it exists)
        if(fault == "cow_y_mem"){

            remove_one_from_user_list(current, vpn, mem_used[fault_mem_block]);

            if(fault_swap_block != -1){
                remove_one_from_user_list(current, vpn, swap_used[fault_swap_block]);
                swap_find[current].erase(vpn);
            }

            // This will prevent a fault from happening if there is a single user for the swap block that faulted
            if(mem_used[fault_mem_block].size() == 1){
                update_pt_for_many(mem_used[fault_mem_block], false, true, true, false, false, 0, 1, 1, 0, 0);
            }
        }

    }

    if(fault == "cow_n_mem_write" || fault == "cow_n_mem_read"){
        
        // Part A, bringing the non-resident swap page into memory and making it readable

        // Evict a page from physical memory if needed
        if(mem_free.size() == 0) {evict();}

        // Allocate a new page in physical memory
        int mem_block = mem_free.front();
        mem_free.pop();
        clock_queue.push(mem_block);
        mem_used[mem_block] = swap_used[fault_swap_block];

        // Read from the swap file to the mem_block
        file_read(nullptr, fault_swap_block, buf_from_ppn(mem_block));

        // Update the user information
        add_users_to_mem_find(mem_used[mem_block], mem_block);
        update_pt_for_many(mem_used[mem_block], true, true, false, false, true, mem_block, 1, 0, 0, 1); // Double Check this

        // Part B (only for cow_n_mem_write)
        // Clean up from mem_used and swap_used
        // Allocate a new block that can be written to (COW)
        
        if(fault == "cow_n_mem_write"){

            // First remove from mem_used, swap_used, mem_find, swap_find
            remove_one_from_user_list(current, vpn, swap_used[fault_swap_block]);
            remove_one_from_user_list(current, vpn, mem_used[mem_block]);
            mem_find[current].erase(vpn);
            swap_find[current].erase(vpn);

            // If there is only one user left in the formerly shared swap page update write enable
            if(mem_used[mem_block].size() == 1){
                update_pt_for_many(mem_used[mem_block], false, true, true, false, false, 0, 1, 1, 0, 0);
            }

            // Writing the new page for COW
            if(mem_free.size() == 0) {evict();}

            // Allocate a new page in physical memory
            int new_mem_block = mem_free.front();
            mem_free.pop();
            clock_queue.push(new_mem_block);

            // Update the user information
            mem_find[current][vpn] = new_mem_block;
            push_one_into_user_list(current, vpn, mem_used[new_mem_block]);
            update_pt_for_one(current, vpn, true, true, true, true, true, new_mem_block, 1, 1, 0, 1);
            
            // Copy the info from the shared swap page to the new page being written to
            char* phys = static_cast<char*>(vm_physmem);
            std::memcpy(phys + new_mem_block * VM_PAGESIZE, phys + mem_block * VM_PAGESIZE, VM_PAGESIZE);
        }
    }

    if(fault == "file"){

        // Evict a page from physical memory if needed
        if(mem_free.size() == 0) {evict();}

        // Get the filename string and the file block
        std::string filename = file_find[current][vpn].filename_string;
        int file_block = file_find[current][vpn].block;

        // Allocate a new page in physical memory
        int mem_block = mem_free.front();

        // try to read from file at the block, if not successful return -1;
        int output = file_read(filename.c_str(), file_block, buf_from_ppn(mem_block));
        if(output == -1) {return -1;}

        mem_free.pop();
        clock_queue.push(mem_block);

        mem_used[mem_block] = file_used[filename][file_block];

        // Adding all the users to mem_find
        add_users_to_mem_find(mem_used[mem_block], mem_block);

        // Update the page tables for all the file block users
        update_pt_for_many(mem_used[mem_block], true, true, true, false, true, mem_block, 1, 1, 0, 1);

        // Update file_to_mem, mem_to_file, file_dirty, and file_referenced
        // Don't actually do anything to file_dirty and file_referenced
        file_to_mem[filename][file_block] = mem_block;
        mem_to_file[mem_block] = file_find[current][vpn];

    }

    return 0;
}

void vm_destroy(){

    int vpn = 0;

    while(type[current].find(vpn) != type[current].end()){
        
        if(type[current][vpn] == 'S'){

            // Clean up the swap block if it using it
            if(swap_find[current].find(vpn) != swap_find[current].end()){

                int swap_block = swap_find[current][vpn];
                remove_one_from_user_list(current, vpn, swap_used[swap_block]);

                if(swap_used[swap_block].empty()){
                    swap_used.erase(swap_block);
                    swap_free.push(swap_block);
                }

            }

            // Clean up the memory block if it is using it
            if(mem_find[current].find(vpn) != mem_find[current].end()){

                int mem_block = mem_find[current][vpn];

                if(mem_block != 0){

                    // If the block is dirty, update all the users
                    if(block_is_dirty(mem_used[mem_block])){
                        update_pt_for_many(mem_used[mem_block], false, false, false, true, false, 0, 0, 0, 1, 0);
                    }

                    // If the block is referenced, update all the users
                    if(block_is_referenced(mem_used[mem_block])){
                        update_pt_for_many(mem_used[mem_block], false, false, false, false, true, 0, 0, 0, 0, 1);
                    }

                    // Remove the user from the memory block
                    remove_one_from_user_list(current, vpn, mem_used[mem_block]);

                    // If there is only one user left in the formerly shared swap backed page update write enable
                    if(mem_used[mem_block].size() == 1){
                        update_pt_for_many(mem_used[mem_block], false, true, true, false, false, 0, 1, 1, 0, 0);
                    }

                    // If there are no more users, free the memory block
                    if(mem_used[mem_block].empty()){
                        
                        mem_used.erase(mem_block);
                        mem_free.push(mem_block);

                        // Remove the mem block from the clock
                        int clock_size = clock_queue.size();
                        for(int i = 0; i < clock_size; ++i){

                            // add it back only if it isn't the freed memory block
                            int temp = clock_queue.front();
                            clock_queue.pop();
                            if(temp != mem_block) {clock_queue.push(temp);}

                        }
                    } 
                }
            }
        }


        if(type[current][vpn] == 'F'){

            std::string filename = file_find[current][vpn].filename_string;
            int file_block = file_find[current][vpn].block;

            // Remove from the file block if it is using it
            if(file_find[current].find(vpn) != file_find[current].end()){

                remove_one_from_user_list(current, vpn, file_used[filename][file_block]);

            }

            // If the file block is using a memory block clean it up
            if(mem_find[current].find(vpn) != mem_find[current].end()){

                // Get the memory block
                int mem_block = mem_find[current][vpn];
                
                // If the block is dirty, update all the users
                if(block_is_dirty(mem_used[mem_block])){

                    // After removing from the user list the file block exists in physical memory
                    // But the physical memory has no users, so we still have to track if it is dirty
                    if(mem_used[mem_block].size() == 1) {file_dirty[mem_block] = 1;}

                    // Make all the other user dirty bits = 1
                    update_pt_for_many(mem_used[mem_block], false, false, false, true, false, 0, 0, 0, 1, 0);

                } else {

                    // Even if the block is not dirty we have to update file_dirty if there are no more users
                    if(mem_used[mem_block].size() == 1) {file_dirty[mem_block] = 0;}

                }

                // If the block is referenced, update all the users
                if(block_is_referenced(mem_used[mem_block])){

                    // After removing from the user list the file block exists in physical memory
                    // But the physical memory has no users, so we still have to track if it is dirty
                    if(mem_used[mem_block].size() == 1) {file_referenced[mem_block] = 1;}

                    // Make all the other user reference bit = 1
                    update_pt_for_many(mem_used[mem_block], false, false, false, false, true, 0, 0, 0, 0, 1);

                } else {

                    // Even if the block is not referenced we have to update file_referenced if there are no more users
                    if(mem_used[mem_block].size() == 1) {file_referenced[mem_block] = 0;}

                }

                // Remove the user from the memory block
                remove_one_from_user_list(current, vpn, mem_used[mem_block]);

            }

        }

        // Increment the vpn
        vpn++;
    }

    //Add back the available swap spaces
    available_swap = available_swap + get_num_swap_blocks_for_process(current);

    // Remove from swap_find, mem_find, file_find, type, and processes
    type.erase(current);
    swap_find.erase(current);
    mem_find.erase(current);
    file_find.erase(current);
    processes.erase(current);

}
