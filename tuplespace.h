#ifndef TUPLESPACE_H
#define TUPLESPACE_H

#include <any>
#include <vector>
#include <string>
#include <mutex>
#include <condition_variable>
#include <random>

using std::string;
using std::vector;
using std::any;

using Tuple = vector<any>;

// TupleSpace class definition
class TupleSpace {
    public:
        TupleSpace();

        void out(const vector<any>& tuple_data);
        vector<any> rd(const vector<any>& match_values);
        vector<any> in(const vector<any>& match_values);

    private:
        vector<Tuple> tuples;
        std::mutex m;
        std::condition_variable condition_var;
        std::mt19937_64 rng;

        static bool match_element(const any& element, const any& client_values);
};

// Global instance of TupleSpace
extern TupleSpace globalTupleSpace;

// Helper functions
Tuple parse_tuple(const string& input, bool is_wildcard_field);
string describe_tuple(const Tuple& tuple_data);

#endif
