#include <fstream> 
#include <sstream> 
#include <iostream> 
#include <array>
#include <cctype> 
#include <ctime>
#include <algorithm>
#include <iomanip>
#include <strings.h>
#include "constants.h"
#include "helpers.h"
#include "taiko.h"

/*
TODO:
1. Make for a 2d search mask array [DONE]
2. Add || operator [DONE]
3. Make mask vector functionality [DONE]
4. Make aggregate mask filling logic [DONE]
4. Make search results conform to new mask
*/

TaikoDatabase::TaikoDatabase(string file_name) : filename(file_name){
	/*
    Tally: tally[star][level]
    */

    ifstream data_file;
    
    data_file.open(filename,ios::in);
    if (!data_file.is_open()){
		cout << "file open error" << endl;
        return;
    }

    string line;
    
    for(int i=1;getline(data_file,line);i++){
        stringstream ss(line);
        string title;
        string stars_s;
        int stars;
        char level;
        char junk_c = 0;
        bool junk = false;
        getline(ss,title,'\t');
        getline(ss,stars_s,'\t');
        ss.get(level);
        ss.get(junk_c); //this is a bandaid fix but its good for now.

        if (junk_c == '@'){
            junk = true;
        }

        level = toupper(level);
        if (!is_this_level_valid(level)){
            cout << "Warning: Ignored reading line " << i << "as it was invalid" << endl;
            continue;
        }

        clean_up_whitespace(title);
        transform(title.begin(), title.end(), title.begin(), [](unsigned char c) {
            return tolower(c);
        });

        try{
            stars = stoi(stars_s);
        }  catch (invalid_argument& e) {
            cout << "Warning: Ignored reading line " << i << "as it was invalid" << endl;
            continue;
        }
        if (stars<1||stars>10){
            cout << "Warning: Ignored reading line " << i << "as it was invalid" << endl;
            continue;
        }
        if (does_it_exist(title)){
            cout << "Warning: Found (and removed) duplicate entry " << title <<". Info on this song may be innacurate" << endl;
            continue;
        }

        Song song = {title,stars,level,junk};

        auto result = database.insert(song);
        catalogue[title] = result.first;

        if (!song.junk){
            tally[stars-1][level-'A']++;
        }
    }

    data_file.close();
    return;
}

//string vector of search results
vector<string> TaikoDatabase::search(stringstream& term){
	/*
    Allowed operators:
    >
    <
    >=
    <=
    ==
    !=
    */

    vector<array<array<bool,NUMBER_OF_LEVELS>,10> > masks;

    array<array<bool,NUMBER_OF_LEVELS>,10> aggregate_mask; //well fill this later

    bool new_product = true; //product as in SOP logic

    string specifier;
    bool no_term = false;
    bool first_spec = true; //used to check if we have a -a or -j term

    bool j_mask = false;
    bool a_mask = false;

    for (;1;first_spec=false){ //read specifier by specifier
        if (!(term >> specifier)){
            //in this situation, there is no title
            no_term = true;
            break;
        }

        transform(specifier.begin(), specifier.end(), specifier.begin(), [](unsigned char c) {
            return tolower(c);
        });

        if (specifier[0] == '\\'){//escape character
            specifier.erase(0,1);
            break;
        }

        //heres what i think. If the syntac is fucked we just accept the term as a literal search term.
        if (first_spec && (specifier.size() == 2)){
            if (specifier == "-a"){
                a_mask = true;
                continue;
            } else if (specifier == "-j"){
                j_mask = true;
                continue;
            }
            //else, continue logic like normal
        }

        if ((specifier == "stars")||(specifier=="level")){
            cout << "Note: treating \"" + specifier + " \" as a literal search term. To suppress this warning use \\" + specifier << endl;
            break;
        }

        if ((specifier == "|") || (specifier == "||")){ //or operator
            new_product = true;
            continue; //move to next specifier
        }

        size_t found_star = specifier.find("stars");
        if (found_star == 0){//read star specifier
            bool valid = true;
            string star_op;
            string star_num;
            SearchState state = SearchState::Operator;
            unsigned int i=5;
            while (i<specifier.size()){ 
                if (state==SearchState::Operator){ //Read until we hit a digit
                    char op_char = specifier[i];
                    
                    if (isdigit(op_char)){
                        star_num += op_char;
                        state = SearchState::Number;
                        i++;
                        continue;
                    }

                    star_op += op_char;
                    i++;
                }

                if (state == SearchState::Number){//Read a star count
                    char num_char = specifier[i];

                    if (isdigit(num_char)){
                        star_num += num_char;
                        i++;
                        continue;
                    }

                    cout << "Warning: Ignored specifier: \"" << specifier << "\" as it is invalid. (Use \\stars if your song name begins with \"stars\")" << endl;
                    // valid = false;
                    continue;
                }
            }    
            
            if (star_num.empty()){
                valid = false;

            } else if ((stoi(star_num)>10) || (stoi(star_num)==0)){
                valid = false;
            } 

            if (valid){
                valid = check_validity_of_operator(star_op);
            }

            if (!valid){
                cout << "Warning: Ignored specifier: \"" << specifier << "\" as it is invalid. (Use \\stars if your song name begins with \"stars\")" << endl;   
                continue;
            }

            //now if we reach here, it is valid
            if (new_product){
                new_product = false;
                masks.resize(masks.size()+1);
                for (int i=0; i<10; ++i){
                    masks.back()[i].fill(true);
                }
            }

            apply_search_mask(masks.back(),MASK_MODE_STAR,star_op,stoi(star_num)-1);
            continue;   //read next specifier
        }

        size_t found_level = specifier.find("level");
        if (found_level == 0){ //read level specifier
            bool valid = true;
            string level_op;
            char level_num = '_'; //by defauly its invalid
            unsigned int i=5;
            while (i<specifier.size()){ 
                //Read until we hit a level
                char op_char = toupper(specifier[i]);
                
                if (is_this_level_valid(op_char)){
                    level_num = op_char;
                    break;
                }

                level_op += op_char;
                i++;
            }

            if (level_num == '_'){
                valid = false;
            }

            if (valid){
                valid = check_validity_of_operator(level_op);
            }

            if (!valid){
                cout << "Warning: Ignored specifier: \"" << specifier << "\" as it is invalid. (Use \\level if your song name begins with \"level\")" << endl;   
                continue;
            }

            //now if we reach here, it is valid
            if (new_product){
                new_product = false;
                masks.resize(masks.size()+1);
                for (int i=0; i<10; ++i){
                    masks.back()[i].fill(true);
                }
            }

            apply_search_mask(masks.back(),MASK_MODE_LEVEL,level_op,level_num-'A');

            continue;   //read next specifier
        }

        //in this situation, specifier holds the first word of the title
        break; 
    }
    string rest_of_term;
    getline(term,rest_of_term);

    string target;
    if (!no_term){
        target = specifier + rest_of_term;
    }

    transform(target.begin(), target.end(), target.begin(), [](unsigned char c) {
        return tolower(c);
    });

    //aggregate masks
    if (masks.size() == 0){
        //no specifiers, all 1
        for (int i=0; i<10; ++i){
            aggregate_mask[i].fill(true);
        }
    } else {
        //logical OR specifiers together
        for (int i=0; i<10; ++i){
            aggregate_mask[i].fill(false);
        }
    }

    for (auto& mask : masks){
        for (int i=0; i<10; ++i){
            for (int j=0; j<NUMBER_OF_LEVELS; ++j){
                aggregate_mask.at(i).at(j) |= mask.at(i).at(j);
            }
        }
    }

    map<size_t,vector<string>> results;

    cout << HLINE << endl;
    int cnt = 0;

    for (const Song& song : database){
        if (!aggregate_mask.at(song.stars-1).at(song.level-'A')){
            continue;
        }

        //select:
        //(!junk)^j + a
        if (! ( ((!song.junk)^j_mask) || a_mask ) ){
            continue;
        }

        size_t pos = song.title.find(target);
        if (pos != string::npos){ // find
            results[pos].push_back(song.title);
        }
    }

    vector<string> results_index;
    for (const auto& [position, list_of_results] : results){
        for (string ttl : list_of_results){
            results_index.push_back(ttl);

            cout << cnt++ << ": " << catalogue[ttl]->level 
            << ": (" << catalogue[ttl]->stars << "☆) " << catalogue[ttl]->title;
            if (catalogue[ttl]->junk){
                cout << " [JUNK]";
            }
            cout << endl;
        } 
    }

	return results_index;
}

void TaikoDatabase::save(){
    ofstream output_file;
    output_file.open(filename,ios::out);
    for (const Song& song : database){
        string levelthingy;
        if (song.junk){
            levelthingy = {song.level,'@'};
        } else {
            levelthingy = {song.level};
        };

        output_file << song.title << "\t" << song.stars << "\t" << levelthingy << "\t" << endl;
    } 
    output_file.close();

}

void TaikoDatabase::save(const string& file_name){
    ofstream output_file;
    output_file.open(file_name,ios::out);
    for (const Song& song : database){
        string levelthingy;
        if (song.junk){
            levelthingy = {song.level,'@'};
        } else {
            levelthingy = {song.level};
        };

        output_file << song.title << "\t" << song.stars << "\t" << levelthingy << "\t" << endl;
    } 
    output_file.close();

}

string TaikoDatabase::backup(){
    time_t now = time(0);
    tm *ltm = localtime(&now);
    int year = 1900 + ltm->tm_year;
    int month =  1 + ltm->tm_mon;
    int day = ltm->tm_mday;

    string backup_filename = (string)"backups/" + filename +  "_backup_" + to_string(year) + "_" 
        + to_string(month) + "_" + to_string(day) + ".tsv";
    
    save(backup_filename);
	return backup_filename;
}

void TaikoDatabase::add_new_song(const Song& song){
    // if (does_it_exist(song.title)){
    //     cout << "WHAT THE FUCK, WHY DOES THIS SONG ALREADY EXIST" << endl;
    //     return;
    // }
    // if (!is_this_level_valid(song.level)){
    //     cout << "WHAT THE FUCK, WHY DOES THIS SONG HAVE AN INVALID LEVEL" << endl;
    //     return;
    // }
    // if ((song.stars < 1) || (song.stars > 10)){
    //     cout << "WHAT THE FUCK, WHY DOES THIS SONG HAVE AN INVALID LEVEL" << endl;
    //     return;
    // }

    auto result = database.insert(song);
    catalogue[song.title] = result.first;
    
    if (!song.junk){
        tally[song.stars-1][song.level-'A']++;
    }

    if (track_changes){
        if (++time_in_changelog != (long int)changelog.size()){
            changelog.erase(changelog.begin() + time_in_changelog, changelog.end());    
        }
        changelog.resize(changelog.size()+1);
        changelog.at(time_in_changelog) = Change{{},song};
    }
}

void TaikoDatabase::delete_song(const string& title){
    // if (!does_it_exist(title)){
    //     cout << "WHAT THE FUCK. TRIED TO DELETE INVALID TITLE" << endl;
    //     return;
    // }

    set<Song>::const_iterator song_to_delete = catalogue[title];

    if (!(song_to_delete->junk)){
        tally[song_to_delete->stars-1][song_to_delete->level-'A']--;
    } 

    if (track_changes){
        if (++time_in_changelog != (long int)changelog.size()){
            changelog.erase(changelog.begin() + time_in_changelog, changelog.end());    
        }
        changelog.resize(changelog.size()+1);

        changelog.at(time_in_changelog) = Change{*song_to_delete,{}};
    }

    database.erase(*song_to_delete);
    catalogue.erase(title);
}

void TaikoDatabase::replace_song(const string& old_song, const Song& new_song){
    if (track_changes){
        if (++time_in_changelog != (long int)changelog.size()){
            changelog.erase(changelog.begin() + time_in_changelog, changelog.end());    
        }
        changelog.resize(changelog.size()+1);
        changelog.at(time_in_changelog) = Change{*catalogue[old_song],new_song};
    }

    if (track_changes){
        track_changes = false;
        delete_song(old_song);
        add_new_song(new_song);
        track_changes = true;
    } else {
        delete_song(old_song);
        add_new_song(new_song);
    }
}

void TaikoDatabase::help(stringstream& term){
    string type_of_help;

    term >> type_of_help;

    string message_filename;
    if (type_of_help == "levels"){
        message_filename = "src/Messages/levels_help.txt";

    } else if (type_of_help == "gngr") {
        message_filename = "src/Messages/gngr_help.txt";

    } else {
        message_filename = "src/Messages/G_help.txt";
    }
    ifstream message(message_filename);
    string line;

    cout << HLINE << endl;
    while (getline(message, line)){
        cout << line << endl;
    }

    message.close();

}

void TaikoDatabase::show_levels(){
    cout << HLINE << endl << "LEVELS: " << endl;
    cout << "Levels are defined with 3 thresholds: GNGR, ";
}

void TaikoDatabase::display_stats(){
    //tally[stars][level]
    vector<int> agg(NUMBER_OF_LEVELS);
    constexpr int chart_width = 100;

    //PER STAR STATS
    cout << HLINE << endl << HLINE << endl << "STAR BY STAR OVERVIEW" << endl;
    vector<int> per_star(NUMBER_OF_LEVELS);
    for (int stars = 1; stars <= 10; stars++){
        int total = 0;
        for (char lv = 'A'; lv<=max_allowed_level; lv++){
            int count = tally[stars-1][lv-'A'];
            per_star[lv-'A'] = count;
            total += count;
            agg[lv-'A'] += count;
        }
        total = total ? total : 1;
        cout << stars << "☆:" << endl;

        int bar_length; //print bars
        for (char lv = 'A'; lv<=max_allowed_level; lv++){
            cout << lv << "|";
            float portion = (float)per_star[lv-'A']/total;
            bar_length = (int)(portion*chart_width);
            for (int i=0; i<bar_length; i++){
                cout << "█";
            }
            cout << per_star[lv-'A'] << " (" << fixed << setprecision(1) << portion*100 << "%)";
            cout << endl;
        }
        cout << HLINE << endl;

    }

    //AGGREGATE STATS
    cout << HLINE << endl << "TOTAL OVERVIEW" << endl;

    for (char lv = 'A'; lv<=max_allowed_level; lv++){
        cout << lv << "|";
        float portion = database.empty() ? 0.0f : (float)agg[lv-'A'] / database.size();
        int bar_length = (int)(portion*chart_width);
        for (int i=0; i<bar_length; i++){
            cout << "█";
        }
        cout << agg[lv-'A'] << " (" << fixed << setprecision(1) << portion*100 << "%)";
        cout << endl;
    }
    cout << HLINE << endl;

    

}

bool TaikoDatabase::does_it_exist(const string& title){
    return (catalogue.find(title) != catalogue.end());
}

const Song TaikoDatabase::lookup(const string& title){
    Song ans;
    if (does_it_exist(title)){
        ans = *catalogue[title];    
    }
    return ans;
}

bool TaikoDatabase::is_this_level_valid(char lv){
    if ((lv < min_allowed_level) || (lv  > max_allowed_level)){
        return false;
    }
    return true;
}

int TaikoDatabase::undo(int amount){
    int i;
    track_changes = false;

    for (i=0; i<amount; i++){

        if (time_in_changelog==-1){
            break;
        }

        Change change = changelog.at(time_in_changelog--);

        if (change.before.title.empty()){ //this is an addition, invert it with a deletion
            delete_song(change.after.title);
        } else if (change.after.title.empty()){ //this is a deletion, invert it with a addition
            add_new_song(change.before);
        } else { //this is a replacement, simply swap.
            replace_song(change.after.title,change.before);
        }
    }

    track_changes = true;
    return i;
}

int TaikoDatabase::redo(int amount){
    int i;
    track_changes = false;

    for (i=0; i<amount; i++){
        if (time_in_changelog+1==(long int)changelog.size()){ //nothing left to redo
            break;
        }
        Change change = changelog.at(++time_in_changelog);

        if (change.before.title.empty()){ //this is an addition
            add_new_song(change.after);
        } else if (change.after.title.empty()){ //this is a deletion
            delete_song(change.before.title);
        } else { //this is a replacement
            replace_song(change.before.title,change.after);
        }
    }

    track_changes = true;
    return i;
}