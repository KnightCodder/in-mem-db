#include "storage.h"

int Storage::serialize(ofstream&file) 
{
    u_int64_t totaldata=data.size();
    if (not file.write(reinterpret_cast<const char*>(&totaldata),sizeof(totaldata))) return 1;
    for(auto const& [key,value]:data)
    {
        u_int64_t keysize=key.size();
        if (not file.write(reinterpret_cast<const char*>(&keysize),sizeof(keysize))) return 1;
        if (not file.write(reinterpret_cast<const char*>(key.data()),sizeof(char)*keysize)) return 1;
        
        if (holds_alternative<string>(value))
        {
            u_int8_t t = 0;
            if (not file.write(reinterpret_cast<const char*>(&t),sizeof(t))) return 1;
            u_int64_t sz=(get<string>(value)).size();
            if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
            if (not file.write(reinterpret_cast<const char*>((get<string>(value)).data()),sz*sizeof(char))) return 1;
        }
        else if (holds_alternative<deque<string>>(value))
        {
            u_int8_t t = 1;
            if (not file.write(reinterpret_cast<const char*>(&t),sizeof(t))) return 1;
            u_int64_t sz=(get<deque<string>>(value)).size();
            if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
            for(string const&str : get<deque<string>>(value))
            {
                u_int64_t sz=str.size();
                if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
                if (not file.write(reinterpret_cast<const char*>(str.data()),sz*sizeof(char))) return 1;
            }
        }
        else if (holds_alternative<unordered_set<string>>(value))
        {
            u_int8_t t = 2;
            if (not file.write(reinterpret_cast<const char*>(&t),sizeof(t))) return 1;
            u_int64_t sz=(get<unordered_set<string>>(value)).size();
            if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
            for(string const&str : get<unordered_set<string>>(value))
            {
                u_int64_t sz=str.size();
                if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
                if (not file.write(reinterpret_cast<const char*>(str.data()),sz*sizeof(char))) return 1;
            }
        }
        else if (holds_alternative<unordered_map<string,string>>(value))
        {
            u_int8_t t = 3;
            if (not file.write(reinterpret_cast<const char*>(&t),sizeof(t))) return 1;
            u_int64_t sz=(get<unordered_map<string,string>>(value)).size();
            if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
            for(auto const& [str1, str2] : get<unordered_map<string,string>>(value))
            {
                u_int64_t sz=str1.size();
                if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
                if (not file.write(reinterpret_cast<const char*>(str1.data()),sz*sizeof(char))) return 1;

                sz=str2.size();
                if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
                if (not file.write(reinterpret_cast<const char*>(str2.data()),sz*sizeof(char))) return 1;
            }
        }
        else if (holds_alternative<multimap<double,string>>(value))
        {
            u_int8_t t = 4;
            if (not file.write(reinterpret_cast<const char*>(&t),sizeof(t))) return 1;
            u_int64_t sz=(get<multimap<double,string>>(value)).size();
            if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
            for(auto const& [score, str2] : get<multimap<double,string>>(value))
            {
                if (not file.write(reinterpret_cast<const char*>(&score),sizeof(score))) return 1;
    
                sz=str2.size();
                if (not file.write(reinterpret_cast<const char*>(&sz),sizeof(sz))) return 1;
                if (not file.write(reinterpret_cast<const char*>(str2.data()),sz*sizeof(char))) return 1;
            }
        }
        else
        {
            return 1;
        }
    }

    return 0;
}

int Storage::deserialize(ifstream&file)
{
    u_int64_t datacount=0;
    if (not file.read(reinterpret_cast<char*>(&datacount),sizeof(u_int64_t))) return 0;
    
    for (size_t i = 0; i < datacount; i++)
    {
        u_int64_t keysize;
        if (not file.read(reinterpret_cast<char*>(&keysize),sizeof(u_int64_t))) return 1;
        string key;
        key.resize(keysize);
        if (not file.read(reinterpret_cast<char*>(key.data()),sizeof(char)*keysize)) return 1;
        u_int8_t t;
        if (not file.read(reinterpret_cast<char*>(&t),sizeof(u_int8_t))) return 1;
        

        occupied_mem+=keysize;
        if (t==0)
        {
            u_int64_t sz;
            if (not file.read(reinterpret_cast<char*>(&sz),sizeof(u_int64_t))) return 1;
            string str;
            str.resize(sz);
            if (not file.read(reinterpret_cast<char*>(str.data()),sizeof(char)*sz)) return 1;
            
            data.emplace(move(key),move(str));
            occupied_mem+=sz;
        }
        else if (t==1)
        {
            u_int64_t len;
            if (not file.read(reinterpret_cast<char*>(&len),sizeof(u_int64_t))) return 1;
            deque<string> dq;
            for (size_t j = 0; j < len; j++)
            {
                u_int64_t sz;
                if (not file.read(reinterpret_cast<char*>(&sz),sizeof(u_int64_t))) return 1;
                string str;
                str.resize(sz);
                if (not file.read(reinterpret_cast<char*>(str.data()),sizeof(char)*sz)) return 1;
                
                dq.emplace_back(move(str));
                occupied_mem+=sz;
            }
            data.emplace(move(key),move(dq));
        }
        else if (t==2)
        {
            u_int64_t len;
            if (not file.read(reinterpret_cast<char*>(&len),sizeof(u_int64_t))) return 1;
            unordered_set<string> dq;
            for (size_t j = 0; j < len; j++)
            {
                u_int64_t sz;
                if (not file.read(reinterpret_cast<char*>(&sz),sizeof(u_int64_t))) return 1;
                string str;
                str.resize(sz);
                if (not file.read(reinterpret_cast<char*>(str.data()),sizeof(char)*sz)) return 1;
                
                dq.emplace(move(str));
                occupied_mem+=sz;
            }
            data.emplace(move(key),move(dq));
        }
        else if (t==3)
        {
            u_int64_t len;
            if (not file.read(reinterpret_cast<char*>(&len),sizeof(u_int64_t))) return 1;
            unordered_map<string,string> dq;
            for (size_t j = 0; j < len; j++)
            {
                u_int64_t sz;
                if (not file.read(reinterpret_cast<char*>(&sz),sizeof(u_int64_t))) return 1;
                string str;
                str.resize(sz);
                if (not file.read(reinterpret_cast<char*>(str.data()),sizeof(char)*sz)) return 1;
                occupied_mem+=sz;
                
                if (not file.read(reinterpret_cast<char*>(&sz),sizeof(u_int64_t))) return 1;
                string str1;
                str1.resize(sz);
                if (not file.read(reinterpret_cast<char*>(str1.data()),sizeof(char)*sz)) return 1;
                
                dq.emplace(move(str),move(str1));
                occupied_mem+=sz;
            }
            data.emplace(move(key),move(dq));
        }
        else if (t==4)
        {
            u_int64_t len;
            if (not file.read(reinterpret_cast<char*>(&len),sizeof(u_int64_t))) return 1;
            multimap<double,string> dq;
            for (size_t j = 0; j < len; j++)
            {
                double score;
                if (not file.read(reinterpret_cast<char*>(&score),sizeof(double))) return 1;
                
                u_int64_t sz;
                if (not file.read(reinterpret_cast<char*>(&sz),sizeof(u_int64_t))) return 1;
                string str1;
                str1.resize(sz);
                if (not file.read(reinterpret_cast<char*>(str1.data()),sizeof(char)*sz)) return 1;
                
                dq.emplace(score,move(str1));
                occupied_mem+=sz+sizeof(double);
            }
            data.emplace(move(key),move(dq));
        }
        else return 1;
    }
    
    return 0;
}
