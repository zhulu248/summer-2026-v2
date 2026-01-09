/*
 * Project 1
 * EECS 370 LC-2K Instruction-level simulator
 *
 * Make sure to NOT modify printState or any of the associated functions
 */

 #include <stdbool.h>
 #include <stdlib.h>
 #include <stdint.h>
 #include <stdio.h>
 #include <string.h>
 
 //DO NOT CHANGE THE FOLLOWING DEFINITIONS 
 
 // Machine Definitions
 #define MEMORYSIZE 65536 /* maximum number of words in memory (maximum number of lines in a given file)*/
 #define NUMREGS 8 /*total number of machine registers [0,7]*/
 
 // File Definitions
 #define MAXLINELENGTH 1000 /* MAXLINELENGTH is the max number of characters we read */
 
 typedef struct 
 stateStruct {
     int pc;
     int mem[MEMORYSIZE];
     int reg[NUMREGS];
     int numMemory;
 } stateType;

 extern void cache_init(int blockSize, int numSets, int blocksPerSet);
 extern int cache_access(int addr, int write_flag, int write_data);
 extern void printStats();
 static stateType state;
 static int num_mem_accesses = 0;
 int mem_access(int addr, int write_flag, int write_data) {
     ++num_mem_accesses;
     if (write_flag) {
         state.mem[addr] = write_data;
            if(state.numMemory <= addr) {
                state.numMemory = addr + 1;
            }
        }
        return state.mem[addr];
 }
    
 int get_num_mem_accesses(){
     return num_mem_accesses;
 }

 // Global variable (use this when finding LRU)
 int instruction_count = 0;
    
 void printState(stateType *);
    
 static inline int convertNum(int32_t);
 
 
 //Function for Extracting the Opcode
 int get_operation(int instruction){
     int operation = (instruction & 0x01C00000) >> 22;
     return operation;
 }
 
 //Function for Extracting regA
 int get_regA(int instruction){
     int register_A = (instruction & 0x00380000) >> 19;
     return register_A;
 }
 
 //Function for Extracting regB
 int get_regB(int instruction){
     int register_B = (instruction & 0x00070000) >> 16;
     return register_B;
 }
 
 //Function for Extracting dest_Reg
 int get_dest_reg(int instruction){
     int destination_register = (instruction & 0x00000007);
     return destination_register;
 }
 
 //Function for Extracting offset
 int get_offset(int instruction){
     int sixteen_bit_offset = (instruction & 0xFFFF);
     int thirty_two_bit_offset = convertNum(sixteen_bit_offset);
     return thirty_two_bit_offset;
 }
 
 
 int
 main(int argc, char **argv)
 {
     char line[MAXLINELENGTH];
     FILE *filePtr;
 
     if (argc != 5) {
         printf("error: usage: %s <machine-code file>\n", argv[0]);
         exit(1);
     }

 
     filePtr = fopen(argv[1], "r");
     if (filePtr == NULL) {
         printf("error: can't open file %s , please ensure you are providing the correct path", argv[1]);
         perror("fopen");
         exit(2);
     }
 
 
     /* read the entire machine-code file into memory */
     for (state.numMemory=0; fgets(line, MAXLINELENGTH, filePtr) != NULL; state.numMemory++) {
             if (state.numMemory >= MEMORYSIZE) {
                   fprintf(stderr, "exceeded memory size\n");
                   exit(2);
             }
             if (sscanf(line, "%x", state.mem+state.numMemory) != 1) {
                   fprintf(stderr, "error in reading address %d\n", state.numMemory);
                   exit(2);
             }
             //printf("memory[%d]=0x%08X\n", state.numMemory, state.mem[state.numMemory]);
     }

     //Initializing the cache using blockSizeInWords numberOfSets blocksPerSet
     int blockSizeInWords = atoi(argv[2]);
     int numberOfSets = atoi(argv[3]);
     int blocksPerSet = atoi(argv[4]);
    
     cache_init(blockSizeInWords, numberOfSets, blocksPerSet);
 
     //Set all of the registers to 0 at the beginning
     for(int i = 0; i < 8; i++){
         state.reg[i] = 0;
     }
 
     //Set up to the ptr to state
     stateType *statePtr;
     statePtr = &state;
 
     //Variables needed for extraction of info from memory (Step 1)
     int opcode = 0;
     int regA = 0;
     int regB = 0;
     int destReg = 0;
     int offset = 0;
     
 
     //Setting the pc equal to 0 (Step 2)
     state.pc = 0; 
 
  
     //Your code ends here! 
     while(true){
 
         //get the operation
         opcode = get_operation(cache_access(state.pc, 0, 0));
 
         //increment the instruction count
         instruction_count++; 
        
         
         //check the operation
         if(opcode == 0){        // add (destReg gets updated, pc++)
             //printState(statePtr);
             regA = get_regA(state.mem[state.pc]);
             regB = get_regB(state.mem[state.pc]);
             destReg = get_dest_reg(state.mem[state.pc]);
             state.reg[destReg] = state.reg[regA] + state.reg[regB];
             state.pc++;
         } else if(opcode == 1){ // nor (destReg gets updated, pc++)
             //printState(statePtr);
             regA = get_regA(state.mem[state.pc]);
             regB = get_regB(state.mem[state.pc]);
             destReg = get_dest_reg(state.mem[state.pc]);
             state.reg[destReg] = ~(state.reg[regA] | state.reg[regB]);
             state.pc++;
         } else if(opcode == 2){ // lw (updates regB = mem[regA + offset], pc++)
             //printState(statePtr);
             regA = get_regA(cache_access(state.pc, 0, 0));
             regB = get_regB(cache_access(state.pc, 0, 0));
             offset = get_offset(cache_access(state.pc, 0, 0));
             state.reg[regB] = cache_access(state.reg[regA] + offset, 0, 0);
             state.pc++;
         } else if(opcode == 3){ // sw (updates mem[regA + offset] = regB, pc++)
             //printState(statePtr);
             regA = get_regA(cache_access(state.pc, 0, 0));
             regB = get_regB(cache_access(state.pc, 0, 0));
             offset = get_offset(cache_access(state.pc, 0, 0));
             cache_access(state.reg[regA] + offset, 1, state.reg[regB]);
             state.pc++;
         } else if(opcode == 4){ // beq (updates pc = pc + 1 + offset if (regA = regB))
             //printState(statePtr);
             regA = get_regA(state.mem[state.pc]);
             regB = get_regB(state.mem[state.pc]);
             offset = get_offset(state.mem[state.pc]);
             if(state.reg[regA] == state.reg[regB]){
                 state.pc = state.pc + 1 + offset;
             } else {
                 state.pc++;
             }
         } else if(opcode == 5){ // jalr (updates regB = pc + 1, pc = regA)
             //printState(statePtr);
             regA = get_regA(state.mem[state.pc]);
             regB = get_regB(state.mem[state.pc]);
             int temp = state.pc + 1;
             state.reg[regB] = temp;
             state.pc = state.reg[regA];
         } else if(opcode == 6){ // halt
             //SprintState(statePtr);
             state.pc++;
 
             //Print out the final result before breaking
             printf("machine halted\n");
             printf("total of %d instructions executed\n", instruction_count);
             printf("final state of machine:\n");
             printState(statePtr);

             //Printing out the stats
             printStats();
 
             break; 
         } else if(opcode == 7){ // noop
             //printState(statePtr);
             state.pc++;
             //do nothing
         } else {                // no operations match
             exit(1);
         }
 
     }
 
     return(0);
 }
 
 /*
 * DO NOT MODIFY ANY OF THE CODE BELOW. 
 */
 
 void printState(stateType *statePtr) {
     int i;
     printf("\n@@@\nstate:\n");
     printf("\tpc %d\n", statePtr->pc);
     printf("\tmemory:\n");
     for (i=0; i<statePtr->numMemory; i++) {
         printf("\t\tmem[ %d ] 0x%08X\n", i, statePtr->mem[i]);
     }
     printf("\tregisters:\n");
       for (i=0; i<NUMREGS; i++) {
           printf("\t\treg[ %d ] %d\n", i, statePtr->reg[i]);
       }
     printf("end state\n");
 }
 
 // convert a 16-bit number into a 32-bit Linux integer
 static inline int convertNum(int num) 
 {
     return num - ( (num & (1<<15)) ? 1<<16 : 0 );
 }
 
 /*
 * Write any helper functions that you wish down here. 
 */
 
 