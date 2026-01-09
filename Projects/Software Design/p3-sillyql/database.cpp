// Project Identifier: C0F4DFE8B340D81183C208F70F9D2D797908754D

#include <vector>
#include <iostream>
#include <sstream>
#include <algorithm> // stable_partition
#include <getopt.h>
#include <string> 
#include <iterator>   
#include <stdlib.h>
#include <unordered_map>
#include <map>
#include <utility>
#include "database.h"
#include "TableEntry.h"
using namespace std;






//GET OPTIONS
void Database:: getOptions(int argc, char** argv){
    int option_index = 0, option = 0;

    opterr = false;

    struct option longOpts[] = {
                                { "help", no_argument, nullptr, 'h' },
                                { "quiet", no_argument, nullptr, 'q' },
                                };

    while((option = getopt_long(argc, argv, "hq", longOpts, &option_index)) != -1){
        switch(option){
            case 'q':
                quiet = true;
                break;
            case 'h':
                cout << "This program takes allows you to create a database." << endl;
                exit(0);
        }
    }
}










// INTERACTIVE SHELL
void Database::Shell(){

    // (cmd) is used to read in the command
    string cmd;

    // (tablename) is used to read in the specified table
    string tablename;

    // (trash) is used to clear out the rest of line in case of error and remove unnecessary words
    string trash;

    do {

        if (cin.fail()) {
            cerr << "Error: Reading from cin has failed" << endl;
            exit(1);
        } // if

        cout << "% ";
        cin >> cmd;





        // CREATE <tablename> <N> <coltype1> <coltype2> ... <coltypeN> <colname1> <colname2> ... <colnameN>
        
        if(cmd == "CREATE"){ 

            //takes in the number of columns
            size_t num_columns = 0;

            //takes in the column type
            string column_type; 

            //takes in the column name
            string column_name;

            //reads in the tablename first
            cin >> tablename;


            // 2 Cases: (1) table already in all_data, (2) create a table and put it in all_data
            if(database.find(tablename) != database.end()){
                cout << "Error during CREATE: Cannot create already existing table " << tablename << "\n";
                getline(cin, trash);
            } else {
                
                //reads in <N> (number of columns) second
                cin >> num_columns;

                // Creates the table with the right dimensions
                Table table;
                table.types.reserve(num_columns);
                table.columns.reserve(num_columns);

                // Read into "types" part of Table ( <coltype1> <coltype2>... )
                for(size_t i = 0; i < num_columns; i++){
                    cin >> column_type; 
                    if(column_type == "string"){
                        table.types.push_back(EntryType::String);
                    } else if(column_type == "double"){
                        table.types.push_back(EntryType::Double);
                    } else if(column_type == "int"){
                        table.types.push_back(EntryType::Int);
                    } else if(column_type == "bool"){
                        table.types.push_back(EntryType::Bool);
                    }
                }

                cout << "New table " << tablename << " with column(s) ";

                // Read into "columns" part of Table ( <colname1> <colname2> ... )
                for(size_t i = 0; i < num_columns; i++){
                    cin >> column_name;
                    table.columns.push_back(column_name);
                    cout << column_name << " ";
                }

                cout << "created" << "\n";

                // insert Table into Database
                database.insert({tablename, table}); 
            }






        // QUIT

        } else if(cmd == "QUIT"){ 

            database.clear();

            cout << "Thanks for being silly!" << "\n";
            





        // # Any text on a line that begins with # is ignored

        } else if(cmd[0] == '#'){ 

            getline(cin, trash);





        // REMOVE <tablename>

        } else if(cmd == "REMOVE"){ 

            cin >> tablename;

            // 2 Cases: (1): no such table exists in database (2): the table exists in database
            if(database.find(tablename) == database.end()){
                cout << "Error during REMOVE: " << tablename << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else {
                database.erase(tablename);
                cout << "Table " << tablename << " removed" << "\n";
            }





        // INSERT INTO <tablename> <N> ROWS 
        // <value11> <value12> ... <value1M> 
        // <value21> <value22> ... <value2M> 

        } else if(cmd == "INSERT"){

            // read in INTO
            cin >> trash; 

            // read in the tablename
            cin >> tablename;

            // check if table is actually in the database
            if(database.find(tablename) == database.end()){
                cout << "Error during INSERT: " << tablename << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else {
                Insert(database.at(tablename), tablename);
            }





        // PRINT FROM <tablename> <N> <print_colname1> <print_colname2> ... <print_colnameN> {WHERE <colname> <OP> <value> | ALL}

        } else if(cmd == "PRINT"){

            // read in FROM
            cin >> trash; 

            // read in tablename
            cin >> tablename;

            // check if table is actually in the database
            if(database.find(tablename) == database.end()){
                cout << "Error during PRINT: " << tablename << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else {
                Print(database.at(tablename), tablename);
            }




        // DELETE FROM <tablename> WHERE <colname> <OP> <value>

        } else if(cmd == "DELETE"){
            cin >> trash; // get rid of FROM keyword
            cin >> tablename;

            if(database.find(tablename) == database.end()){
                cout << "Error during DELETE: " << tablename << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else {
                Delete(database.at(tablename), tablename);
            }




        //JOIN <tablename1> AND <tablename2> WHERE <colname1> = <colname2> AND PRINT <N> <print_colname1> <1|2> <print_colname2> <1|2> ... <print_colnameN> <1|2>

        } else if(cmd == "JOIN"){
            //use this to read in the tablenames
            string tablename1;
            string tablename2;

            cin >> tablename1;
            cin >> trash; // get rid of AND keyword
            cin >> tablename2;
            cin >> trash; // get rid of WHERE keyword

            if(database.find(tablename1) == database.end()){
                cout << "Error during JOIN: " << tablename1 << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else if(database.find(tablename2) == database.end()){
                cout << "Error during JOIN: " << tablename2 << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else {
                Join(database.at(tablename1), database.at(tablename2), tablename1, tablename2);
            }




        //GENERATE FOR <tablename> <indextype> INDEX ON <colname>

        } else if(cmd == "GENERATE"){

            // get rid of FOR keyword
            cin >> trash; 

            // read in the tablename
            cin >> tablename;

            if(database.find(tablename) == database.end()){
                cout << "Error during GENERATE: " << tablename << " does not name a table in the database" << "\n";
                getline(cin, trash);
            } else {
                Generate(database.at(tablename), tablename);
            }

        } else {
            //Unrecognized Command Type
            cout << "Error: unrecognized command" << "\n";
            getline(cin, trash);
        }

    } while (cmd != "QUIT");
}











// INSERT INTO <tablename> <N> ROWS 
// <value11> <value12> ... <value1M> 
// <value21> <value22> ... <value2M> 
// ... 
// <valueN1> <valueN2> ... <valueNM>

//INSERT

void Database::Insert(Table &table, const string &tablename){

    size_t num_rows = 0;
    string trash;

    // Read in <N>
    cin >> num_rows;

    // Read in ROWS
    cin >> trash;

    //Changes the capacity of the outer "data" vector (allows for more rows)
    table.data.reserve(table.data.size() + num_rows);

    //Creating the row (represented as a vector) that will be pushed into the "data" vector
    size_t num_columns = table.types.size();
    vector<TableEntry> row;
    row.reserve(num_columns);

    //Creates an EntryType that can be read into "data"
    EntryType what_type = EntryType::String;

    //Initializing all of the possible inputs (into inner vector of "data")
    string in_string;
    double in_double = 0;
    int in_int = 0;
    bool in_bool = false;

    //Get the original size of "data"
    size_t initial_size = table.data.size();

    // Inserting into vector of "data"
    for(size_t i = 0; i < num_rows; i++){

        // Inserting correct type into a row that will be inserted into "data"
        for(size_t j = 0; j < num_columns; j++){

            what_type = table.types[j];

            switch(what_type){
                case EntryType::String :
                    cin >> in_string;
                    row.emplace_back(in_string);
                    break;
                case EntryType::Double :
                    cin >> in_double;
                    row.emplace_back(in_double);
                    break;
                case EntryType::Int :
                    cin >> in_int;
                    row.emplace_back(in_int);
                    break;
                case EntryType::Bool :
                    cin >> in_bool;
                    row.emplace_back(in_bool);
                    break;
            }
        }

        //inserting inner vector into outer vector of "data"
        table.data.push_back(row);
        
        //make sure to remove the data so that new data for a new row can be added in
        row.clear();
    }


    // This adds the new rows and columns to the bst or hash if they exist
    if(table.index_type == "hash"){
        // cout << "position 3a " << endl;

        // This finds the index of index_column
        size_t index = 0;

        while(table.index_column != table.columns[index]){
            index++;
        }

        for(; initial_size < table.data.size(); initial_size++){
            // cout << "position 3b initial_size = " << initial_size << ", table.data.size() = " <<table.data.size() << endl;
            //if there is nothing in the hash with that key insert it
            // cout << "position 4 cond1 = " << (table.hash.find(table.data[initial_size][index]) == table.hash.end()) << endl;
            if(table.hash.find(table.data[initial_size][index]) == table.hash.end()){

            // creates a mini table as the value
            vector<vector<TableEntry>> value;

            // pushes the current row into value
            value.push_back(table.data[initial_size]);

            // push the {key, value} pair into the hash
            table.hash.insert({table.data[initial_size][index], value});

            } else { //key already in hash so just insert it into the vector corresponding to the key (table.data[i][index])
                table.hash.at(table.data[initial_size][index]).push_back(table.data[initial_size]);
            }
        }

    } else if(table.index_type == "bst"){

        // This finds the index of index_column
        size_t index = 0;

        while(table.index_column != table.columns[index]){
            index++;
        }

        for(; initial_size < table.data.size(); initial_size++){
            //if there is nothing in the bst with that key insert it
            if(table.bst.find(table.data[initial_size][index]) == table.bst.end()){

                // creates a mini table as the value
                vector<vector<TableEntry>> value;

                // pushes the current row into value
                value.push_back(table.data[initial_size]);

                // push the {key, value} pair into the bst
                table.bst.insert({table.data[initial_size][index], value});

            } else { //key already in bst so just insert it into the vector corresponding to the key (table.data[i][index])
                table.bst.at(table.data[initial_size][index]).push_back(table.data[initial_size]);
            }
        }

    }
   
    cout << "Added " << num_rows << " rows to " << tablename
         << " from position " << (table.data.size() -  num_rows)
         <<  " to " << (table.data.size() - 1) << "\n";
}














//(HELPER FUNCTIONS)

// GET_TYPE
TableEntry Database::Get_Type(Table &table, size_t column_index){

    //Initializing all of the possible inputs (into inner vector of "data")
    string in_string;
    double in_double = 0;
    int in_int = 0;
    bool in_bool = false;
    
    //Finds out what type of EntryType is stored at that column
    EntryType type = table.types[column_index];
     
    switch(type){
        case EntryType::String: {
            cin >> in_string;
            TableEntry string_comp(in_string);
            return string_comp;
            break;
        }
        case EntryType::Double: {
            cin >> in_double;
            TableEntry double_comp(in_double);
            return double_comp;
            break;
        }
        case EntryType::Int: {
            cin >> in_int;
            TableEntry int_comp(in_int);
            return int_comp;
            break;
        }
        case EntryType::Bool: {
            cin >> in_bool;
            TableEntry bool_comp(in_bool);
            return bool_comp;
            break;
        }
        default: {
            cin >> in_int;
            TableEntry int_comp(in_int);
            return int_comp;
            break;
        }
    }
        
}





//PRINT FROM <tablename> <N> <print_colname1> <print_colname2> ... <print_colnameN> {WHERE <colname> <OP> <value> | ALL}

// PRINT 
void Database::Print(Table &table, const string &tablename){

    // Determines the number of columns needed to print
    size_t num_columns = 0;
    cin >> num_columns;

    //the name of a column (used to read in the printable columns and the conditional column <colname>)
    string colname;

    //string to get rid of the rest of the line in case of error
    string trash;

    //string to determine if (Print ALL) or (Print WHERE)
    string print_type;

    //vector containing the actual column names 
    vector<string> names;

    //vector containing the indexes for the columns that need to be printed
    vector<size_t> print;

    //read in each of the columns that need to be printed
    for(size_t i = 0; i < num_columns; i++){

        //read in a column that needs to be printed
        cin >> colname;

        //checks if column is in the table 
        // (Case 1: Not in Table): print out error message and return
        // (Case 2: In Table): add the index to <print> and the name to <names>

        auto it = find(table.columns.begin(), table.columns.end(), colname);
        if(it == table.columns.end()){
            getline(cin, trash);
            cout << "Error during PRINT: " << colname << " does not name a column in " << tablename << "\n";
            return;
        } else {

            names.push_back(colname);

            size_t index = 0;

            for(size_t i = 0; table.columns[i] != colname; i++){
                index++;
            }

            print.push_back(index);
        }
    }

    //Find out which print type needed (ALL or CONDITIONAL)
    cin >> print_type;

    if(print_type == "ALL"){
        Print_all(table, tablename, print, names);

    } else if(print_type == "WHERE"){
        Print_where(table, tablename, print, names);
    }

}

// PRINT ALL
void Database::Print_all(Table &table, const string &tablename, const vector<size_t> &print, const vector<string> &name){

    if(quiet == false){
        // cout the name for all the columns that will be printed out
        for(size_t i = 0; i < name.size(); i++){
            cout << name[i] << " ";
        }

        // moves to the next line
        cout << "\n";

        // print out the values corresponding to the indexes in print for all of the rows
        for(size_t i = 0; i < table.data.size(); i++){

            for(size_t j = 0; j < print.size(); j++){
                cout << table.data[i][print[j]] << " ";
            }

            cout << "\n";
        }
    }


    cout << "Printed " << table.data.size() << " matching rows from " << tablename << "\n";
}

//PRINT WHERE CONDITIONAL
void Database::Print_where(Table &table, const string &tablename, const vector<size_t> &print, const vector<string> &name){

    // stores <colname> used in the conditional
    string colname;

    // string for the trash
    string trash;

    // used to store the index corresponding to colname
    size_t index = 0;

    // used to store the operation type
    string operation_type;


    //Read in the name of colname
    cin >> colname;


    //Read in the operation type (<, >, ==)
    cin >> operation_type;

    //Number of rows that actually got printed
    size_t num_printed = 0;

    //Checks to see if colname is actually the name of a valid column
    if(find(table.columns.begin(), table.columns.end(), colname) == table.columns.end()){
        getline(cin, trash);
        cout << "Error during PRINT: " << colname << " does not name a column in " << tablename << "\n";
        return;
    } else {
        //if colname valid find its index
        
         for(size_t i = 0; table.columns[i] != colname; i++){
            index++;
        }

    }

    if(quiet == false){
        // cout the name for all the columns that will be printed out
        for(size_t i = 0; i < name.size(); i++){
            cout << name[i] << " ";
        }
        // moves to the next line
        cout << "\n";
    }


    // Creates a Table Entry with the correct type (string, int, double, or bool)
    
    TableEntry comp(Get_Type(table, index)); 

    // cout <<"\t PW-101 after " << "\n";
    //cout <<"\t Print-Where Position 106 (AFTER Get_Type(table, index)) GOOD !!!! "<< "\n";

    // Prints out the values using the correct Functor
    if(operation_type == "<"){

        Less less(comp, index);

        if(colname != table.index_column || table.bst.empty() == true){
            if(quiet == false){
                for(size_t i = 0; i < table.data.size(); i++){
                    if(less(table.data[i])){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << table.data[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                }
            } else {
                for(size_t i = 0; i < table.data.size(); i++){
                    if(less(table.data[i])){
                        num_printed++;
                    
                    }
                }
            }


        } else if(colname == table.index_column && table.bst.empty() == false) {

            auto it = table.bst.begin();
            auto stop = table.bst.lower_bound(comp);

            if(quiet == false){
                while(it != stop){
                    for(size_t i = 0; i < (it->second).size(); i++){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << (it->second)[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                    it++;
                } 
            } else {
                while(it != stop){
                    num_printed = num_printed + (it->second).size();
                    it++;
                }
            }

        }
  

    } else if(operation_type == ">"){
        // cout <<"\t PW-0B inside > " << "\n";

        Greater greater(comp, index);

        if(colname != table.index_column || table.bst.empty() == true){

            if(quiet == false){
                for(size_t i = 0; i < table.data.size(); i++){
                    if(greater(table.data[i])){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << table.data[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                }
            } else {
                for(size_t i = 0; i < table.data.size(); i++){
                    if(greater(table.data[i])){
                        num_printed++;
                    }
                }
            }


        } else if(colname == table.index_column && table.bst.empty() == false){

            auto it = table.bst.upper_bound(comp);

            if(quiet == false){
                while(it != table.bst.end()){
                    for(size_t i = 0; i < (it->second).size(); i++){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << (it->second)[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                    it++;
                }
            } else {
                while(it != table.bst.end()){
                    num_printed = num_printed + (it->second).size();
                    it++;
                }
            }

        }

    } else if(operation_type == "="){

        Equal equal(comp, index);

        
        if(table.bst.empty() == false && colname == table.index_column){

            auto it = table.bst.find(comp);
            
            if(quiet == false){
                if(it != table.bst.end()){
                    for(size_t i = 0; i < (it->second).size(); i++){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << (it->second)[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                }
            } else {
                if(it != table.bst.end()){
                    num_printed = num_printed + (it->second).size();
                }
            }

            
        } else if(table.hash.empty() == false && colname == table.index_column){

            auto it = table.hash.find(comp);

            if(quiet == false){
                if(it != table.hash.end()){
                    for(size_t i = 0; i < (it->second).size(); i++){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << (it->second)[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                }  
            } else {
                if(it != table.hash.end()){
                    num_printed = num_printed + (it->second).size();
                }
            }

        } else {
            
            if(quiet == false){
                for(size_t i = 0; i < table.data.size(); i++){
                    if(equal(table.data[i])){
                        num_printed++;
                        for(size_t j = 0; j < print.size(); j++){
                            cout << table.data[i][print[j]] << " ";
                        }
                        cout << "\n";
                    }
                }
            } else {
                for(size_t i = 0; i < table.data.size(); i++){
                    if(equal(table.data[i])){
                        num_printed++;
                    }
                }
            }
        }
    }

    cout << "Printed " << num_printed << " matching rows from " << tablename << "\n";

}










// DELETE FROM <tablename> WHERE <colname> <OP> <value>

// DELETE
void Database::Delete(Table &table, const string &tablename){

    // Used to read in WHERE
    string trash;
    cin >> trash;

    // Used to read in the column name
    string colname;
    cin >> colname;

    // Used to read in the operator type
    string operation_type;
    cin >> operation_type; 

    size_t index = 0;

    //Checks to see if colname is actually the name of a valid column
    if(find(table.columns.begin(), table.columns.end(), colname) == table.columns.end()){
        getline(cin, trash);
        cout << "Error during DELETE: " << colname << " does not name a column in " << tablename << "\n";
        return;
    } else {


        for(size_t i = 0; table.columns[i] != colname; i++){
            index++;
        }

    }

    //Deletes the right functions and returns the results
    Delete_where(table, tablename, index, operation_type);

}

void Database::Delete_where(Table &table, const string &tablename, size_t index, const string &operation_type){

    // Creates a Table Entry with the correct type (string, int, double, or bool)
    TableEntry comp(Get_Type(table, index)); 

    // Count the number of deleted rows
    size_t num_deleted = table.data.size();


     if(operation_type == "<"){
        
        Less less(comp, index);
        auto it = remove_if(table.data.begin(), table.data.end(), less);
        table.data.erase(it, table.data.end());

         if(table.bst.empty() == false){
             if(table.index_column != table.columns[index]){
                 auto bit = table.bst.begin();
                 while(bit != table.bst.end()){
                     auto eliminate = remove_if((bit->second).begin(), (bit->second).end(), less);
                     (bit->second).erase(eliminate, (bit->second).end());
                     bit++;
                 }
             } else {
                 auto bit = table.bst.begin();
                 while((bit->first) < comp){
                     bit++;
                 }
                 table.bst.erase(table.bst.begin(), bit);
             }
            
         }

         if(table.hash.empty() == false){
             if(table.index_column != table.columns[index]){
                 auto hit = table.hash.begin();
                 while(hit != table.hash.end()){
                     auto eliminate = remove_if((hit->second).begin(), (hit->second).end(), less);
                     (hit->second).erase(eliminate, (hit->second).end());
                     hit++;
                 }
             } else {
                 auto hit = table.hash.begin();
                 for(size_t i = 0; i < table.hash.size(); i++){
                     if((hit->first) < comp){
                         (hit->second).erase((hit->second).begin(), (hit->second).end());
                     }
                     hit++;
                 }
                
             }
            
         }
        

     } else if(operation_type == ">"){

        Greater greater(comp, index);
        auto it = remove_if(table.data.begin(), table.data.end(), greater);
        table.data.erase(it, table.data.end());

         if(table.bst.empty() == false){
             if(table.index_column != table.columns[index]){
                 auto bit = table.bst.begin();
                 while(bit != table.bst.end()){
                     auto eliminate = remove_if((bit->second).begin(), (bit->second).end(), greater);
                     (bit->second).erase(eliminate, (bit->second).end());
                     bit++;
                 }
             } else {
                 auto bit = table.bst.begin();
                 while((bit->first < comp)){
                     bit++;
                 }
                 if(bit->first == comp){
                    bit++;
                 }
                 table.bst.erase(bit, table.bst.end());
             }
            
         }

         if(table.hash.empty() == false){
             if(table.index_column != table.columns[index]){
                 auto hit = table.hash.begin();
                 while(hit != table.hash.end()){
                     auto eliminate = remove_if((hit->second).begin(), (hit->second).end(), greater);
                     (hit->second).erase(eliminate, (hit->second.end()));
                     hit++;
                 }
             } else {
                 auto hit = table.hash.begin();
                 for(size_t i = 0; i < table.hash.size(); i++){
                     if((hit->first) > comp){
                         (hit->second).erase((hit->second).begin(), (hit->second).end());
                     }
                     hit++;
                 }
                
             }
            
         }
        

     } else if(operation_type == "="){
        Equal equal(comp, index);
        auto it = remove_if(table.data.begin(), table.data.end(), equal);
        table.data.erase(it, table.data.end());

         if(table.bst.empty() == false){
             if(table.index_column != table.columns[index]){
                 auto bit = table.bst.begin();
                 while(bit != table.bst.end()){
                     auto eliminate = remove_if((bit->second).begin(), (bit->second).end(), equal);
                     (bit->second).erase(eliminate, (bit->second).end());
                     bit++;
                 }
             } else {
                if(table.bst.find(comp) != table.bst.end()){
                    table.bst.erase(table.bst.find(comp));
                }
             }
            
         }

         if(table.hash.empty() == false){
             if(table.index_column != table.columns[index]){
                 auto hit = table.hash.begin();
                 while(hit != table.hash.end()){
                     auto eliminate = remove_if((hit->second).begin(), (hit->second).end(), equal);
                     (hit->second).erase(eliminate, (hit->second).end());
                     hit++;
                 }
             } else {
                if(table.hash.find(comp) != table.hash.end()){
                    table.hash.erase(table.hash.find(comp));
                }
                  
             }
            
         }

    }





    // Find the number of rows deleted by subtracting the new size from the old size
    num_deleted = num_deleted - table.data.size();

    cout << "Deleted " << num_deleted << " rows from " << tablename << "\n";

}






//JOIN <tablename1> AND <tablename2> WHERE <colname1> = <colname2> AND PRINT <N> <print_colname1> <1|2> <print_colname2> <1|2> ... <print_colnameN> <1|2>

// JOIN
void Database::Join(Table &table1, Table &table2, const string &tablename1, const string &tablename2){

    //This handles the column in table1 that will be compared
    string colname1;
    cin >> colname1;

    //the index of colname1 values in each of the table rows
    size_t index1 = 0; 

    //used to handle trash
    string trash;

    //the number of rows joined
    size_t num_printed = 0;

    //Checks to see if colname1 is actually the name of a valid column
    if(find(table1.columns.begin(), table1.columns.end(), colname1) == table1.columns.end()){
        getline(cin, trash);
        cout << "Error during JOIN: " << colname1 << " does not name a column in " << tablename1 << "\n";
        return;
    } else {

        for(size_t i = 0; table1.columns[i] != colname1; i++){
            index1++;
        }
    }

    //We already know the operation is "="
    cin >> trash;

    //This handles the column in table 2 that will be compared
    string colname2;
    cin >> colname2;
    size_t index2 = 0; 

    //Checks to see if colname2 is actually the name of a valid column
    if(find(table2.columns.begin(), table2.columns.end(), colname2) == table2.columns.end()){
        getline(cin, trash);
        cout << "Error during JOIN: " << colname2 << " does not name a column in " << tablename2 << "\n";
        return;
    } else {
        //if colname2 valid find its index

        for(size_t i = 0; table2.columns[i] != colname2; i++){
            index2++;
        }
    }

    //Get rid of "AND" and "PRINT"
    cin >> trash;
    cin >> trash;

    //This takes in the number of columns that will be printed out
    size_t num_columns = 0;
    cin >> num_columns;
    
    //name: the names of all the columns
    //columns: has all of the column indexes
    //tables: the table where each column is found
    vector<string> names;
    vector<size_t> columns;
    vector<size_t> tables;

    //Initializing what_columns and what_table (also checks whether the column is actually in the table)
    for(size_t i = 0; i < num_columns; i++){

        //the name of the columns
        string colname;
        cin >> colname;
        
        //the table number (1 or 2)
        size_t table = 0;
        cin >> table;

        //the index of the columns
        size_t index = 0;

        if(table == 1){

            if(find(table1.columns.begin(), table1.columns.end(), colname) == table1.columns.end()){
                getline(cin, trash);
                cout << "Error during JOIN: " << colname << " does not name a column in " << tablename1 << "\n";
                 return;
            } else {
                // if colname is valid

                for(size_t i = 0; table1.columns[i] != colname; i++){
                    index++;
                }

            }

        } else if(table == 2){

            if(find(table2.columns.begin(), table2.columns.end(), colname) == table2.columns.end()){
                getline(cin, trash);
                cout << "Error during JOIN: " << colname << " does not name a column in " << tablename2 << "\n";
                 return;
            } else {
                // if colname is valid
                for(size_t i = 0; table2.columns[i] != colname; i++){
                    index++;
                }
            }
        }

        names.push_back(colname);
        columns.push_back(index);
        tables.push_back(table);

    }


    // couts <printcolname1> <printcolname2> ... <printcolnameN>
    if(quiet == false){
        for(size_t i = 0; i < names.size(); i++){
            cout << names[i] << " ";
        }
        //moves on to a new line after all of the column names are printed
        cout << "\n";
    }



    //creates a vector that contains all of the column values in table1 that aren't in table2
    vector<TableEntry> not_in_table2;

    //joining the two tables together 
    for(size_t i = 0; i < table1.data.size(); i++){


        if(table2.hash.empty() == false && colname2 == table2.index_column){
            
            auto it = table2.hash.find(table1.data[i][index1]);
            if(it != table2.hash.end()){
                
                if(quiet == false){
                    for(size_t j = 0; j < (it->second).size(); j++){
                        num_printed++;
                        //prints out <value1rowA> <value2rowA> ... <valueNrowA>
                        for(size_t k = 0; k < columns.size(); k++){
                            if(tables[k] == 1){ // use i to index data if you are looking in table 1
                                cout << table1.data[i][columns[k]] << " ";
                            } else { // use j to index data if you are looking at table 2
                                cout << (it->second)[j][columns[k]] << " ";
                            }
                        }
                        cout << "\n";
                    }
                } else {
                    num_printed = num_printed + (it->second).size();
                }

            }

        } else if(table2.bst.empty() == false && colname2 == table2.index_column){
            
            auto it = table2.bst.find(table1.data[i][index1]);
            if(it != table2.bst.end()){

                if(quiet == false){
                    for(size_t j = 0; j < (it->second).size(); j++){
                        num_printed++;
                        //prints out <value1rowA> <value2rowA> ... <valueNrowA>
                        for(size_t k = 0; k < columns.size(); k++){
                            if(tables[k] == 1){ // use i to index data if you are looking in table 1
                                cout << table1.data[i][columns[k]] << " ";
                            } else { // use j to index data if you are looking at table 2
                                cout << (it->second)[j][columns[k]] << " ";
                            }
                        }
                        cout << "\n";

                    }
                } else {

                    num_printed = num_printed + (it->second).size();
                }
            }

        } else {

            if(find(not_in_table2.begin(), not_in_table2.end(), table1.data[i][index1]) == not_in_table2.end()){

                //bool for checking if the value in table1 is in table2
                bool in_table2 = false;

                if(quiet == false){
                    for(size_t j = 0; j < table2.data.size(); j++){
                        if(table1.data[i][index1] == table2.data[j][index2]){
                            num_printed++;

                            //in_table2 becomes true
                            in_table2 = true;

                            //prints out <value1rowA> <value2rowA> ... <valueNrowA>
                            for(size_t k = 0; k < columns.size(); k++){
                                if(tables[k] == 1){ // was 1 >> use i to index data if you are looking in table 1
                                    // cout << "\t position 5A (if) tables[" << k << "] = " << tables[k] << " table1.data[" << i << "][columns[" << k << "]] =" << table1.data[i][columns[k]] << "\n";
                                    cout << table1.data[i][columns[k]] << " ";
                                } else { // use j to index data if you are looking at table 2
                                    // cout << "\t position 5B (else) tables[" << k << "] = " << tables[k] << " table2.data[" << i << "][columns[" << k << "]] =" << table2.data[i][columns[k]] << "\n";
                                    cout << table2.data[j][columns[k]] << " ";
                                }
                            }

                            cout << "\n";
                        }
                    }
                } else {
                    for(size_t j = 0; j < table2.data.size(); j++){
                        if(table1.data[i][index1] == table2.data[j][index2]){
                            num_printed++;

                            //in_table2 becomes true
                            in_table2 = true;

                        }
                    }

                }


                //push the TableEntry into not_in_colname2 if (in_colname2 == false)
                if(in_table2 == false){
                    not_in_table2.emplace_back(table1.data[i][index1]);
                }
            } 
        }

    }

    cout << "Printed " << num_printed << " rows from joining " << tablename1 << " to " << tablename2 << "\n";

}







// GENERATE FOR <tablename> <indextype> INDEX ON <colname>

// GENERATE
void Database::Generate(Table &table, const string &tablename){

    //read in the <indextype>
    string indextype;
    cin >> indextype;
    //cout << "\tGenerate: Position 100 (start) indextype = " << indextype << "\n";

    //get rid of INDEX and ON
    string trash;
    cin >> trash;
    // cout << "\tGenerate: trash 1 = " << trash << "\n";
    cin >> trash;
    // cout << "\tGenerate: trash 2 = " << trash << "\n";

    //read in the column that will be used for the index
    string colname;
    cin >> colname;
    //cout << "\tGenerate: Position 101 (start) colname = " << colname << "\n";

    //the index stores the index of the colname (column)
    size_t index = 0;

    //checks to see if column is actually in the table
    //cout << "\tGenerate: Position 102 (before if-find) condi = " << (find(table.columns.begin(), table.columns.end(), colname) == table.columns.end()) << "\n";
    if(find(table.columns.begin(), table.columns.end(), colname) == table.columns.end()){
        getline(cin, trash);
        //cout << "\tGenerate: Position 103A (inside if) trash = " << trash << "\n";
        cout << "Error during GENERATE: " << colname << " does not name a column in " << tablename << "\n";
        return;
    } else {
        // if colname is valid

        for(size_t i = 0; table.columns[i] != colname; i++){
            index++;
        }

        
        table.index_column = colname;
        table.index_type = indextype;
        //cout << "\tGenerate: Position 103B (inside else) index = " << index << "\n";
        //cout << "\tGenerate: Position 103B (inside else) table.index_column = " << table.index_column << "\n";
    }

    //resets the hash and bst for the specified table
    table.hash.clear();
    table.bst.clear();

    //creates a hash
    if(indextype == "hash"){

        for(size_t i = 0; i < table.data.size(); i++){
            //if there is nothing in the hash with that key insert it
            if(table.hash.find(table.data[i][index]) == table.hash.end()){

                // creates a mini table as the value
                vector<vector<TableEntry>> value;

                // pushes the current row into value
                value.push_back(table.data[i]);

                // push the {key, value} pair into the hash
                table.hash.insert({table.data[i][index], value});

            } else { //key already in hash so just insert it into the vector corresponding to the key (table.data[i][index])
                table.hash.at(table.data[i][index]).push_back(table.data[i]);
            }
        }

        cout << "Created hash index for table " << tablename << " on column " 
             << colname << ", with " << table.hash.size() << " distinct keys" << "\n";

    } else if(indextype == "bst"){
        //cout << "\tGenerate: Position 110 (inside bst) indextype = " << indextype << ", table.data.size() = " << table.data.size() << "\n";

        for(size_t i = 0; i < table.data.size(); i++){
            //if there is nothing in the bst with that key insert it
            //cout << "\tGenerate: Position 111A (inside for ) i =  " << i << "\n\n";
            //cout << "\tGenerate: Position 112 (before if) condi = " << (table.bst.find(table.data[i][index]) == table.bst.end()) << "\n";

            if(table.bst.find(table.data[i][index]) == table.bst.end()){
                //cout << "\tGenerate: Position 112A (inside if) " << "\n";

                // creates a mini table as the value
                vector<vector<TableEntry>> value;
                // cout << "\tGenerate: Position 112B (inside if) " << "\n";

                // pushes the current row into value
                value.push_back(table.data[i]);
                // cout << "\tGenerate: Position 112C (inside if) " << "\n";

                // push the {key, value} pair into the bst
                table.bst.insert({table.data[i][index], value});
                // cout << "\tGenerate: Position 112D (inside if) " << "\n";

            } else { //key already in bst so just insert it into the vector corresponding to the key (table.data[i][index])
                table.bst.at(table.data[i][index]).push_back(table.data[i]);
                //cout << "\tGenerate: Position 113A (inside else) " << "\n";
            }
        }

        cout << "Created bst index for table " << tablename << " on column " 
             << colname << ", with " << table.bst.size() << " distinct keys" << "\n";

        


    }
    

}
