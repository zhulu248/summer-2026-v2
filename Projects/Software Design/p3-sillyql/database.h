// Project Identifier: C0F4DFE8B340D81183C208F70F9D2D797908754D

#ifndef DATABASE_H
#define DATABASE_H


#include <vector>
#include <iostream>
#include <string>    
#include <stdlib.h>
#include <unordered_map>
#include <map>
#include "TableEntry.h"
using namespace std;

struct Table {

    vector<vector<TableEntry>> data;
    vector<EntryType> types;
    vector<string> columns;
    unordered_map<TableEntry, vector<vector<TableEntry>>> hash;
    map<TableEntry, vector<vector<TableEntry>>> bst;
    string index_column;
    string index_type;

};

// Three Functors for Each Operation (<, >, ==) and their reverses
class Less {
    const TableEntry comp;
    const size_t index;

public:

    // Use for Print and Delete
    Less(TableEntry comp_in, size_t index_in):comp(comp_in), index(index_in){}

    bool operator()(const vector<TableEntry> &row_in){
        return comp > row_in[index];
    }

};
class not_Less {
    const TableEntry comp;
    const size_t index;

public:

    // Use for Print and Delete
    not_Less(TableEntry comp_in, size_t index_in):comp(comp_in), index(index_in){}

    bool operator()(const vector<TableEntry> &row_in){
        return !(comp > row_in[index]);
    }

};
class Greater {
    const TableEntry comp;
    const size_t index;

public:

    // Use for Print and Delete
    Greater(TableEntry comp_in, size_t index_in):comp(comp_in), index(index_in){}

    bool operator()(const vector<TableEntry> &row_in){
        return comp < row_in[index];
    }
};
class not_Greater {
    const TableEntry comp;
    const size_t index;

public:

    // Use for Print and Delete
    not_Greater(TableEntry comp_in, size_t index_in):comp(comp_in), index(index_in){}

    bool operator()(const vector<TableEntry> &row_in){
        return !(comp < row_in[index]);
    }
};
class Equal {
    const TableEntry comp;
    const size_t index;

public:

    // Use for Print and Delete
    Equal(TableEntry comp_in, size_t index_in):comp(comp_in), index(index_in){}

    bool operator()(const vector<TableEntry> &row_in){
        return comp == row_in[index];
    }

};
class not_Equal {
    const TableEntry comp;
    const size_t index;

public:

    // Use for Print and Delete
    not_Equal(TableEntry comp_in, size_t index_in):comp(comp_in), index(index_in){}

    bool operator()(const vector<TableEntry> &row_in){
        return comp != row_in[index];
    }

};

class Database {

private:

unordered_map<string, Table> database;
bool quiet;

// GET the type for PRINT, DELETE, and JOIN
TableEntry Get_Type(Table &table, size_t column_index);


// INSERT
void Insert(Table &table, const string &tablename);

// PRINT
void Print(Table &table, const string &tablename);
void Print_all(Table &table, const string &tablename, const vector<size_t> &print, const vector<string> &name);
void Print_where(Table &table, const string &tablename, const vector<size_t> &print, const vector<string> &name);

// DELETE
void Delete(Table &table, const string &tablename);
void Delete_where(Table &table, const string &tablename, size_t index, const string &operation_type);

// JOIN
void Join(Table &table1, Table &table2, const string &tablename1, const string &tablename2);

// GENERATE
void Generate(Table &table, const string &tablename);

public:

Database(): quiet(false){};

void getOptions(int argc, char** argv);

void Shell();

};

#endif