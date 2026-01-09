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


//(Functions for Pass 1)
void free_labels(char *labels[]){
    for (int j = 0; j < MAXNUMLINES; j++) {
        free(labels[j]);
    }
}

//Creates an array of labels and checks for duplicate labels
void setLabels(FILE *inFilePtr, char *label, char *opcode, char *arg0,
    char *arg1, char *arg2, char *labels[])
{
    int line_count = 0;
    while(readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) == 1){
        if(label[0] != '\0'){
            labels[line_count] = strdup(label);
            //Check for duplicate labels
            for(int i = 0; i < line_count; i++){
                if(labels[i] != NULL){
                    if(strcmp(labels[i], labels[line_count]) == 0){
                        printf("Error: Duplicate Labels");
                        free_labels(labels);
                        exit(1);
                    }            
                }
            }
        } 
        line_count++; 
    }
}


//(Functions for Pass 2)

int get_regA(char *arg0, char *labels[]){
    int regA = 0; 
    if(isNumber(arg0)){
        regA = atoi(arg0);
    } else { 
        free_labels(labels);
        exit(1); 
    }

    if(0 <= regA && regA <= 7){
        regA = (regA & 0b111) << 19;
    } else { 
        free_labels(labels);
        exit(1); 
    }

    return regA;
}

int get_regB(char *arg1, char *labels[]){
    int regB = 0; 
    if(isNumber(arg1)){
        regB = atoi(arg1);
    } else { 
        free_labels(labels);
        exit(1); 
    }

    if(0 <= regB && regB <= 7){
        regB = (regB & 0b111) << 16;
    } else { 
        free_labels(labels);
        exit(1); 
    }
    return regB;
}

int get_destR(char *arg2, char *labels[]){
    int destR = 0; 
    if(isNumber(arg2)){
        destR = atoi(arg2);
    } else { 
        free_labels(labels);
        exit(1); 
    }

    if(0 <= destR && destR <= 7){
        destR = (destR & 0b111);
    } else { 
        free_labels(labels);
        exit(1); 
    }
    return destR;
}

int get_offset(char *opcode, char *arg2, char *labels[], int line_count){
    
    int offset = 0; 

    //Getting the value for the offset.
    if(isNumber(arg2)){
        offset = atoi(arg2);
    } else {
        bool valid_label = false;

        for(int i = 0; i < MAXNUMLINES; i++){
            if(labels[i] != NULL){
                if(strcmp(labels[i], arg2) == 0){
                    offset = i;
                    valid_label = true;
                }
            }
        }

        //This ensures that if the offset is a label (the label is defined)
        if(valid_label == false){
            free_labels(labels);
            printf("Error: A Label (used as a offset) is undefined");
            exit(1);
        }

        //Updates the offset for beq   
        if(strcmp(opcode, "beq") == 0){
            offset = offset - line_count - 1; 
        }

    }

    if(-32768 > offset || offset > 32767){
        free_labels(labels);
        printf("Error: Offset not in range [-32768, 32767]");
        exit(1);
    }


    //offset is positive
    if(offset >= 0){
        offset = (offset & 0xFFFF);
    }

    //offset is negative
    if(offset < 0){
            
        //First convert to its positive opposite (-1 becomes 1)
        offset = -offset;

        //Flip all the bits
        offset = ~offset;

        //Mask with 0xFFFF
        offset = (offset & 0xFFFF);

        //Add a 1 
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

        } else if((strcmp(opcode, ".fill") == 0)) { //(!!!! Issue, if an undefined label (not number) is in the .fill, issue will occur!)

            bool has_label = false;

            if(isNumber(arg0)){
                instructions[line_count] = atoi(arg0);
                has_label = true; 
            } else { 
                for(int i = 0; i < MAXNUMLINES; i++){
                    if(labels[i] != NULL){
                        if(strcmp(labels[i], arg0) == 0){
                            instructions[line_count] = i;
                            has_label = true;
                        }
                    }
                }
            }

            if(has_label == false){
                free_labels(labels);
                exit(1);
            }


        } else {
            free_labels(labels);
            exit(1);
        }

        line_count++; 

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

    /* here is an example for how to use readAndParse to read a line from
        inFilePtr */
    if (! readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2) ) {
        /* reached end of file */
    }

    /* this is how to rewind the file ptr so that you start reading from the
        beginning of the file */
    rewind(inFilePtr);



    // (Newly Added Pass 1)
    char *labels[MAXNUMLINES] = {NULL};

    // (Creates the set of labels)
    setLabels(inFilePtr, label, opcode, arg0, arg1, arg2, labels);

    // (Rewinds file ptr before Pass 2)
    rewind(inFilePtr);

    // (Newly Added Pass 2)

    //(Create an array of instructions)
    int instructions[MAXNUMLINES];

    for(int i = 0; i < MAXNUMLINES; i++){
        instructions[i] = 20000000;
    } 

    setInstructions(inFilePtr, label, opcode, arg0, arg1, arg2, instructions, labels);    

    //(Printing out the instructions in hexidecimal form)
    int index_instructions = 0;
    while(instructions[index_instructions] != 20000000){
        printHexToFile(outFilePtr, instructions[index_instructions]);
        index_instructions++;
    }


    //(Change this to a function!! You need to free the memory (memory leak) if you exit before completing main()!!!)
    //Freeing the memory for the arrays (labels)
    for (int j = 0; j < MAXNUMLINES; j++) {
        free(labels[j]);
    }

    
    
    // (Unedited)
    /* after doing a readAndParse, you may want to do the following to test the
        opcode */
    if (!strcmp(opcode, "add")) {
        /* do whatever you need to do for opcode "add" */
    }

    /* here is an example of using isNumber. "5" is a number, so this will
       return true */
    if(isNumber("5")) {
        printf("It's a number\n");
    }

    /* here is an example of using printHexToFile. This will print a
       machine code word / number in the proper hex format to the output file */
    //printHexToFile(outFilePtr, 12);
    //printHexToFile(outFilePtr, 32);

    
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
