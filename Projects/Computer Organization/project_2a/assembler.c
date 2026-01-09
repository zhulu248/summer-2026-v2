/**
 * Project 1
 * Assembler code fragment for LC-2K
 */

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

//Every LC2K file will contain less than 1000 lines of assembly.
#define MAXLINELENGTH 1000
#define MAXNUMLINES 66000

int readAndParse(FILE *, char *, char *, char *, char *, char *);
static void checkForBlankLinesInCode(FILE *inFilePtr);
static inline int isNumber(char *);
static inline void printHexToFile(FILE *, int);



//P2A

//Part 1
//The offset for things in TEXT is current_line - 0
//The offset for things in DATA is current_line - data_start

//Task 1 (data_start - 0 = TEXT length) 
int find_Data_start(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2){

    int line_count = 0;
    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){
        
        if(strcmp(opcode, ".fill") == 0){
            return line_count;
        } 
        line_count++;
    }

    rewind(inFilePtr);

    //If a -1 is returned then there are no .fill (no Data Section)
    return -1;
}




//Part 2

//IMPORTANT NOTE!!!! (Must initialize struct Label_def *label_definitions[] to NULL before using these functions)


//Creating an array of Label_Definitions (name, type, offset, and scope)
struct Label_def {
    char name[20];
    char type; // (T/D/U)
    char scope; //(G/L)
    int offset;
};

//Helper Functions

//True if uppercase, False if lowercase
bool uppercase_check(char *label){
    if(label[0] < 'a'){
        return true;
    }
    return false;
}

//Checks if the label is already in label_definitions (use this for pass 2)
bool already_exists(char *label, struct Label_def *label_definitions[]){
    int i = 0;
    while(label_definitions[i] != NULL){
        if(strcmp(label, label_definitions[i]->name) == 0){
            return true;
        }
        i++;
    }
    return false;
}

//Offset Calculator For a Line
int find_offset(int line_num, int data_start){

    //Case 1 line is in TEXT
    if(line_num < data_start){
        return (line_num - 0);
    }
    //Case 2 line is in DATA
    if(line_num >= data_start){
        return (line_num - data_start);
    }
    return -1;
}

//Initializing a Label_def and adding it to label_definitions[]
void add_Label_def(char *label, struct Label_def *label_definitions[], int data_start, int line_count, int pass){

    struct Label_def *new = malloc(sizeof(struct Label_def));
    if (!new) {
        perror("Memory allocation failed");
        exit(1);
    }

    //Defines the label's name
    strncpy(new->name, label, sizeof(new->name) - 1);
    new->name[sizeof(new->name) - 1] = '\0';  

    //Defines label's type 
    if(pass == 1){
        if(line_count < data_start){
            new->type = 'T';
        } else {
            new->type = 'D';
        } 
    } else if(pass == 2){
        new->type = 'U';
    }
    

    //Defines label's offset
    new->offset = find_offset(line_count, data_start);
    if (new->type == 'U'){
        new->offset = 0;
    }

    //Defines the label's scope (global or local)
    if(uppercase_check(label)){
        new->scope = 'G';
    } else {
        new->scope = 'L';
    }


    //Adding the label to the end of label_definitions[]
    int i = 0;
    while(label_definitions[i] != NULL){
        i++;
    }

    label_definitions[i] = new;
}

//Pass 1 (Getting the labels at the beginning of the lines) //here symbol is label
void first_Pass(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2, 
                struct Label_def *label_definitions[], int data_start){

    int line_count = 0;

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){
        if(label[0] != '\0'){
            add_Label_def(label, label_definitions, data_start, line_count, 1);
        } 
        line_count++;
    }

    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}


//Pass 1 (Getting the labels used in .fill, lw, sw) //here symbol is arg2 if lw/sw and arg0 if .fill
void second_Pass(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2, 
                struct Label_def *label_definitions[], int data_start){

    int line_count = 0;

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){

        if((strcmp(opcode, "lw") == 0) || (strcmp(opcode, "sw") == 0)){

            if(!(isNumber(arg2))){
                if(!(already_exists(arg2, label_definitions))){

                    add_Label_def(arg2, label_definitions, data_start, line_count, 2);
                }
            }

        } else if((strcmp(opcode, ".fill") == 0)){
            
            if(!(isNumber(arg0))){
                if(!(already_exists(arg0, label_definitions))){

                    add_Label_def(arg0, label_definitions, data_start, line_count, 2);
                }
            }

        }

        line_count++;
    }
        
    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}



//Error Checkers, Use after TASK 2

//Check for Undefined Local Variables
void check_local_undefined(struct Label_def *label_definitions[]){

    int i = 0;
    while(label_definitions[i] != NULL){
        if(label_definitions[i]->scope == 'L'){
            if(label_definitions[i]->type == 'U'){
                exit(1);
            }
        }
        i++;
    }    
}


//Check for Undefined Local Variables
void check_beq_undefined(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2, 
                        struct Label_def *label_definitions[]){

    rewind(inFilePtr);

    //creating an array of beq labels (non-number)
    char *beq_labels[MAXLINELENGTH] = {NULL};

    int count = 0;
    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){
        if(strcmp(opcode, "beq") == 0 && !(isNumber(arg2))){
                beq_labels[count] = strdup(arg2);
                count++;
            
        } 
    }

    int i = 0;
    while(beq_labels[i] != NULL){
        if(already_exists(beq_labels[i], label_definitions)){
            //Check that the label is defined
            for(int j = 0; j < MAXLINELENGTH; j++){
                if(label_definitions[j] != NULL){
                    if(strcmp(label_definitions[j]->name, beq_labels[i]) == 0){
                        if(label_definitions[j]->type == 'U'){
                            exit(1);
                        }
                    }
                }
            }
        } else {
            //This is an undefined label
            exit(1);
        }
        i++;
    }

    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}               


//Check for Duplicates
void check_duplicates(struct Label_def *label_definitions[]){

    //Getting the size of label_definitions[]
    int size = 0;
    while(label_definitions[size] != NULL){
        size++;
    }

    for(int i = 0; i < size; i++){
        for(int j = 0; j < i; j++){
            if(strcmp(label_definitions[i]->name, label_definitions[j]->name) == 0){
                exit(1);
            }
        }
    }

}

//Check for out of bound offset fields
void check_offset(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2){

    //Note arg2 is the offset for lw/sw/beq and arg0 is the offset for .fill

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){

        if((strcmp(opcode, "lw") == 0) || (strcmp(opcode, "sw") == 0) || (strcmp(opcode, "beq") == 0)){
            if(isNumber(arg2)){
                int offset = atoi(arg2);
                if(-32768 > offset || offset > 32767){
                    exit(1);
                }
            } 
        } else if((strcmp(opcode, ".fill") == 0)){
            if(isNumber(arg0)){
                int offset = atoi(arg0);
                if(-32768 > offset || offset > 32767){
                    exit(1);
                }
            }
        }
    }
        
    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr); 
}


//Check that all the opcodes are valid
void check_opcodes(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2){

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){

        if((strcmp(opcode, "add") != 0) && (strcmp(opcode, "nor") != 0) && (strcmp(opcode, "lw") != 0) &&
           (strcmp(opcode, "sw") != 0)  && (strcmp(opcode, "beq") != 0) && (strcmp(opcode, "jalr") != 0) &&
           (strcmp(opcode, "halt") != 0) && strcmp(opcode, "noop") != 0 && strcmp(opcode, ".fill") != 0){

                exit(1);

        } 
    }
        
    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}

//Check that all registers are valid
void check_registers(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2){

    //Note arg2 is the label for lw/sw and arg0 is the label for .fill

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){

        if((strcmp(opcode, "add") == 0) || (strcmp(opcode, "nor") == 0)){
            if(isNumber(arg0) && isNumber(arg1) && isNumber(arg2)){
                int arg_0 = atoi(arg0); int arg_1 = atoi(arg1); int arg_2 = atoi(arg2);
                if(arg_0 < 0 || arg_0 > 7 || arg_1 < 0 || arg_1 > 7 || arg_2 < 0 || arg_2 >7){
                    exit(1);
                }
            } else {
                exit(1);
            }
        } else if((strcmp(opcode, "lw") == 0) || (strcmp(opcode, "sw") == 0) ||
                  (strcmp(opcode, "beq") == 0) || (strcmp(opcode, "jalr") == 0)){
            if(isNumber(arg0) && isNumber(arg1)){
                int arg_0 = atoi(arg0); int arg_1 = atoi(arg1);
                if(arg_0 < 0 || arg_0 > 7 || arg_1 < 0 || arg_1 > 7){
                    exit(1);
                }
            } else {
                exit(1);
            }
        }
    }
        
    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}



//TASK 3 (Create Labels_used) This will be used for creating the relocation table
//IMPORTANT: Initialize used_labels[] to NULL

struct Label_used {
    char name[20];
    char type; // (T/D)
    char opcode[10];
    int offset;
};


//Initializing a Label_used and adding it to used_labels[]
void add_Label_used(char *label, char *opcode, struct Label_used *used_labels[], int data_start, int line_count){

    struct Label_used *new = malloc(sizeof(struct Label_used));
    if (!new) {
        perror("Memory allocation failed");
        exit(1);
    }

    //Defines the label's name
    strncpy(new->name, label, sizeof(new->name) - 1);
    new->name[sizeof(new->name) - 1] = '\0';  

    //Defines label's type 
    if(line_count < data_start){
        new->type = 'T';
    } else {
        new->type = 'D';
    } 

    //Defines label's opcode
    strncpy(new->opcode, opcode, sizeof(new->opcode) - 1);
    new->opcode[sizeof(new->opcode) - 1] = '\0';  

    //Defines label's offset
    new->offset = find_offset(line_count, data_start);

    //Adding the label to the end of used_labels[]
    int i = 0;
    while(used_labels[i] != NULL){
        i++;
    }
    used_labels[i] = new;
}

//Third Pass
void third_Pass(FILE *inFilePtr, char *label, char *opcode, char *arg0, char *arg1, char *arg2, 
                struct Label_used *used_labels[], int data_start){
    
    int line_count = 0;

    //Note arg2 is the label for lw/sw and arg0 is the label for .fill

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){

        if((strcmp(opcode, "lw") == 0) || (strcmp(opcode, "sw") == 0)){

            if(!(isNumber(arg2))){
                add_Label_used(arg2, opcode, used_labels, data_start, line_count);
            }
            

        } else if((strcmp(opcode, ".fill") == 0)){
            
            if(!(isNumber(arg0))){
                add_Label_used(arg0, opcode, used_labels, data_start, line_count);
            }

        }

        line_count++;
    }
        
    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}


//Creates an array of labels and checks for duplicate labels
void setLabels(FILE *inFilePtr, char *label, char *opcode, char *arg0,
    char *arg1, char *arg2, char *labels[])
{
    int line_count = 0;
    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){
        if(label[0] != '\0'){
            labels[line_count] = strdup(label);
        } 
        line_count++; 
    }

    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}


//(Functions for Pass 2)

int get_regA(char *arg0, char *labels[]){
    int regA = atoi(arg0); 
    regA = (regA & 0b111) << 19;
    return regA;
}

int get_regB(char *arg1, char *labels[]){
    int regB = atoi(arg1);
    regB = (regB & 0b111) << 16;
    return regB;
}

int get_destR(char *arg2, char *labels[]){
    int destR = atoi(arg2);
    destR = (destR & 0b111);
    return destR;
}

int get_offset(char *opcode, char *arg2, char *labels[], int line_count){
    
    int offset = 0; 

    //Getting the value for the offset.
    if(isNumber(arg2)){
        offset = atoi(arg2);
    } else {
        bool defined_label = false;

        for(int i = 0; i < MAXLINELENGTH; i++){
            if(labels[i] != NULL){
                if(strcmp(labels[i], arg2) == 0){
                    offset = i;
                    defined_label = true;
                }
            }
        }

        //This ensures that if the offset is an undefined global label, it is set to 0
        if(defined_label == false){
            offset = 0;
        }

        //Updates the offset for beq   
        if(strcmp(opcode, "beq") == 0){
            offset = offset - line_count - 1; 
        }

    }

    //offset is positive
    if(offset >= 0){
        offset = (offset & 0xFFFF);
    }

    //offset is negative
    if(offset < 0){
        offset = -offset;
        offset = ~offset;
        offset = (offset & 0xFFFF);
        offset = offset + 1;
    }

    return offset;
}


void setInstructions(FILE *inFilePtr, char *label, char *opcode, char *arg0,
    char *arg1, char *arg2, int instructions[], char *labels[])    
{
    int line_count = 0;
    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){

        if(strcmp(opcode, "add") == 0){
            int opcode_num = (0 << 22) ; 
            int regA_num = get_regA(arg0, labels);
            int regB_num = get_regB(arg1, labels);
            int destR_num = get_destR(arg2, labels);
            instructions[line_count] = opcode_num + regA_num + regB_num + destR_num;

        } else if(strcmp(opcode, "nor") == 0){
            int opcode_num = (1 << 22);
            int regA_num = get_regA(arg0, labels);
            int regB_num = get_regB(arg1, labels);
            int destR_num = get_destR(arg2, labels);
            instructions[line_count] = opcode_num + regA_num + regB_num + destR_num;

        } else if(strcmp(opcode, "lw") == 0){
            int opcode_num = (2 << 22);
            int regA_num = get_regA(arg0, labels);
            int regB_num = get_regB(arg1, labels);
            int offset_num = get_offset(opcode, arg2, labels, line_count);
            instructions[line_count] = opcode_num + regA_num + regB_num + offset_num;

        } else if(strcmp(opcode, "sw") == 0){
            int opcode_num = (3 << 22);
            int regA_num = get_regA(arg0,labels);
            int regB_num = get_regB(arg1, labels);
            int offset_num = get_offset(opcode, arg2, labels, line_count);
            instructions[line_count] = opcode_num + regA_num + regB_num + offset_num;

        } else if(strcmp(opcode, "beq") == 0){
            int opcode_num = (4 << 22);
            int regA_num = get_regA(arg0, labels);
            int regB_num = get_regB(arg1, labels);
            int offset_num = get_offset(opcode, arg2, labels, line_count);
            instructions[line_count] = opcode_num + regA_num + regB_num + offset_num;

        } else if(strcmp(opcode, "jalr") == 0){
            int opcode_num = (5 << 22);
            int regA_num = get_regA(arg0, labels);
            int regB_num = get_regB(arg1, labels);
            instructions[line_count] = opcode_num + regA_num + regB_num;

        } else if(strcmp(opcode, "halt") == 0){
            int opcode_num = (6 << 22);
            instructions[line_count] = opcode_num;

        } else if(strcmp(opcode, "noop") == 0){
            int opcode_num = (7 << 22);
            instructions[line_count] = opcode_num;

        } else if((strcmp(opcode, ".fill") == 0)) { 

            
            if(isNumber(arg0)){
                instructions[line_count] = atoi(arg0);
        
            } else { 
                
                //This is if the label is undefined
                instructions[line_count] = 0;

                //This is if the label is defined
                for(int i = 0; i < MAXLINELENGTH; i++){
                    if(labels[i] != NULL){
                        if(strcmp(labels[i], arg0) == 0){
                            instructions[line_count] = i;
                            
                        }
                    }
                }
            }
        }

        line_count++; 

    }

    //Note you need to rewind the inFilePtr after calling this function
    rewind(inFilePtr);
}



//These are the functions used for printing out everything

// Prints the Header to the file
static inline void 
printHeaderToFile(FILE *outFilePtr, int text_size, int data_size, int symbol_size, int relocation_size) {
    fprintf(outFilePtr, "%d %d %d %d\n", text_size, data_size, symbol_size, relocation_size);
}

// Prints the Text and Data to the file
static inline void 
print_Text_Data_ToFile(FILE *outFilePtr, int instructions[]) {
    int i = 0;
    while(instructions[i] != 20000000 && i < MAXLINELENGTH){
        printHexToFile(outFilePtr, instructions[i]);
        i++;
    }
}

// Prints Symbol Table to the file (You need to make a symbol table before using this function)
static inline void 
print_Symbol_Table_ToFile(FILE *outFilePtr, struct Label_def *symbol_table[]) {
    int i = 0;
    while(symbol_table[i] != NULL && i < MAXLINELENGTH){   
        fprintf(outFilePtr, "%s %c %d\n", symbol_table[i]->name, symbol_table[i]->type, symbol_table[i]->offset);
        i++;
    }
}

// Prints Relocation Table to the file (You need to make a symbol table before using this function)
static inline void 
print_Relocation_Table_ToFile(FILE *outFilePtr, struct Label_used *relocation_table[]) {
    int i = 0;
    while(relocation_table[i] != NULL && i < MAXLINELENGTH){   
        fprintf(outFilePtr, "%d %s %s\n", relocation_table[i]->offset, relocation_table[i]->opcode, relocation_table[i]->name);
        i++;
    }
}


int
main(int argc, char **argv)
{
    char *inFileString, *outFileString;
    FILE *inFilePtr, *outFilePtr;
    char label[MAXLINELENGTH], opcode[MAXLINELENGTH], arg0[MAXLINELENGTH],
            arg1[MAXLINELENGTH], arg2[MAXLINELENGTH];

    if (argc != 3) {
        printf("error: usage: %s <assembly-code-file> <machine-code-file>\n",
            argv[0]);
        exit(1);
    }

    inFileString = argv[1];
    outFileString = argv[2];

    inFilePtr = fopen(inFileString, "r");
    if (inFilePtr == NULL) {
        printf("error in opening %s\n", inFileString);
        exit(1);
    }

    // Check for blank lines in the middle of the code.
    checkForBlankLinesInCode(inFilePtr);

    outFilePtr = fopen(outFileString, "w");
    if (outFilePtr == NULL) {
        printf("error in opening %s\n", outFileString);
        exit(1);
    }


    // (This is the implementation of task 1) (Finding where the data section starts)
    int data_start = find_Data_start(inFilePtr, label, opcode, arg0, arg1, arg2);


    // (This is the implementation of task 2) (Getting the information for the Symbol Table)
    struct Label_def *label_definitions[MAXLINELENGTH] = {NULL};

    rewind(inFilePtr);
    first_Pass(inFilePtr, label, opcode, arg0, arg1, arg2, label_definitions, data_start);

    rewind(inFilePtr);
    second_Pass(inFilePtr, label, opcode, arg0, arg1, arg2, label_definitions, data_start);

    
    // (These are the checks used after task 2)
    check_local_undefined(label_definitions);  
    check_beq_undefined(inFilePtr, label, opcode, arg0, arg1, arg2, label_definitions);
    check_duplicates(label_definitions);
    check_offset(inFilePtr, label, opcode, arg0, arg1, arg2);
    check_opcodes(inFilePtr, label, opcode, arg0, arg1, arg2);
    check_registers(inFilePtr, label, opcode, arg0, arg1, arg2);
  

    // (This is the implementation of task 3) (Getting the information for the Relocation Table)
    struct Label_used *used_labels[MAXLINELENGTH] = {NULL};
    rewind(inFilePtr);
    third_Pass(inFilePtr, label, opcode, arg0, arg1, arg2, used_labels, data_start);


    // (This is the implementation of task 4) (Getting Text and Data)
    char *labels[MAXLINELENGTH] = {NULL};
    setLabels(inFilePtr, label, opcode, arg0, arg1, arg2, labels);
    int instructions[MAXLINELENGTH];
    for(int i = 0; i < MAXLINELENGTH; i++){
        instructions[i] = 20000000;
    }
    setInstructions(inFilePtr, label, opcode, arg0, arg1, arg2, instructions, labels);    


    // (This is the implementation of task 5) (Printing Everything Out)
    //Getting the symbol table
    struct Label_def *symbol_table[MAXLINELENGTH] = {NULL};
    int symbol_index = 0;
    for(int i = 0; i < MAXLINELENGTH; i++){
        if(label_definitions[i] != NULL){
            if(label_definitions[i]->scope == 'G'){
                symbol_table[symbol_index] = label_definitions[i];
                symbol_index++;
            }
        }
    }


    //Getting the relocation table
    struct Label_used *relocation_table[MAXLINELENGTH] = {NULL};
    for(int j = 0; j < MAXLINELENGTH; j++){
        if(used_labels[j] != NULL){
            relocation_table[j] = used_labels[j];
        }
    }
    


    //Getting the sizes
    int text_size = 0;
    int data_size = 0;
    int symbol_size = 0;
    int relocation_size = 0;

    rewind(inFilePtr);

    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){
        if (strcmp(opcode, ".fill") != 0){
           text_size++;
        } else if(strcmp(opcode, ".fill") == 0){
            data_size++;
        }
    }

    rewind(inFilePtr);

    for(int i = 0; i < MAXLINELENGTH; i++){
        if(symbol_table[i] != NULL){
            symbol_size++;
        }
    }

    for(int i = 0; i < MAXLINELENGTH; i++){
        if(relocation_table[i] != NULL){
            relocation_size++;
        }
    }


    //Printing out Header
    printHeaderToFile(outFilePtr, text_size, data_size, symbol_size, relocation_size);
    //Printing out Text/Data
    print_Text_Data_ToFile(outFilePtr, instructions);
    //Printing out Symbol Table
    print_Symbol_Table_ToFile(outFilePtr, symbol_table);
    //Printing out Relocation Table
    print_Relocation_Table_ToFile(outFilePtr, relocation_table);

    return(0);
}















// Returns non-zero if the line contains only whitespace.
static int lineIsBlank(char *line) {
    char whitespace[4] = {'\t', '\n', '\r', ' '};
    int nonempty_line = 0;
    for(int line_idx=0; line_idx < strlen(line); ++line_idx) {
        int line_char_is_whitespace = 0;
        for(int whitespace_idx = 0; whitespace_idx < 4; ++ whitespace_idx) {
            if(line[line_idx] == whitespace[whitespace_idx]) {
                line_char_is_whitespace = 1;
                break;
            }
        }
        if(!line_char_is_whitespace) {
            nonempty_line = 1;
            break;
        }
    }
    return !nonempty_line;
}

// Exits 2 if file contains an empty line anywhere other than at the end of the file.
// Note calling this function rewinds inFilePtr.
static void checkForBlankLinesInCode(FILE *inFilePtr) {
    char line[MAXLINELENGTH];
    int blank_line_encountered = 0;
    int address_of_blank_line = 0;
    rewind(inFilePtr);

    for(int address = 0; fgets(line, MAXLINELENGTH, inFilePtr) != NULL; ++address) {
        // Check for line too long
        if (strlen(line) >= MAXLINELENGTH-1) {
            printf("error: line too long\n");
            exit(1);
        }

        // Check for blank line.
        if(lineIsBlank(line)) {
            if(!blank_line_encountered) {
                blank_line_encountered = 1;
                address_of_blank_line = address;
            }
        } else {
            if(blank_line_encountered) {
                printf("Invalid Assembly: Empty line at address %d\n", address_of_blank_line);
                exit(2);
            }
        }
    }
    rewind(inFilePtr);
}


/*
* NOTE: The code defined below is not to be modifed as it is implimented correctly.
*/

/*
 * Read and parse a line of the assembly-language file.  Fields are returned
 * in label, opcode, arg0, arg1, arg2 (these strings must have memory already
 * allocated to them).
 *
 * Return values:
 *     0 if reached end of file
 *     1 if all went well
 *
 * exit(1) if line is too long.
 */
int
readAndParse(FILE *inFilePtr, char *label, char *opcode, char *arg0,
    char *arg1, char *arg2)
{
    char line[MAXLINELENGTH];
    char *ptr = line;

    /* delete prior values */
    label[0] = opcode[0] = arg0[0] = arg1[0] = arg2[0] = '\0';

    /* read the line from the assembly-language file */
    if (fgets(line, MAXLINELENGTH, inFilePtr) == NULL) {
	/* reached end of file */
        return(0);
    }

    /* check for line too long */
    if (strlen(line) == MAXLINELENGTH-1) {
	printf("error: line too long\n");
	exit(1);
    }

    // Ignore blank lines at the end of the file.
    if(lineIsBlank(line)) {
        return 0;
    }

    /* is there a label? */
    ptr = line;
    if (sscanf(ptr, "%[^\t\n ]", label)) {
	/* successfully read label; advance pointer over the label */
        ptr += strlen(label);
    }

    /*
     * Parse the rest of the line.  Would be nice to have real regular
     * expressions, but scanf will suffice.
     */
    sscanf(ptr, "%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]",
        opcode, arg0, arg1, arg2);

    return(1);
}

static inline int
isNumber(char *string)
{
    int num;
    char c;
    return((sscanf(string, "%d%c",&num, &c)) == 1);
}


// Prints a machine code word in the proper hex format to the file
static inline void 
printHexToFile(FILE *outFilePtr, int word) {
    fprintf(outFilePtr, "0x%08X\n", word);
}
