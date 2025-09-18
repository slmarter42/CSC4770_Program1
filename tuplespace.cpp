#include "tuplespace.h"
#include <sstream>
#include <stdexcept>
#include <iostream>

using namespace std;

/*
Function: bool TupleSpace::match_element (const any& element, const any& client_values)
Author: Seth Marter

Parameters: const any& element - element from stored tuple
            const any& client_values - values from client storage (may be wildcard)
Description: Compares a stored tuple element with a client element pattern, supporting wildcards.
Returns: bool - true if elements match, false otherwise
*/
bool TupleSpace::match_element(const any& element, const any& client_values){
    if (!client_values.has_value()) return true; // wildcard
    if (element.type() != client_values.type()) return false;
    // compare based on type (int64_t, double, string supported)
    if (element.type() == typeid(int64_t)) return any_cast<int64_t>(element) == any_cast<int64_t>(client_values);
    if (element.type() == typeid(double)) return any_cast<double>(element) == any_cast<double>(client_values);
    if (element.type() == typeid(string)) return any_cast<string>(element) == any_cast<string>(client_values);
    return false;
}

// constructor
TupleSpace::TupleSpace() : rng(random_device{}()) {}

/*
Method: void TupleSpace::out (const vector<any>& tuple_data)
Author: Seth Marter

Parameters: const vector<any>& tuple_data - tuple to add to the space
Description: Adds a new tuple to the tuple space and notifies waiting threads.
Returns: none
*/
void TupleSpace::out(const vector<any>& tuple_data){
    try{
        // use lock_guard for exception safety on mutex
        lock_guard<mutex> lk(m);
        tuples.push_back(tuple_data); // add tuple with push_back
    } catch (const exception& e){
        throw runtime_error(string("Failed to add tuple: ")+e.what());
    }
    // notify one waiting thread
    condition_var.notify_all();
}

/*
Method: vector<any> TupleSpace::rd (const vector<any>& match_values)
Author: Seth Marter

Parameters: const vector<any>& match_values - pattern to match tuples against (may include wildcards)
Description: Reads (without removing) a tuple matching the given pattern, blocking if none found.
Returns: vector<any> - the matched tuple
*/
vector<any> TupleSpace::rd(const vector<any>& match_values){
    // use unique_lock to unlock and relock mutex around wait
    unique_lock<mutex> lk(m);
    condition_var.wait(lk, [&]{

        // check if any tuple matches using range of tuples
        for(auto& curr_tuple:tuples){
            // skip tuples of different size
            if(curr_tuple.size() != match_values.size()){
                continue;
            }
            
            // check each element for match
            bool found = true;
            for(size_t i = 0; i < curr_tuple.size(); i++){
                if(!match_element(curr_tuple[i], match_values[i])){
                    found = false;
                    break;
                }
            }
            if (found) return true;
        }
        return false;
    });

    // collect all matching tuple indices
    vector<size_t> matches;
    for(size_t i = 0; i < tuples.size(); i++){
        auto& curr_tuple = tuples[i];
        // skip tuples of different size
        if(curr_tuple.size() != match_values.size()){
            continue;
        }

        // check each element for match
        bool found = true;
        for(size_t j = 0; j < curr_tuple.size(); j++){
            if(!match_element(curr_tuple[j], match_values[j])){
                found = false;
                break;
            }
        }
        // add tuple if match found
        if(found) matches.push_back(i);
    }

    // randomly select one of the matching tuples
    uniform_int_distribution<size_t> dist(0, matches.size()-1);
    return tuples[matches[dist(rng)]];
}

/*
Method: vector<any> TupleSpace::in (const vector<any>& match_values)
Author: Seth Marter

Parameters: const vector<any>& match_values - pattern to match tuples against (may include wildcards)
Description: Reads and removes a tuple matching the given pattern, blocking if none found.
Returns: vector<any> - the matched tuple
*/
vector<any> TupleSpace::in(const vector<any>& match_values){
    // use unique_lock to unlock and relock mutex around wait
    unique_lock<mutex> lk(m);
    condition_var.wait(lk, [&]{

        // check if any tuple matches using range of tuples
        for(auto& curr_tuple:tuples){
            if(curr_tuple.size() != match_values.size()){
                continue;
            }
            // check each element for match
            bool found = true;
            for(size_t i = 0; i < curr_tuple.size(); i++)
                if (!match_element(curr_tuple[i], match_values[i])){
                    found = false;
                    break;
                }
            // return true if a match is found
            if (found) return true;
        }
        return false;
    });

    // collect all matching tuple indices
    vector<size_t> matches;
    for(size_t i = 0; i < tuples.size(); i++){
        auto& curr_tuple = tuples[i];

        // skip tuples of different size
        if(curr_tuple.size()!=match_values.size()){
            continue;
        }

        // check each element for match
        bool found=true;
        for(size_t j = 0; j < curr_tuple.size(); j++){
            if(!match_element(curr_tuple[j], match_values[j])){
                found = false;
                break;
            }
        }
        // add tuple to matches list if found
        if (found) matches.push_back(i);
    }

    // randomly select one of the matching tuples and remove it from storage
    uniform_int_distribution<size_t> dist(0,matches.size()-1);
    size_t idx=matches[dist(rng)];
    Tuple result=tuples[idx];
    tuples.erase(tuples.begin()+idx);

    return result;
}

// --- Helper Functions ---
// Author: Seth Marter

/*
Parameters: const string& token - token string to parse
Returns: any - parsed token as any type (int64_t, double, string, or empty for wildcard)
*/
static any parse_token(const string& token, bool /*is_wildcard_field*/){
    if (token=="?") return any{}; // empty any = wildcard
    if (token.size() > 1 && token.front()== '"' && token.back() == '"') return token.substr(1, token.size()-2); // string, remove quotes
    
    // try parsing as int64_t
    try{
        size_t pos;
        int64_t value = stoll(token, &pos);
        if (pos==token.size()) return value;
    }catch(...)
    {}
    // try parsing as double
    try{
        size_t pos;
        double dbl = stod(token, &pos);
        if (pos==token.size()) return dbl;
    }catch(...)
    {}
    
    return token;
}

/*
Parameters: const string& input - input string representing the tuple
            bool is_wildcard_field - indicates if parsing a template (supports wildcards)
Returns: Tuple - parsed tuple as a vector of any types
*/
Tuple parse_tuple(const string& input, bool is_wildcard_field){
    // remove surrounding parentheses if present
    string s = input;
    size_t left_paren = s.find('(');
    size_t right_paren=s.find_last_of(')');

    // check if both parentheses are valid
    if(left_paren != string::npos && right_paren != string::npos){
        s = s.substr(left_paren+1,right_paren-left_paren-1);
    }

    Tuple parsed_tuple;
    stringstream ss(s);
    string token;
    // split by commas
    while(getline(ss,token,',')){
        size_t start = token.find_first_not_of(" \t");
        size_t end = token.find_last_not_of(" \t");
        if(start == string::npos){
            token = "";
        }
        else{
            // trim whitespace
            token = token.substr(start, end - start + 1);
        }
        parsed_tuple.push_back(parse_token(token, is_wildcard_field));
    }
    return parsed_tuple;
}

/*
Parameters: const any& a - any type to describe
Returns: string - readable description of the any type
*/
static string describe_any(const any& a){
    // check for empty any (wildcard)
    if (!a.has_value()) return "?";
    if (a.type() == typeid(int64_t)) return "int64 " + to_string(any_cast<int64_t>(a));
    if (a.type() == typeid(double)) return "double " + to_string(any_cast<double>(a));
    // for strings, add quotes for clarity
    if (a.type() == typeid(string)){
        string s = any_cast<string>(a);
        return "string \"" + s + "\"";
    }
    return "?";
}

/*
Parameters: const Tuple& tuple_data - tuple to describe
Returns: string - description of the tuple
*/
string describe_tuple(const Tuple& tuple_data){
    string result;
    for (size_t i = 0; i < tuple_data.size(); i++){
        // use the above helper to describe each element
        result += describe_any(tuple_data[i]);

        // add and if not last element for readability
        if (i + 1 < tuple_data.size()){
            result += " and ";
        }
    }
    
    return result;
}

// Global instance for server.cpp
TupleSpace globalTupleSpace;
