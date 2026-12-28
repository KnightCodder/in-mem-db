#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

#define ll long long int
#define MAX_ARRAY_LENGTH 1000
#define MAX_STRING_LENGTH 10000
#define IN_QUEUE_CAPACITY 100

struct Request
{
    int fd;
    vector<string> req;
};

struct Connection
{
    string str;
    ll arraylen=0;
    ll stringlen=0;
    int state=0;
    vector<string> req;
    bool readingFinished=false;
    bool isStrLen=false;
    ll arridx=0;
    ll stridx=0;
};

struct ConnectionTable
{
    unordered_map<int,Connection> table; // key:fd , value:connection data
};