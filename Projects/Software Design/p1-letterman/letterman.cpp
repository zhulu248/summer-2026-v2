// Project Identifier: 50EB44D3F029ED934858FFFCEAC3547C68768FC9

#include <vector>
#include <iostream>
#include <algorithm> // std::sort
#include <getopt.h>
#include <string>    // needed for VS
#include <deque>
#include "letterman.hpp"
using namespace std;


//PUBLIC FUNCTIONS

// Default Constructor
Letterman::Letterman()
:complex_type(false), stackMode(false), queueMode(false), mod_Out(false), word_Out(false),
 to_change(false), to_swap(false), to_length(false), found_last(false){}


// Reads in the command line arguments and checks to see if command line argument is invalid
void Letterman::getOptions(int argc, char** argv){
    int option_index = 0, option = 0;

    opterr = false;

    struct option longOpts[] = {{ "help", no_argument, nullptr, 'h' },
                                { "queue", no_argument, nullptr, 'q' },
                                { "stack", no_argument, nullptr, 's' },
                                { "begin", required_argument, nullptr, 'b' },
                                { "end", required_argument, nullptr, 'e' },
                                { "output", required_argument, nullptr, 'o' },
                                { "change", no_argument, nullptr, 'c' },
                                { "length", no_argument, nullptr, 'l' },
                                { "swap", no_argument, nullptr, 'p' },
                                { nullptr, 0, nullptr, '\0' }};

    int stack_count = 0;
    int queue_count = 0;

    while((option = getopt_long(argc, argv, "qsb:e:o:clph", longOpts, &option_index)) != -1){
        switch(option){
            case 'q':
                queueMode = true;
                queue_count++;
                break;
            
            case 's':
                stackMode = true;
                stack_count++; 
                break;
            
            case 'b':
                begin_word = optarg;
                break;
            
            case 'e':
                end_word = optarg;
                break;
            
            case 'o':
                if(*optarg == 'W'){
                    word_Out = true;
                } else if(*optarg == 'M'){
                    mod_Out = true;
                } else {
                    cerr << "Invalid output mode specified" << endl;
                    exit(1);
                }
                break;
            
            case 'c':
                to_change = true;
                break;
            
            case 'l':
                to_length = true;
                break;
            
            case 'p':
                to_swap = true;
                break;

            case 'h':
                cout << "This program reads a file of words used to search from the \n"
                     << "beginning word to the end word. It also reads the command line for \n"
                     << "exactly one of (stack or queue), both (begin and end), and \n "
                     << "at least one of (change, length, or swap). The output is optional \n"
                     << "but must include a (W|M) argument if in the command line. \n"
                     << endl;
                     exit(0);
        }
    }

    // Checks to see that exactly one (stack or queue) has been specified
    if((stack_count >= 1 && queue_count >= 1) || (stack_count == 0 && queue_count == 0)) {
        cerr << " (Conflicting or duplicate stack and queue specified) OR "
             << " (Must specify one of stack or queue)" << endl;

        exit(1);
    }

    if((stack_count > 1 || queue_count > 1)){
        cerr << " (Conflicting or duplicate stack and queue specified) OR "
             << " (Must specify one of stack or queue)" << endl;

        exit(1); 
    }

    // Checks to see if at least one morph mode has been specified
    if(to_change == false && to_length == false && to_swap == false) {
        cerr << "No morphing options given in the command line." << endl;
        exit(1);
    }

    // Sets the default output mode to (word Mode) if no output type specified
    if(word_Out == false && mod_Out == false) {
        word_Out = true;
    }

    // Checks to see if there is a begin and end word specified
    if(begin_word.empty() || end_word.empty()){
        cerr << "Beginning word not specified OR "
             << "Ending word not specified." << endl;
        exit(1);
    }   

    // Ensures that the begin and end word are not the same
    if(begin_word == end_word){
        cerr << "Begin and end word are the same (no duplicates)" << endl;
        exit(1);
    }

    // Ensures that to_length is on if the begin and end word have different lengths
    if((begin_word.size() != end_word.size()) && to_length == false){
        cerr << "The first and last words must have the same length when length mode is off" << endl;
        exit(1);
    }

}



void Letterman::readDict(){

    string dict_type;
    cin >> dict_type;

    // the first line determines if the dictionary is complex or simple
    if(dict_type == "C"){
        complex_type = true;
    } else {
        complex_type = false;
    }

    // reads in the word count and the rest of the line (ws)
    size_t word_count;
    cin >> word_count >> ws;
    dictionary.reserve(word_count);

    // reads the txt line by line and discards the line if it contains "//"
    string line;
    while(getline(cin, line)) {
        if(line[0] != '/'){
            if(complex_type){

                //Checks if the word has a & sign
                if(line.find('&') != line.npos) {

                    ampersand(line);

                } else if(line.find('[') != line.npos) {
                    
                    brackets(line);

                } else if(line.find('!') != line.npos) {

                    exclamation(line);

                } else if(line.find('?') != line.npos){

                    question(line);

                } else {

                    normal(line);
                }

            } else {
                
                normal(line);

            }
            
        } 
    }

    bool dict_has_begin = false;
    bool dict_has_end = false;

    for(size_t i = 0; i < dictionary.size(); i++){
        if(dictionary[i].word == begin_word){
            dict_has_begin = true;
            begin_index = i;
        }

        if(dictionary[i].word == end_word){
            dict_has_end = true;
            end_index = i;
        }
    }

    if(!dict_has_begin){
        cerr <<  "Beginning word does not exist in the dictionary. " << endl;
        exit(1);
    }

    if(!dict_has_end){
        cerr <<  "Ending word does not exist in the dictionary. " << endl;
        exit(1);
    }
}

void Letterman::search(){

    size_t current_index = 0;
    

    // places the begin_word as the first thing in the stack;

    container.push_back(begin_index);
    dictionary[begin_index].discovered = true;

    while(!(container.empty())){

        if(stackMode){

            current_index = container.back();
            container.pop_back();

        } else {

            current_index = container.front();
            container.pop_front();

        }

        for(size_t i = 0; i < dictionary.size(); i++){

            if(dictionary[i].discovered == false){

                if(dictionary[current_index].word.size() == dictionary[i].word.size()){

                    if(to_change){
                        if(changed(dictionary[current_index].word, dictionary[i].word)){
                            dictionary[i].discovered = true;
                            dictionary[i].past_word_index = current_index;
                            container.push_back(i);

                            if(dictionary[i].word == end_word){
                                found_last = true;
                                return;
                            }
                            break;
                        }

                    }

                        
                    if(to_swap){
                        if(swapped(dictionary[current_index].word, dictionary[i].word)){
                            dictionary[i].discovered = true;
                            dictionary[i].past_word_index = current_index;
                            container.push_back(i);

                            if(dictionary[i].word == end_word){
                                found_last = true;
                                return;
                            }

                            break;

                        }

                    }

                    break;

                } else if (to_length && dictionary[current_index].word.size() == dictionary[i].word.size() - 1){

                    if(inserted(dictionary[current_index].word, dictionary[i].word)){
                        dictionary[i].discovered = true;
                        dictionary[i].past_word_index = current_index;
                        container.push_back(i);

                        if(dictionary[i].word == end_word){
                            found_last = true;
                            return;
                        }
                        break;
                    }

                    break;

                } else if (to_length && dictionary[current_index].word.size() - 1 == dictionary[i].word.size()){

                    if(deleted(dictionary[current_index].word, dictionary[i].word)){
                        dictionary[i].discovered = true;
                        dictionary[i].past_word_index = current_index;
                        container.push_back(i);

                        if(dictionary[i].word == end_word){
                            found_last = true;
                            return;
                        }
                    }

                    break;
                }
            }



        }

    }

}

void Letterman::output(){


    if(!found_last) {

        int num_discovered = 0;

        for(size_t i = 0; i < dictionary.size(); i++){

            if(dictionary[i].discovered){

                num_discovered++;

            }

        }

        cout << "No solution, " << num_discovered << " words discovered.\n";

    } else if(word_Out) {

        vector<size_t> pathway;

        size_t words_in_morph = 0;
        size_t index = end_index;

        while(index != begin_index){
            pathway.push_back(index);
            index = dictionary[index].past_word_index;
        }

        words_in_morph = pathway.size()  + 1;

        // displaying the word output

        cout << "Words in morph: " << words_in_morph << "\n";
        cout << dictionary[begin_index].word << "\n";
        
        reverse(pathway.begin(), pathway.end());

        for(size_t i = 0; i < pathway.size(); i++){
            cout << dictionary[pathway[i]].word << "\n";
        }


    } else if(mod_Out) {

        vector<Mod_element> pathway;

        size_t words_in_morph = 0;
        size_t index = end_index;
        

        while(index != begin_index){

            
            size_t similar_index = dictionary[index].past_word_index;
            Mod_element add_mod;
            
            if(dictionary[index].word.size() == dictionary[similar_index].word.size()){
                
                size_t num_diff = 0;
                size_t diff_loc = 0;


                for(size_t i = 0; i < dictionary[index].word.size(); i++){

                    if(dictionary[index].word[i] != dictionary[similar_index].word[i]){
                        num_diff++;
                        diff_loc = i;
                    }
                }

                if(num_diff == 1){

                    add_mod.mod_letter = dictionary[index].word[diff_loc];
                    add_mod.mod_position = diff_loc;
                    add_mod.mod_type = 'c';

                } else {

                    add_mod.mod_position = diff_loc - 1;
                    add_mod.mod_type = 's';
                }

            // the error is HERE!!!

            } else if(dictionary[index].word.size() < dictionary[similar_index].word.size()) {

                size_t num_diff = 0;
                size_t diff_loc = 0;

                for(size_t i = 0; i < dictionary[index].word.size(); i++){

                    if(dictionary[index].word[i] != dictionary[similar_index].word[i]){
                        num_diff++;
                        diff_loc = i;
                        break;
                    }
                }

                if(num_diff == 0){
                    diff_loc = dictionary[index].word.size();
                }

                add_mod.mod_position = diff_loc;
                add_mod.mod_type = 'd';

            } else {
                
                size_t num_diff = 0;
                size_t diff_loc = 0;

                for(size_t i = 0; i < dictionary[similar_index].word.size(); i++){

                    if(dictionary[index].word[i] != dictionary[similar_index].word[i]){
                        num_diff++;
                        diff_loc = i;
                        break;
                    }
                }

                if(num_diff == 0){
                    diff_loc = dictionary[similar_index].word.size();
                }

                add_mod.mod_position = diff_loc;
                add_mod.mod_type = 'i';
                add_mod.mod_letter = dictionary[index].word[diff_loc];


            }

            // End of error!!!
 

            pathway.push_back(add_mod);
            index = similar_index;
        }

        words_in_morph = pathway.size() + 1;

        cout << "Words in morph: " << words_in_morph << "\n";
        cout << dictionary[begin_index].word << "\n";

        reverse(pathway.begin(), pathway.end());

        for(size_t i = 0; i < pathway.size(); i++){

            if(pathway[i].mod_type == 'c' || pathway[i].mod_type == 'i'){

                cout << pathway[i].mod_type << "," 
                     << pathway[i].mod_position << ","
                     << pathway[i].mod_letter << "\n";

            } else {

                cout << pathway[i].mod_type << ","
                     << pathway[i].mod_position << "\n";
            }
        }
    }
}






//PRIVATE FUNCTIONS

// functions for comparing two words during the search

// condition the two words have the same length
bool Letterman:: changed(const string &current, const string &check_word){


    int num_diff = 0;

    for(size_t i =0; i < current.size(); i++){

        if(current[i] != check_word[i]){

            num_diff++;

        }

    }

    if(num_diff != 1){

       return false;

    } else {
        
        return true;

    }

}

// condition the two words have the same length
bool Letterman:: swapped(const string &current, const string &check_word){

    size_t diff_index = 0;
    int num_diff = 0;

    for(size_t i = 0; i < current.size(); i++){

        if(current[i] != check_word[i]){

            diff_index = i;
            num_diff++;

        }
    }

    if(num_diff != 2){
        return false;
    } else {
        if(current[diff_index] != check_word[diff_index - 1] || current[diff_index - 1] != check_word[diff_index]){
            return false;
        } else {
            return true;
        }
    }

   
}

// condition the size of the current word is one less than the size of the word being checked
bool Letterman:: inserted(const string &current, const string &check_word){


    size_t j = 0;


    for(size_t i = 0; i < current.size(); i++){

        if(current[i] != check_word[j]){

            j++;

            if(j > i + 1){

                return false;

            }

           
            if(current[i] != check_word[j]){

                return false;

            }

        }

        j++;

    }

    return true;

}

// condition the size of the current word is one greater than the size of the word being checked
bool Letterman:: deleted(const string &current, const string &check_word){
   
    size_t j = 0;

    for(size_t i = 0; i < check_word.size(); i++){


        if(check_word[i] != current[j]){
            
            j++;
            
            if(j > i + 1){
                return false;
            }

            if(check_word[i] != current[j]){

                return false;

            }
        }

        j++;
    }

    return true;

}



// functions for adding in words to the dictionary 

void Letterman:: ampersand(string &line){
    line.erase(line.size() - 1, 1);

    Element normal_word;
    normal_word.discovered = false;
    normal_word.word = line;
    dictionary.push_back(normal_word);

    Element reversed_word;
    reverse(line.begin(), line.end());
    reversed_word.discovered = false;
    reversed_word.word  = line;
    dictionary.push_back(reversed_word);
}


void Letterman:: brackets(string &line){
    size_t first = line.find('[');
    size_t last = line.find(']');
    string first_part_word = line.substr(0, first);
    string last_part_word = line.substr(last + 1, line.size() - last);

    for(size_t i = 1; i < (last - first); i++){
        string word = first_part_word + line.at(first + i) + last_part_word;
        Element new_word;
        new_word.discovered = false;
        new_word.word = word;
        dictionary.push_back(new_word);

    }
}


void Letterman:: exclamation(string &line){

    size_t location = line.find('!') - 2;
    line.erase(line.find('!'), 1);

    Element normal_word;
    normal_word.discovered = false;
    normal_word.word = line;
    dictionary.push_back(normal_word);

    Element reversed_word;
    char temp = line.at(location);
    line.at(location) = line.at(location + 1);
    line.at(location + 1) = temp;
    reversed_word.discovered = false;
    reversed_word.word  = line;
    dictionary.push_back(reversed_word);

}


void Letterman:: question(string &line){

    size_t location = line.find('?');
    line.erase(location, 1);
    
    Element short_word;
    short_word.discovered = false;
    short_word.word = line;
    dictionary.push_back(short_word);

    Element long_word;
    char letter = line.at(location - 1);
    string s(1, letter);
    line.insert(location, s);
    long_word.discovered = false;
    long_word.word = line;
    dictionary.push_back(long_word);
}


void Letterman:: normal(string &line){

    Element new_word;
    new_word.word = line;
    new_word.discovered = false;
    dictionary.push_back(new_word);

}


