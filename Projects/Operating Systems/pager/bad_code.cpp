// Code for pager
#include "vm_pager.h"
#include "vm_arena.h"
#include <vector>
#include <queue>
#include <cstring>
#include <unordered_map>

// Key Ideas
// Clock queue should not hold block info, it should hold indexes into mem space
// Zero page is off-limits
// Figure out vm_fault

struct page_table_entry_info_t{

    bool valid = 0;
    bool resident = 0;

    // Type can be 'F' for file backed or 'S' for swap backed
    char type;

    // Use this to index into the swap space if it is a swap block
    int swap_block = -1;
};  

struct process_info{

    std::vector<page_table_entry_t> page_table;
    std::vector<page_table_entry_info_t> page_table_info;

    // Number of valid virtual pages in the arena
    int num_v_pages = 0;

    // Number of swap blocks it uses (should follow eager swap reservation)
    int num_swap_blocks = 0;

    // Number of physical memory blocks it uses 
    int num_mem_blocks = 0;
};


struct block_info{

    // These are the processes currently using the block 
    std::unordered_map<pid_t, int> users;

    // This is the status of of the block Free ('F'), Taken ('T')
    char status = 'F';

    // Either file backed ('F') or swap backed ('S') or zero_page ('Z')
    char type;

    // Swap Block (may or may not exist)
    int swap_block;

    // File Block (may or may not exist)
    int file_block;

    // PPN
    int ppn;

    // Filename (may or may not exist)
    std::string filename;

};

// This swap space vector lets each process know which swap blocks are free and which are taken
std::vector<block_info> swap_space;

// This physical mem vector lets each process know which physical pages are free and which are taken
std::vector<block_info> mem_space;

// Keep track of the number of swap blocks and number of phyical memory pages
int available_swap_blocks = 0;
int available_memory_pages = 0;

// This is the max number of virtual pages a single process's arena can hold
int num_pages_per_arena = VM_ARENA_SIZE/VM_PAGESIZE;

// This is the current process being used
pid_t current;

// This is for the zero page (use when initializing a page table entry to point to zero page)
static unsigned zero_page = 0;

// initialize processes where key is the process id and the value is the process info
std::unordered_map<pid_t, process_info> processes;

// clock queue 
std::queue<int> clock; //index of mem space


// Helper functions 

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


void vm_init(unsigned int memory_pages, unsigned int swap_blocks){

    // Setting the number of available memory pages and swap blocks
    available_swap_blocks = swap_blocks;
    available_memory_pages = memory_pages;

    // Setting the size of swap_space and mem_space
    swap_space.resize(available_swap_blocks);
    mem_space.resize(available_memory_pages);

    // pin zero page in physical memory
    std::memset(vm_physmem, 0, VM_PAGESIZE);

    // in mem_space set the first page to the zero_page and make it taken
    // this page should never be evicted
    mem_space[0].status = 'T';
    mem_space[0].type = 'Z';

    // One less available physical page in memory
    available_memory_pages--;
}


int vm_create(pid_t parent_pid, pid_t child_pid){
    // Prepare the new process page tables
    process_info child;
    child.page_table.resize(num_pages_per_arena);
    child.page_table_info.resize(num_pages_per_arena);

    // This means that no processes have been created yet.
    if(processes.size() == 0){
        processes[child_pid] = child; // as parent arena is empty

    }
    else {
        // EAGER SWAP RESERVATION: ensures that there are enough available swap blocks to hold all swap-backed virtual pages 
        if(available_swap_blocks - processes[parent_pid].num_swap_blocks <= 0){
            return -1;
        }
        
            processes[child_pid] = processes[parent_pid];

            // You need to disable write access for the child and the parent
            for(int i = 0; i < num_pages_per_arena; i++){
                processes[child_pid].page_table[i].write_enable = 0;
                processes[parent_pid].page_table[i].write_enable = 0;
            }

            // Need to add the child pid/vpn key value pair to users for all of the 
            // physical and swap blocks used by the parent.
            // don't go over zero page as we don't care about it's users as it lasts forever
            for(size_t p = 1; p < mem_space.size(); ++p){
                if(mem_space[p].users.find(parent_pid) != mem_space[p].users.end()){
                    int vpn = mem_space[p].users[parent_pid];
                    mem_space[p].users[child_pid] = vpn;
                }
            }

            for(size_t b = 0; b < swap_space.size(); ++b){
                if(swap_space[b].users.find(parent_pid) != swap_space[b].users.end()){
                    int vpn = swap_space[b].users[parent_pid];
                    swap_space[b].users[child_pid] = vpn;
                }
            }
            // Update the number of available swap blocks
            available_swap_blocks = available_swap_blocks - processes[parent_pid].num_swap_blocks;
        }

    return 0;
}


void vm_switch(pid_t pid){

    // current updated to pid
    current = pid;

    // PTBR updated to point to PTE for first page in current process's arena
    page_table_base_register = &processes[pid].page_table[0];

}


void* vm_map(const char* filename, unsigned int block){

    // Check if the VM arena is FULL.
    if(processes[current].num_v_pages >= num_pages_per_arena){
        return nullptr;
    }

    // Case 1: Swap Backed Page
    if(filename == nullptr){    

        // Check if there are enough available swap blocks (EAGER SWAP RESERVATION)
        if(available_swap_blocks - 1 <= 0){
            return nullptr;
        }

        // Create a page table entry that has read set to enabled and is resident 
        // (use the pinned zero page)
        page_table_entry_t pt_entry; // only for zero page
        pt_entry.ppage = zero_page; // fancy 0!!
        pt_entry.read_enable = 1;
        pt_entry.write_enable = 0;
        pt_entry.dirty = 0;
        pt_entry.referenced = 0;

        // Get the current number of pages in the process's arena
        unsigned int vpn = processes[current].num_v_pages;

        processes[current].page_table[vpn] = pt_entry;

        // Create a page table entry info 
        page_table_entry_info_t pti_entry;
        pti_entry.valid = 1;
        pti_entry.resident = 1;
        pti_entry.type = 'S';

        processes[current].page_table_info[vpn] = pti_entry; 

        // Update the number of virtual pages used by the process
        processes[current].num_v_pages++;
        processes[current].num_swap_blocks++;
        available_swap_blocks--; // for eager swap page reservation

        // Need to return the virtual address of the base for the new page
        return va_from_vpn(vpn);
    }
    
    // Not going to worry about file backed pages for now

    // FOR FILE BACKED PAGE: 

    // filename is a VIRTUAL ADDRESS
    // length of c-string: until the null character is reached 

    // can't dereference for file-backed
    // read every byte, not continuous memory, moving memory in and out until you reach a null character
    return nullptr; 
}



// This chooses the block to evict
// Removes the block from the queue
// Updates info of all the processes associated with that block
int clock_evictor(){
    while(true){

        int victim_index = clock.front();
        clock.pop();

        // Iterate through all the processes that use the block
        // For each process set the referenced bit in the page table to 0
        // If a process has refereced the block set was_referenced to true
        // and push the block_info back into the clock queue

        bool was_referenced = false;
        // go through each process that refers to the block and mark it referenced if it was in even 1 of them
        for (const auto& p : mem_space[victim_index].users) {

            int process_id = p.first;
            int vpn = p.second;

            if(processes[process_id].page_table[vpn].referenced == 1){
                processes[process_id].page_table[vpn].referenced = 0;
                was_referenced = true;
            }
        }

        // If one of the processes accessed the physical block, push the block back into the clock queue

        if(was_referenced){
            clock.push(victim_index);
            // todo: In VMFAULT CLEAR OUT THE PHYSMEM OF THIS EVICTED BLOCK
        } else {
            return victim_index;
        }
    }
}

// find the first empty block
size_t find_empty_block_index(const std::vector<block_info>& vec){
    for(size_t i = 0; i < vec.size(); ++i){
        if((vec[i].users.empty()) && (vec[i].type != 'Z')){
            return i;
        }
    }

    return -1;
}


// All these cases only consider the swap file

// Case 1: write_flag = false, read not enabled, write not enabled, not resident. 

// This could be a shared swap page or a one processor used swap page
// In either case its ok to just bring page into physical memory without a copy

// What to do: 
// Find the location of the page in the swap file.
// Find a free location in memory using find empty block index
// If no free location in memory, use clock evictor 
// Loop through all of the processes that were using the evicted physical block and update their info
// For the chosen physical block, clear users.
// Write the page from the location in the swap file to the physical block.
// Loop through all the processes that were using the swap page and update their page tables with the ppn and resident and make them read enable



// Case 2: write_flag = true, read not enabled, write not enabled, not resident.

// This could be a shared swap page (COW) or a one processor used swap space (easy handle)

// What to do: 
// Find the location of the page in the swap file.
// Find a free location in memory using find empty block index
// If no free location in memory, use clock evictor 
// Loop through all of the processes that were using the evicted physical block and update their info
// For the chosen physical block, clear users.
// Find out if there if two or more processes are sharing the swap page. 

// If they are sharing, copy the page from swap file page and write it into physical memory
// For the physical memory block, the only user is the process doing the write.
// Update the writing process page table so  that it knows the ppn and does not have a swap page

// If only one block is using the swap block, copy the page from swap file page and write it into physical memory
// For the physical memory block, the user is the single process.
// Update the writing process page table so that it knows the ppn and the swap page


// Case 3: write_flag = true, read enabled, write not enabled, resident

// This might be zero page, shared swap page, single user swap page
// It might or might not be in swap space as well

// Case A (Zero Page):
// Create a copy of the zero page and write it to physical memory
// Update the page table and the page table info of the process that is writing
// There will be no 


// What to do:
// Find the location of the page in the swap file.
// Find a free 

// Case 4:

// Case 5:

int vm_fault(const void* addr, bool write_flag){

    // addr contains the faulting virtual address, so it would make sense to put block in os info

    // to read in from an eviction:

    // must know what process (the variable "current" I created)

    // must know addr (the virtual address given)

    // does the clock alg/eviction happen here? 

    // MMU MARKS DIRTY AND REFERENCED, PAGER READ/WRITE

    // HANDLE FAILURE ACCORDINLY FOR FILEREAD/FILEWRITE

    // When is dirty bit used: writing to DISK when evicting a page from physical memory

    // When is referenced used: choosing a page to evict from physical memory (CLOCK Algorithm)

    // WHEN WE WRITE TO A PAGE THAT WAS POINTING TO ZERO PAGE, MAKE A COPY

    // TODO: do the lab thingy!!
    // Step 1: get the vpn to index into the page table and the page table info 
    uintptr_t vpn = vpn_from_va(addr);

    // if address is to an invalid page, return -1
    if(processes[current].page_table_info[vpn].valid == 0){
        return -1;
    }

    // the case where not all physical pages are occupied
    if(available_memory_pages > 0){

        // The page is in the swap file but not in physical memory
        if(processes[current].page_table_info[vpn].resident == 0){

            // This is the swap block number that is used to index into the swap space
            int swap_index = processes[current].page_table_info[vpn].swap_block;

            // Look through the physical memory vector to find a block to put the page into
            int ppn = find_empty_block_index(mem_space);

            // All the processes that were using the swap space block are now using the mem space block
            mem_space[ppn].users = swap_space[swap_index].users; 

            // update page table entry and add ppn
            processes[current].page_table_info[vpn].resident = 1;
            processes[current].page_table[vpn].ppage = ppn;

            // decrement the number of available memory pages
            available_memory_pages--;

            // read in the page from the swap file block into physical memory
            file_read(nullptr, swap_index, buf_from_ppn(ppn));

            // Add the newly allocated physical block to the clock queue
            block_info my_info;
            my_info.users = swap_space[swap_index].users;
            clock.push(my_info);
        }
    
    } else {

        // This will handle evicting one of the pages
        page_evict_handler(clock_evictor());

    }

    // CHECK IF THERE ARE MULTIPLE USERS (in the case of copy-on-write)
    // Need to handle read, write, resident, and ppage for all the processes associated with swap block
    if(write_flag){
        processes[current].page_table[vpn].read_enable = 1;
        processes[current].page_table[vpn].write_enable = 1;

    } else {
        processes[current].page_table[vpn].read_enable = 1;
    }

    // successful page fault handling
    return 0;

}

// This function will handle the removal of a block from physical memory
void page_evict_handler(block_info victim){

    // Set to true if one of the users has written to the page 
    bool dirty = false;

    for(auto process:victim.user_processes){

        int process_id = process.first;
        int process_vpn = victim.user_processes[process_id];

        if(processes[process_id].page_table[process_vpn].dirty){
            dirty = true;
        }

        // Set the read, write, and dirty bit to 0 (handle the page table)
        // Note the referenced bit is handled by the clock algorithm
        processes[process_id].page_table[process_vpn].read_enable = 0;
        processes[process_id].page_table[process_vpn].write_enable = 0;
        processes[process_id].page_table[process_vpn].dirty = 0;

        // Set the resident bit to 0 (handle the page table info)
        processes[process_id].page_table_info[process_vpn].resident = 0;
    }

    // We now know whether the page needs to be written back (dirty = true) or is clean (dirty = false)
    // If the page is not dirty, don't write to either page or swap file
    if(dirty){

        int process_id = victim.users.begin()->first;
        int process_vpn = victim.users.begin()->second;
        int swap_block = processes[process_id].page_table_info[vpn].swap_block;
        int ppn = processes[process_id].page_table[vpn].ppage;
        Type file_type = processes[process_id].page_table_info[vpn].type;

        // Case 1: The page in physical memory does not have a designated block in the swap file.
        if(swap_block == -1 && file_type == Type::SWAP){

            // Find a free block (spn) in the swap space
            int spn = find_empty_block_index(swap_space);

            // Update all of the user processes's swap_block in there page table info vectors
            for(auto process:victim.user_processes){

                int id = process.first;
                int vpn = victim.user_processes[id];

                // Set the swap_block to spn
                processes[id].page_table_info[vpn].swap_block = spn;
            }

            // Write from physical memory to the swap file
            file_write(nullptr, spn, buf_from_ppn(ppn));
        } 

        // Case 2: The page in physical memory has a designated block in the swap file.
        else if(swap_block != -1 && file_type == Type::SWAP) 
        {
            file_write(nullptr, swap_block, buf_from_ppn(ppn));
        }
    }
}



void vm_destroy(){
    // clean up the physical pages, swap pages, and processes
    for(size_t p = 1; p < mem_space.size(); ++p){
        if(mem_space[p].users.find(current) != mem_space[p].users.end()){
            mem_space[p].users.erase(current); 
            // Last process using the memory block
            if (mem_space[p].users.empty()){
                mem_space[p].status = 'F'; 
                available_memory_pages++;
                // todo: for file backed page where there is no user anymore, write back and make it free
            }
        }
    }

    for(size_t b = 0; b < swap_space.size(); ++b){
        if(swap_space[b].users.find(current) != swap_space[b].users.end()){
            swap_space[b].users.erase(current); 
            if(swap_space[b].users.empty()){
                swap_space[b].status = 'F';
            }
        }
    }

    available_swap_blocks += processes[current].num_swap_blocks;

    // clean up clock
    int clock_size = clock.size();
    for(int i = 0; i < clock_size; ++i){
        int temp = clock.front();
        clock.pop();
        // add it backonly if there still are users in clock element
        if(!mem_space[temp].users.empty()){
            clock.push(temp);
        }
    }
    
    processes.erase(current);
}
