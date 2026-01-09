/*
 * EECS 370, University of Michigan
 * Project 4: LC-2K Cache Simulator
 * Instructions are found in the project spec.
 */

 #include <math.h>
 #include <stdio.h>
 #include <stdlib.h>
 
 #define MAX_CACHE_SIZE 256
 #define MAX_BLOCK_SIZE 256
 
 // **Note** this is a preprocessor macro. This is not the same as a function.
 // Powers of 2 have exactly one 1 and the rest 0's, and 0 isn't a power of 2.
 #define is_power_of_2(val) (val && !(val & (val - 1)))
 
 
 /*
  * Accesses 1 word of memory.
  * addr is a 16-bit LC2K word address.
  * write_flag is 0 for reads and 1 for writes.
  * write_data is a word, and is only valid if write_flag is 1.
  * If write flag is 1, mem_access does: state.mem[addr] = write_data.
  * The return of mem_access is state.mem[addr].
  */
 extern int mem_access(int addr, int write_flag, int write_data);
 
 /*
  * Returns the number of times mem_access has been called.
  */
 extern int get_num_mem_accesses(void);
 
 int cache_count = 0;
 
 //Use this when calling printAction. Do not modify the enumerated type below.
 enum actionType
 {
     cacheToProcessor,
     processorToCache,
     memoryToCache,
     cacheToMemory,
     cacheToNowhere
 };
 
 /* You may add or remove variables from these structs */
 typedef struct blockStruct
 {
     int data[MAX_BLOCK_SIZE];
     int dirty;
     int lruLabel;
     int tag;
     int valid;
     int address;
 
 } blockStruct;
 
 typedef struct cacheStruct
 {
     blockStruct blocks[MAX_CACHE_SIZE];
     int blockSize;
     int numSets;
     int blocksPerSet;
     // add any variables for end-of-run stats
 } cacheStruct;
 
 /* Global Cache variable */
 cacheStruct cache;
 
 void printAction(int, int, enum actionType);
 void printCache(void);
 
 /*
  * Set up the cache with given command line parameters. This is
  * called once in main(). You must implement this function.
  */
 void cache_init(int blockSize, int numSets, int blocksPerSet)
 {
     if (blockSize <= 0 || numSets <= 0 || blocksPerSet <= 0) {
         printf("error: input parameters must be positive numbers\n");
         exit(1);
     }
     if (blocksPerSet * numSets > MAX_CACHE_SIZE) {
         printf("error: cache must be no larger than %d blocks\n", MAX_CACHE_SIZE);
         exit(1);
     }
     if (blockSize > MAX_BLOCK_SIZE) {
         printf("error: blocks must be no larger than %d words\n", MAX_BLOCK_SIZE);
         exit(1);
     }
     if (!is_power_of_2(blockSize)) {
         printf("warning: blockSize %d is not a power of 2\n", blockSize);
     }
     if (!is_power_of_2(numSets)) {
         printf("warning: numSets %d is not a power of 2\n", numSets);
     }
     printf("Simulating a cache with %d total lines; each line has %d words\n",
         numSets * blocksPerSet, blockSize);
     printf("Each set in the cache contains %d lines; there are %d sets\n",
         blocksPerSet, numSets);
 
     /********************* Initialize Cache *********************/
 
     cache.blockSize = blockSize;
     cache.numSets = numSets;
     cache.blocksPerSet = blocksPerSet;
 
     for(int i = 0; i < numSets * blocksPerSet; i++){
         blockStruct block;
         block.dirty = 0;
         block.lruLabel = 0;
         block.valid = 0;
         block.tag = 0;
         block.address = 0;
         cache.blocks[i] = block;
     }
 
     return;
 }
 
 
 // Step 1 (Breaking down the addr into tag, set index, block offset)
 
 // Struct for getting the addr
 struct AddressInfo
 {
     int tag;
     int set_index;
     int block_offset;
 
 }; 
 
 // Getting bits based on if it is a block offset, tag, or set index
 int get_bits(int addr, int high, int low) {
     int mask = (1 << (high - low + 1)) - 1;
     return (addr >> low) & mask;
 }
 
 // Breaking down an addr into block offset, tag, or set index
 struct AddressInfo get_Address_Info(int addr, int block_Size, int num_Sets) {
     // block offset bits
     int num_block_offset = log2(block_Size); 
     // set index bits
     int num_set_index = log2(num_Sets);   
 
     struct AddressInfo addr_info; 
     addr_info.block_offset = get_bits(addr, num_block_offset - 1, 0);
     addr_info.set_index = get_bits(addr, num_block_offset + num_set_index - 1, num_block_offset);
     addr_info.tag = get_bits(addr, 15, num_block_offset + num_set_index);
     return addr_info;
 }
 
 
 // Step 2 (Determining if it is a hit or miss) (If it hits return is start_idx + i, if it misses return is -1)
 
 // return 'm' if it misses and 'h' if it hits
 char find_if_it_hit(struct AddressInfo addr_info){
     int set_idx = addr_info.set_index * cache.blocksPerSet;
     char hit = 'm';
     for(int i = 0; i < cache.blocksPerSet; i++){
         if(cache.blocks[set_idx + i].tag == addr_info.tag && cache.blocks[set_idx + i].valid == 1){
             hit = 'h';
         }
     }
     return hit;
 }
 
 // returns the index of the block within a set that has the matching tag and is valid "a hit"
 int find_the_hit_set_idx(struct AddressInfo addr_info){
     int hit_idx = addr_info.set_index * cache.blocksPerSet;
     for(int i = 0; i < cache.blocksPerSet; i++){
         if(cache.blocks[hit_idx + i].tag == addr_info.tag && cache.blocks[hit_idx + i].valid == 1){
             return hit_idx + i;
         }
     }
     // This should never happen
     return 0;
 }
 
 
 
 //Step 3 (Handling hits for both read and write)
 
 // (Terminology)
 
 // set_idx      cache.blocks[cache_idx] is a block 
 // block_idx    cache.blocks[i].data[set_idx] is a word in a block
 
 
 int hit_read(struct AddressInfo addr_info, int addr){
 
     // This is the index for the block in cache that causes a hit
     int hit_idx = find_the_hit_set_idx(addr_info);
 
     // Updates everything (except dirty and data)
     cache.blocks[hit_idx].lruLabel = cache_count;
     cache.blocks[hit_idx].tag = addr_info.tag;
     cache.blocks[hit_idx].valid = 1;
     cache.blocks[hit_idx].address = addr - addr_info.block_offset;
 
     //cache to processor
     printAction(addr, 1, cacheToProcessor);
 
     // return word at the address from the block
     return cache.blocks[hit_idx].data[addr_info.block_offset];
 }
 
 
 int hit_write(struct AddressInfo addr_info, int addr, int write_data){
 
     // This is the index for the block in cache that causes a hit
     int hit_idx = find_the_hit_set_idx(addr_info);
 
     // Updates everything 
     cache.blocks[hit_idx].lruLabel = cache_count;
     cache.blocks[hit_idx].tag = addr_info.tag;
     cache.blocks[hit_idx].valid = 1;
     cache.blocks[hit_idx].address = addr - addr_info.block_offset;
     cache.blocks[hit_idx].dirty = 1;
     cache.blocks[hit_idx].data[addr_info.block_offset] = write_data;
 
     //processor to cache
     printAction(addr, 1, processorToCache);
 
     // return unused integer -1;
     return -1;
 }
 
 
 // Step 4 (Handling Misses)
 
 
     // This is the index at the start of the set that the block belongs to
     // int start_of_set = addr_info.set_index * cache.blocksPerSet;
 
 // Find out if there is an invalid ('y' is a yes, 'n' is a no)
 char is_there_an_invalid(struct AddressInfo addr_info, int start_of_set){
 
     char is_there_invalid = 'n';
 
     for(int i = 0; i < cache.blocksPerSet; i++){
         if(cache.blocks[start_of_set + i].valid == 0){
             is_there_invalid = 'y';
         }
     }
 
     return is_there_invalid;
 }
 
 
 // If there is an invalid block find its index 
 int find_invalid_idx(struct AddressInfo addr_info, int start_of_set){
 
     for(int i = 0; i < cache.blocksPerSet; i++){
         if(cache.blocks[start_of_set + i].valid == 0){
             return start_of_set + i;
         }
     }
 
     return 0;
 }
 
 
 
 // Read the memory into the invalid cache 
 void read_memory_into_invalid_idx(struct AddressInfo addr_info, int addr, int invalid_block_idx){
 
     //This is where to start reading into the block from memory
     int mem_idx = addr - addr_info.block_offset;
 
     //Remember to read in the entire block from memory
     for(int i = 0; i < cache.blockSize; i++){
         cache.blocks[invalid_block_idx].data[i] = mem_access(mem_idx + i, 0, 0);
     }
 
     printAction(addr - addr_info.block_offset, cache.blockSize, memoryToCache);
 }
 
 
 
 // If there is no invalid, use this function to find the block index in the same set with the smallest LRU value
 int find_lru_idx(struct AddressInfo addr_info, int start_of_set){
 
     int min_lru = 500000000;
     int lru_idx = 0;
     for(int i = 0; i < cache.blocksPerSet; i++){
         if(cache.blocks[start_of_set + i].lruLabel < min_lru){
             min_lru = cache.blocks[start_of_set + i].lruLabel;
             lru_idx = start_of_set + i;
         }
     }
 
     return lru_idx;
 }
 
 // Evict the lru block setting it to invalid and setting dirty == 0
 void evict_lru_block(struct AddressInfo addr_info, int lru_idx){
 
     if(cache.blocks[lru_idx].dirty == 0){
         printAction(cache.blocks[lru_idx].address, cache.blockSize, cacheToNowhere);
 
     } else if(cache.blocks[lru_idx].dirty == 1){
         for(int i = 0; i < cache.blockSize; i++){
             mem_access(cache.blocks[lru_idx].address + i, 1, cache.blocks[lru_idx].data[i]);
         }
         printAction(cache.blocks[lru_idx].address, cache.blockSize, cacheToMemory);
     }
 
     cache.blocks[lru_idx].address = 0;
     cache.blocks[lru_idx].dirty = 0;
     cache.blocks[lru_idx].tag = 0;
     cache.blocks[lru_idx].valid = 0;
 }
 
 
 void read_memory_into_lru_block(struct AddressInfo addr_info, int addr, int lru_idx){
 
     //This is where to start reading into the block from memory
     int mem_idx = addr - addr_info.block_offset;
 
     //Remember to read in the entire block from memory
     for(int i = 0; i < cache.blockSize; i++){
         cache.blocks[lru_idx].data[i] = mem_access(mem_idx + i, 0, 0);
     }
 
     printAction(addr - addr_info.block_offset, cache.blockSize, memoryToCache);
 
 }
 
 
 int miss_read(struct AddressInfo addr_info, int addr){
 
     // This gives the starting index of the set in cache.block[]
     int start_of_set = addr_info.set_index * cache.blocksPerSet;
 
     // First find if there is an invalid block
     char invalid_exists = is_there_an_invalid(addr_info, start_of_set);
 
     if(invalid_exists == 'y'){
         int invalid_idx = find_invalid_idx(addr_info, start_of_set);
         read_memory_into_invalid_idx(addr_info, addr, invalid_idx);
 
         cache.blocks[invalid_idx].address = addr - addr_info.block_offset;
         cache.blocks[invalid_idx].dirty = 0;
         cache.blocks[invalid_idx].lruLabel = cache_count;
         cache.blocks[invalid_idx].tag = addr_info.tag;
         cache.blocks[invalid_idx].valid = 1;
 
         printAction(addr, 1, cacheToProcessor);
 
         return cache.blocks[invalid_idx].data[addr_info.block_offset];
         
     } else if(invalid_exists == 'n'){
         int lru_idx = find_lru_idx(addr_info, start_of_set);
         evict_lru_block(addr_info, lru_idx);
         read_memory_into_lru_block(addr_info, addr, lru_idx);
 
         cache.blocks[lru_idx].address = addr - addr_info.block_offset;
         cache.blocks[lru_idx].dirty = 0;
         cache.blocks[lru_idx].lruLabel = cache_count;
         cache.blocks[lru_idx].tag = addr_info.tag;
         cache.blocks[lru_idx].valid = 1;
 
         printAction(addr, 1, cacheToProcessor);
 
         return cache.blocks[lru_idx].data[addr_info.block_offset];
 
     } else {
         return 0;
     }
 }
 
 
 int miss_write(struct AddressInfo addr_info, int addr, int write_data){
 
     // This gives the starting index of the set in cache.block[]
     int start_of_set = addr_info.set_index * cache.blocksPerSet;
 
     // First find if there is an invalid block
     char invalid_exists = is_there_an_invalid(addr_info, start_of_set);
 
     if(invalid_exists == 'y'){
         int invalid_idx = find_invalid_idx(addr_info, start_of_set);
         read_memory_into_invalid_idx(addr_info, addr, invalid_idx);
 
         cache.blocks[invalid_idx].address = addr - addr_info.block_offset;
         cache.blocks[invalid_idx].dirty = 1;
         cache.blocks[invalid_idx].lruLabel = cache_count;
         cache.blocks[invalid_idx].tag = addr_info.tag;
         cache.blocks[invalid_idx].valid = 1;
 
 
         printAction(addr, 1, processorToCache);
 
         cache.blocks[invalid_idx].data[addr_info.block_offset] = write_data;
         
     } else if(invalid_exists == 'n'){
         int lru_idx = find_lru_idx(addr_info, start_of_set);
         evict_lru_block(addr_info, lru_idx);
         read_memory_into_lru_block(addr_info, addr, lru_idx);
 
         cache.blocks[lru_idx].address = addr - addr_info.block_offset;
         cache.blocks[lru_idx].dirty = 1;
         cache.blocks[lru_idx].lruLabel = cache_count;
         cache.blocks[lru_idx].tag = addr_info.tag;
         cache.blocks[lru_idx].valid = 1;
 
         printAction(addr, 1, processorToCache);
 
         cache.blocks[lru_idx].data[addr_info.block_offset] = write_data;
 
     } 
 
     return 0;
 }
 
 
 
 
 
 /*
  * Access the cache. This is the main part of the project,
  * and should call printAction as is appropriate.
  * It should only call mem_access when absolutely necessary.
  * addr is a 16-bit LC2K word address.
  * write_flag is 0 for reads (fetch/lw) and 1 for writes (sw).
  * write_data is a word, and is only valid if write_flag is 1.
  * The return of mem_access is undefined if write_flag is 1.
  * Thus the return of cache_access is undefined if write_flag is 1.
  */
 int cache_access(int addr, int write_flag, int write_data){

    ++cache_count;

     // Step 1 (Getting the addr info)
     struct AddressInfo addr_info = get_Address_Info(addr, cache.blockSize, cache.numSets);
 
     // Step 2 (Finding if it hit or miss)
     // miss returns a -1
     // hit returns a non -1
     char did_it_hit = find_if_it_hit(addr_info);
 
 
     if(did_it_hit == 'h'){
 
         if(write_flag == 0){
             return hit_read(addr_info, addr);
         } else {
             return hit_write(addr_info, addr, write_data);
         }
 
     } else if (did_it_hit == 'm'){
 
         if(write_flag == 0){
             return miss_read(addr_info, addr);
         } else {
             return miss_write(addr_info, addr, write_data);
         }
     } else {
         return 0;
     }
 
 
 }
 
 
 /*
  * print end of run statistics like in the spec. **This is not required**,
  * but is very helpful in debugging.
  * This should be called once a halt is reached.
  * DO NOT delete this function, or else it won't compile.
  * DO NOT print $$$ in this function
  */
 void printStats(void)
 {
     printf("End of run statistics:\n");
     return;
 }
 
 /*
  * Log the specifics of each cache action.
  *
  *DO NOT modify the content below.
  * address is the starting word address of the range of data being transferred.
  * size is the size of the range of data being transferred.
  * type specifies the source and destination of the data being transferred.
  *  -    cacheToProcessor: reading data from the cache to the processor
  *  -    processorToCache: writing data from the processor to the cache
  *  -    memoryToCache: reading data from the memory to the cache
  *  -    cacheToMemory: evicting cache data and writing it to the memory
  *  -    cacheToNowhere: evicting cache data and throwing it away
  */
 void printAction(int address, int size, enum actionType type)
 {
     printf("$$$ transferring word [%d-%d] ", address, address + size - 1);
 
     if (type == cacheToProcessor) {
         printf("from the cache to the processor\n");
     }
     else if (type == processorToCache) {
         printf("from the processor to the cache\n");
     }
     else if (type == memoryToCache) {
         printf("from the memory to the cache\n");
     }
     else if (type == cacheToMemory) {
         printf("from the cache to the memory\n");
     }
     else if (type == cacheToNowhere) {
         printf("from the cache to nowhere\n");
     }
     else {
         printf("Error: unrecognized action\n");
         exit(1);
     }
 
 }
 
 /*
  * Prints the cache based on the configurations of the struct
  * This is for debugging only and is not graded, so you may
  * modify it, but that is not recommended.
  */
 void printCache(void)
 {
     int blockIdx;
     int decimalDigitsForWaysInSet = (cache.blocksPerSet == 1) ? 1 : (int)ceil(log10((double)cache.blocksPerSet));
     printf("\ncache:\n");
     for (int set = 0; set < cache.numSets; ++set) {
         printf("\tset %i:\n", set);
         for (int block = 0; block < cache.blocksPerSet; ++block) {
             blockIdx = set * cache.blocksPerSet + block;
             if(cache.blocks[set * cache.blocksPerSet + block].valid) {
                 printf("\t\t[ %0*i ] : ( V:T | D:%c | LRU:%-*i | T:%i )\n\t\t%*s{",
                     decimalDigitsForWaysInSet, block,
                     (cache.blocks[blockIdx].dirty) ? 'T' : 'F',
                     decimalDigitsForWaysInSet, cache.blocks[blockIdx].lruLabel,
                     cache.blocks[blockIdx].tag,
                     7+decimalDigitsForWaysInSet, "");
                 for (int index = 0; index < cache.blockSize; ++index) {
                     printf(" 0x%08X", cache.blocks[blockIdx].data[index]);
                 }
                 printf(" }\n");
             }
             else {
                 printf("\t\t[ %0*i ] : ( V:F )\n\t\t%*s{     }\n", decimalDigitsForWaysInSet, block, 7+decimalDigitsForWaysInSet, "");
             }
         }
     }
     printf("end cache\n");
 }
 