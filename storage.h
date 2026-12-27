#include <unordered_map>
#include <variant>
#include <string>
#include <map>
#include <unordered_set>
#include <deque>
#include <fstream>
using namespace std;

#define ll long long int
#define ull unsigned ll

using Value_t = variant<
    string,
    deque<string>,
    unordered_set<string>,
    unordered_map<string,string>,
    multimap<ull,string>
>;

struct Storage
{
    unordered_map<string,Value_t> data;
    size_t occupied_mem=0;

    int serialize(ofstream&file); // returns 0 on success, -1 on error
    int deserialize(ifstream&file); // returns 0 on success, -1 on error
};
