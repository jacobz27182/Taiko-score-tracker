#include <algorithm>
#include <iostream>
#include "constants.h"
#include "helpers.h"

using namespace std;

bool ask_int(string message, int& dest, bool& repeat){
    if (!repeat){
        cout << message << endl << YOU;
    }
    repeat = true;
    
    string dest_s;
    getline(cin, dest_s);

    try {
        dest = stoi(dest_s);
        return true;
    } catch (invalid_argument& e){
        return false;
    } catch (out_of_range& e){
        dest = -1;
        return true;
    }
    
}

void ask_char(string message, char& dest, bool& repeat){
    if (!repeat){
        cout << message << endl << YOU;
    }
    repeat = true;

    string char_s;
    getline(cin,char_s);
    dest = char_s[0];
    return;
}

void ask_yn(string message, bool& dest){
    cout << message << endl << YOU;
    char decision;
    bool repeat = true;
    while (1){
        ask_char("",decision,repeat);
        decision = toupper(decision);
        if (decision == 'Y'){
            dest = true;
            return;
        } else if (decision == 'N'){
            dest = false;
            return;
        } else {
            cout << endl << YOU;
        }
    }
}

void clean_up_whitespace(string &message){
    replace(message.begin(),message.end(),'\t',' ');

    message.erase(message.find_last_not_of(' ') + 1);

    message.erase(0, message.find_first_not_of(' '));

    bool charged = false;
    for (unsigned int i=0; i<message.size(); i++){
        if(message[i] == ' '){
            if (!charged){
                charged = true;
            } else {
                message.erase(i,1);
                i--;
            }
        } else {
            charged = false;
        }
    }
}

void apply_search_mask(array<array<bool,NUMBER_OF_LEVELS>,10>& mask, MASK_MODE_t mask_mode, const string& op, int value){
    int flip_count = 0;
    bool flip = false;
    while (op[flip_count] == '!'){ //just to fuck around lmao
        flip ^= true;
        flip_count++;
    }
    
    int i,j;
    int& relevant_idx = (mask_mode == MASK_MODE_STAR) ? i : j;

    string sub_operator = op.substr(flip_count); 
    
    for (i=0; i<10; i++){
        for (j=0; j<NUMBER_OF_LEVELS; j++){
            bool& mask_value = mask.at(i).at(j);

            if (sub_operator == ">"){
                mask_value = (mask_value && (flip^(relevant_idx > value)));
            } else if (sub_operator == ">="){
                mask_value = (mask_value && (flip^(relevant_idx >= value)));
            } else if (sub_operator == "<"){
                mask_value = (mask_value && (flip^(relevant_idx < value)));
            } else if (sub_operator == "<="){
                mask_value = (mask_value && (flip^(relevant_idx <= value)));
            } else if ((sub_operator == "==") || (sub_operator == "=")){
                mask_value = (mask_value && (flip^(relevant_idx == value)));
            } else {
                cerr << "invalid operator\n";
            }
        }
    }    

}

bool check_validity_of_operator(string &op){
    int flip_count = 0;
    while (op[flip_count] == '!'){ //just to fuck around lmao
        flip_count++;
    }

    string sub_operator = op.substr(flip_count); 

    if (sub_operator == ">"){
    } else if (sub_operator == ">="){
    } else if (sub_operator == "<"){
    } else if (sub_operator == "<="){
    } else if ((sub_operator == "==") || (sub_operator == "=")){
    } else {
        return false; //invalid operator!
    }
    return true;
}