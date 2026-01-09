/**
 * Project 2
 * LC-2K Linker
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAXSIZE 500
#define MAXLINELENGTH 1000
#define MAXFILES 6

static inline void printHexToFile(FILE *, int);

typedef struct FileData FileData;
typedef struct SymbolTableEntry SymbolTableEntry;
typedef struct RelocationTableEntry RelocationTableEntry;
typedef struct CombinedFiles CombinedFiles;

struct SymbolTableEntry {
	char label[7];
	char location;
	unsigned int offset;
};

struct RelocationTableEntry {
    unsigned int file;
	unsigned int offset;
	char inst[6];
	char label[7];
	int loc_def; //This is relative to the combined file
	char scope; //global or local
	int loc_use; //This is the location where it is used (this is relative to the data and text)

};

struct FileData {
	unsigned int textSize;
	unsigned int dataSize;
	unsigned int symbolTableSize;
	unsigned int relocationTableSize;
	unsigned int textStartingLine; // in final executable
	unsigned int dataStartingLine; // in final executable
	int text[MAXSIZE];
	int data[MAXSIZE];
	SymbolTableEntry symbolTable[MAXSIZE];
	RelocationTableEntry relocTable[MAXSIZE];
};

struct CombinedFiles {
	unsigned int textSize;
	unsigned int dataSize;
	unsigned int symbolTableSize;
	unsigned int relocationTableSize;
	int text[MAXSIZE * MAXFILES];
	int data[MAXSIZE * MAXFILES];
	SymbolTableEntry symbolTable[MAXSIZE * MAXFILES];
	RelocationTableEntry relocTable[MAXSIZE * MAXFILES];
};






//(1. Finding Starting Location for Data and Text)

// Finds the combined text size
int find_combined_text_size(FileData files[], int num_files) {
	int combined_text_size = 0;
    for(int i=0; i < num_files; i++){
		combined_text_size = combined_text_size + files[i].textSize;
	}
	return combined_text_size;
}

// Finds the combined data size
int find_combined_data_size(FileData files[], int num_files) {
	int combined_data_size = 0;
    for(int i=0; i < num_files; i++){
		combined_data_size = combined_data_size + files[i].dataSize;
	}
	return combined_data_size;
}

// Finds the starting location for the data and text for each file
void find_data_text_start_loc(FileData files[], int num_files) {
    for(int i=0; i < num_files; i++){
		int text_start_loc = 0;
		int data_start_loc = 0;
		for(int j = 0; j < i; j++){
			text_start_loc = text_start_loc + files[j].textSize;
			data_start_loc = data_start_loc + files[j].dataSize;
		}
		files[i].textStartingLine = text_start_loc;
		files[i].dataStartingLine = data_start_loc;
	}
}









//(2. Resolve the location of the global symbols wrt the combined file)

int find_loc_global_in_text(FileData files[], int file_index, int symbol_index){
	int text_loc = files[file_index].textStartingLine + files[file_index].symbolTable[symbol_index].offset;
	return text_loc;
}

int find_loc_global_in_data(FileData files[], int file_index, int symbol_index, int num_files){
	int data_loc = 0;

	//if the label is in data it will come after all the text parts
	for(int i = 0; i < num_files; i++){
		data_loc = data_loc + files[i].textSize;
	}

	data_loc = data_loc + files[file_index].dataStartingLine;
	data_loc = data_loc + files[file_index].symbolTable[symbol_index].offset;
	return data_loc;
}

// Finds the global variable location for each file's "defined" global variables
void update_Symbol_Table(FileData files[], int num_files) {
    for(int i=0; i < num_files; i++){
		for(int j=0; j < files[i].symbolTableSize; j++){
			if(files[i].symbolTable[j].location == 'T'){
				files[i].symbolTable[j].offset = find_loc_global_in_text(files, i, j);
			} else if(files[i].symbolTable[j].location == 'D'){
				files[i].symbolTable[j].offset = find_loc_global_in_data(files, i, j, num_files);
			}
		}
		//Note that undefined variables are left unresolved (this will help with checking later)
	}
}






//(3. Updating the Entries for the Relocation Table)

//(3.1 Getting the scope of a relocation symbol 'l' or 'g')
void update_Relocation_Table_scope(FileData files[], int num_files) {
    for(int i=0; i < num_files; i++){
		for(int j=0; j < files[i].relocationTableSize; j++){
			if(files[i].relocTable[j].label[0] < 'a'){
				//Global Scope
				files[i].relocTable[j].scope = 'G'; 
			} else {
				//Local Scope
				files[i].relocTable[j].scope = 'L';
			}
		}
	}
}


//(3.2)

//Updates loc_def and loc_use for local variables
void update_loc_def_and_loc_use_for_local(FileData files[], int file_index, int symbol_index, int combined_text_size){

	int loc_of_definition = 0;

	//We need to know if the instruction is in data or in text to know how to parse it
	if(strcmp(files[file_index].relocTable[symbol_index].inst, ".fill") == 0){
		int data_loc = files[file_index].relocTable[symbol_index].offset; //gets the offset wrt single file
		files[file_index].relocTable[symbol_index].loc_use = files[file_index].dataStartingLine + data_loc; //in data
		loc_of_definition = files[file_index].data[data_loc]; //isolates the value of the symbol
	} else {
		int text_loc = files[file_index].relocTable[symbol_index].offset;
		files[file_index].relocTable[symbol_index].loc_use = files[file_index].textStartingLine + text_loc; // in text
		loc_of_definition = files[file_index].text[text_loc] & 0x0000FFFF; //isolates bits 0-15
	}

	//if the loc_of_definition is < textSize it is in the text, otherwise it is in the data
	if(loc_of_definition < files[file_index].textSize){
		files[file_index].relocTable[symbol_index].loc_def = loc_of_definition 
															 + files[file_index].textStartingLine;
	} else {
		files[file_index].relocTable[symbol_index].loc_def = loc_of_definition
														     - files[file_index].textSize
															 + combined_text_size
															 + files[file_index].dataStartingLine;
															 //This is added to check
	}
	//The change made above is I changed relocTable to symbolTable
}	


//Updates loc_use for global variables
void update_loc_use_for_global(FileData files[], int file_index, int symbol_index){

	//We need to know if the instruction is in data or in text to know how to parse it
	if(strcmp(files[file_index].relocTable[symbol_index].inst, ".fill") == 0){
		int data_loc = files[file_index].relocTable[symbol_index].offset; //gets the offset wrt single file
		files[file_index].relocTable[symbol_index].loc_use = files[file_index].dataStartingLine + data_loc; //in data
	} else {
		int text_loc = files[file_index].relocTable[symbol_index].offset;
		files[file_index].relocTable[symbol_index].loc_use = files[file_index].textStartingLine + text_loc; // in text
	}
}
//(Note loc_def for global variables is handled after error checking and combined symbol table is made) !!!!!!!!!!


//(3.3)
void update_Relocation_Table(FileData files[], int num_files, int combined_text_size){
	for(int i = 0; i < num_files; i++){
		for(int j = 0; j < files[i].relocationTableSize; j++){
			if(files[i].relocTable[j].scope == 'G'){
				update_loc_use_for_global(files, i, j);
			} else {
				update_loc_def_and_loc_use_for_local(files, i, j, combined_text_size);
			}
		}
	}
}


//(4 Creating the combined file and checking for errors) also add the stack symbol to the combined symbol table after error checking

//(4.1)
int find_combined_symbol_table_size(FileData files[], int num_files) {
	int symbol_size = 0;
    for(int i=0; i < num_files; i++){
		for(int j=0; j < files[i].symbolTableSize; j++){
			if(files[i].symbolTable[j].location != 'U'){
				symbol_size = symbol_size + 1;
			}
		}
	}
	return symbol_size; //the size of the table with no undefined labels
}

int find_combined_reloc_table_size(FileData files[], int num_files) {
	int reloc_size = 0;
    for(int i=0; i < num_files; i++){
		reloc_size = reloc_size + files[i].relocationTableSize;
	}
	return reloc_size;
}

//(4.2) Error Checking
void check_for_duplicates(CombinedFiles combined_file){
	for(int i = 0; i < combined_file.symbolTableSize; i++){
		for(int j = 0; j < i; j++){
            if(strcmp(combined_file.symbolTable[i].label, combined_file.symbolTable[j].label) == 0){
                exit(1);
            }
		}
	}
}

//Use before adding the stack to the combined symbol table
void check_stack_undefined(CombinedFiles combined_file){
	for(int i = 0; i < combined_file.symbolTableSize; i++){
        if(strcmp(combined_file.symbolTable[i].label, "Stack") == 0){
            exit(1);
        }
	}
}

//Use after adding the stack value and calling check_stack_undefined
void check_for_undefined(CombinedFiles combined_file, FileData files[], int num_files){
	for(int i = 0; i < num_files; i++){
		for(int j = 0; j < files[i].symbolTableSize; j++){
			int defined = 0;
			for(int k = 0; k < combined_file.symbolTableSize; k++){
		        if(strcmp(combined_file.symbolTable[k].label, files[i].symbolTable[j].label) == 0){
                	defined = 1;
            	}
			}
			if(defined == 0){
				exit(1);
			}
		}
	}
}


int main(int argc, char *argv[]) {
	char *inFileStr, *outFileStr;
	FILE *inFilePtr, *outFilePtr; 
	unsigned int i, j;

    if (argc <= 2 || argc > 8 ) {
        printf("error: usage: %s <MAIN-object-file> ... <object-file> ... <output-exe-file>, with at most 5 object files\n",
				argv[0]);
		exit(1);
	}

	outFileStr = argv[argc - 1];

	outFilePtr = fopen(outFileStr, "w");
	if (outFilePtr == NULL) {
		printf("error in opening %s\n", outFileStr);
		exit(1);
	}

	FileData files[MAXFILES];

  // read in all files and combine into a "master" file
	for (i = 0; i < argc - 2; ++i) {
		inFileStr = argv[i+1];

		inFilePtr = fopen(inFileStr, "r");
		printf("opening %s\n", inFileStr);

		if (inFilePtr == NULL) {
			printf("error in opening %s\n", inFileStr);
			exit(1);
		}

		char line[MAXLINELENGTH];
		unsigned int textSize, dataSize, symbolTableSize, relocationTableSize;

		// parse first line of file
		fgets(line, MAXSIZE, inFilePtr);
		sscanf(line, "%d %d %d %d",
				&textSize, &dataSize, &symbolTableSize, &relocationTableSize);

		files[i].textSize = textSize;
		files[i].dataSize = dataSize;
		files[i].symbolTableSize = symbolTableSize;
		files[i].relocationTableSize = relocationTableSize;

		// read in text section
		int instr;
		for (j = 0; j < textSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			instr = strtol(line, NULL, 0);
			files[i].text[j] = instr;
		}

		// read in data section
		int data;
		for (j = 0; j < dataSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			data = strtol(line, NULL, 0);
			files[i].data[j] = data;
		}

		// read in the symbol table
		char label[7];
		char type;
		unsigned int addr;
		for (j = 0; j < symbolTableSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			sscanf(line, "%s %c %d",
					label, &type, &addr);
			files[i].symbolTable[j].offset = addr;
			strcpy(files[i].symbolTable[j].label, label);
			files[i].symbolTable[j].location = type;
		}

		// read in relocation table
		char opcode[7];
		for (j = 0; j < relocationTableSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			sscanf(line, "%d %s %s",
					&addr, opcode, label);
			files[i].relocTable[j].offset = addr;
			strcpy(files[i].relocTable[j].inst, opcode);
			strcpy(files[i].relocTable[j].label, label);
			files[i].relocTable[j].file	= i;
		}
		fclose(inFilePtr);
	} // end reading files

	// *** INSERT YOUR CODE BELOW ***
	//    Begin the linking process
	//    Happy coding!!!

	//Getting the number of files
	int num_files = argc - 2;

	//(1)

	//Getting the size of the combined text and data
	int combined_text_size = find_combined_text_size(files,num_files);
	int combined_data_size = find_combined_data_size(files,num_files);
	
	//Getting the starting text and data location (relative to combined file) for each file in files
	find_data_text_start_loc(files, num_files);

	//(2)

	//Updating the global variable locations based on where they are in combined file
	update_Symbol_Table(files, num_files);

	//(3)
	update_Relocation_Table_scope(files, num_files);
	update_Relocation_Table(files, num_files, combined_text_size);

	//(4)

	//Creating CombinedFiles
	CombinedFiles combined_file;
	combined_file.textSize = combined_text_size;
	combined_file.dataSize = combined_data_size;
	combined_file.symbolTableSize = find_combined_symbol_table_size(files, num_files);
	combined_file.relocationTableSize = find_combined_reloc_table_size(files, num_files);

	//reading into text[] and data[]
	int text_index = 0;
	int data_index = 0;
	int symbol_index = 0;
	int reloc_index = 0;

	for(int i = 0; i < num_files; i++){
		for(int j = 0; j < files[i].textSize; j++){
			combined_file.text[text_index] = files[i].text[j];
			text_index = text_index + 1;
		}
		for(int k = 0; k < files[i].dataSize; k++){
			combined_file.data[data_index] = files[i].data[k];
			data_index = data_index + 1;
		}
		for(int l = 0; l < files[i].symbolTableSize; l++){
			if(files[i].symbolTable[l].location != 'U'){
				combined_file.symbolTable[symbol_index] = files[i].symbolTable[l];
				symbol_index = symbol_index + 1; //You need to resolve Stack later!!!
			}
		}
		for(int m = 0; m < files[i].relocationTableSize; m++){
			combined_file.relocTable[reloc_index] = files[i].relocTable[m];
			reloc_index = reloc_index + 1;
		}
	}

	//Error Checking
	
	check_for_duplicates(combined_file);
	check_stack_undefined(combined_file);
	//adding the Stack to the Symbol Table
	SymbolTableEntry stack_symbol;
    char source[] = "Stack";
    strcpy(stack_symbol.label, source);
	stack_symbol.offset = combined_data_size + combined_text_size;
	combined_file.symbolTable[combined_file.symbolTableSize] = stack_symbol;
	combined_file.symbolTableSize = combined_file.symbolTableSize + 1;
	//end of adding the Stack symbol
	check_for_undefined(combined_file, files, num_files);


	//(5) Printing everything to the file and final modifications

	//Updates loc_def for global variables
	for(int i = 0; i < combined_file.relocationTableSize; i++){
		if(combined_file.relocTable[i].scope == 'G'){
			for(int j = 0; j < combined_file.symbolTableSize; j++){
				if(strcmp(combined_file.relocTable[i].label, combined_file.symbolTable[j].label) == 0){
					combined_file.relocTable[i].loc_def = combined_file.symbolTable[j].offset;
				}
			}
		}
	}

	//Updates everything listed in text and data
	for(int i = 0; i < combined_file.relocationTableSize; i++){
		if(strcmp(combined_file.relocTable[i].inst, ".fill") == 0){
			combined_file.data[combined_file.relocTable[i].loc_use] = combined_file.relocTable[i].loc_def;
		} else {
			int line = combined_file.text[combined_file.relocTable[i].loc_use] & 0xFFFF0000;
			combined_file.text[combined_file.relocTable[i].loc_use] = line + combined_file.relocTable[i].loc_def;
		}
	}

	//Printing Everything Out
	for(int i = 0; i < combined_file.textSize; i++){
		printHexToFile(outFilePtr, combined_file.text[i]);
	}
	for(int i = 0; i < combined_file.dataSize; i++){
		printHexToFile(outFilePtr, combined_file.data[i]);
	}


	for(int i = 0; i < files[1].symbolTableSize; i++){
		printf("Signed this is the location (offset) of the symbols for count5_1.obj: %d\n", files[1].symbolTable[i].offset);
	}
} // main


// Prints a machine code word in the proper hex format to the file
static inline void 
printHexToFile(FILE *outFilePtr, int word) {
    fprintf(outFilePtr, "0x%08X\n", word);
}

