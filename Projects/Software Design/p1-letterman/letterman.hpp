// Project Identifier: 50EB44D3F029ED934858FFFCEAC3547C68768FC9

#ifndef LETTERMAN_HPP
#define LETTERMAN_HPP



#include <vector>
#include <iostream>
#include <algorithm> // std::sort
#include <getopt.h>
#include <string>    // needed for VS
#include <deque>
#include "letterman.hpp"
using namespace std;

// Elements of the dictionary
// word: the word read in from the txt file
// discovered: if the word has been added to the queue yet(T/F)
// similar_index: the dictionary index of the previous similar word
struct Element {
    string word;
    bool discovered = false;
    size_t past_word_index;
};

struct Mod_element {
    char mod_type;
    char mod_letter;
    size_t mod_position;
};




class Letterman {

    private:

    // holds all of the words read in from the txt
    vector<Element> dictionary;

    // search container
    deque<size_t> container;


    // if complex (T) if simple (F)
    bool complex_type;

    // if stackMode is true (behaves like stack) 
    // if queueMode is true (behaves like queue)
    bool stackMode;
    bool queueMode;

    // if mod_Out is true (modification format)
    // if word_Out is true (word format)
    bool mod_Out;
    bool word_Out;

    // morph modes either activated or unactivated
    bool to_change;
    bool to_swap;
    bool to_length;

    // begin and end word
    string begin_word;
    string end_word;

    // begin and end word index
    size_t begin_index;
    size_t end_index;

    //bool to determine if the last was found
    bool found_last;


    // functions for determining if two words are similar based on the morph modes

    bool changed(const string &current, const string &check_word);
    bool swapped(const string &current, const string &check_word);
    bool inserted(const string &current, const string &check_word);
    bool deleted(const string &current, const string &check_word);

    // functions for reading in the words to the dictionary correctly

    void ampersand(string &line);
    void brackets(string &line);
    void exclamation(string &line);
    void question(string &line);
    void normal(string &line);

    public:

    // Default Class Constructor
    Letterman(); 

    // reads in command line options (stackMode), (outputMode), (morph modes), (begin and end)
    void getOptions(int argc, char** argv);

    // reads in txt to the dictionary (dictionary), (txt file), (text_type)
    void readDict();

    // searches using (stackMode) and the (morph modes)
    void search();

    // outputs based on mode opt 
    void output();


};






























#endif // LETTERMAN_HPP