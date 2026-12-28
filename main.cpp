#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <unordered_map>
#include "storage.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <pthread.h>
#include <sys/eventfd.h>
#include <signal.h>
#include "connection.h"
using namespace std;

#define config_path "init.config"
#define backlog 5

extern void init_signal_handler();
extern void useAOF(ifstream&file);

extern void* handle_listening(void* arg);
extern void* handle_input(void* arg);
extern void* handle_work(void* arg);
extern void* handle_output(void* arg);

Storage storage;
ConnectionTable connections;

int fd_listening_socket;
int epfd_in;
int epfd_out;
int shutdown_in_fd;
int shutdown_out_fd;

string getIPv4address()
{
    // will retreive systems local ip address

    return "192.168.0.103";
    // return "";
}

int main()
{
// reading config file
    unordered_map<string,string> config;
    ifstream configfile(config_path);
    if (not configfile)
    {
        cout << "config file doesn't exists at path: " << config_path << endl;
        return 1;
    }
    cout << "reading config file at path: " << config_path << endl;
    
    string line;
    bool f=false;
    while(getline(configfile,line))
    {
        if (line.empty())continue;
        istringstream linestream(line);
        string key,value;
        if (linestream >> key >> value) config[key]=value;
        else
        {
            f=true;
            break;
        }
        if (linestream >> value)
        {
            f=true;
            break;
        }
    }
    if (f)
    {
        cout << "config file format is wrong\n";
        return 1;
    }




// initializing storage
    cout << "Initializing storage" << endl;
    if (config.find("snapshot_path")!=config.end())
    {
        ifstream snapshot(config["snapshot_path"]);
        if (snapshot)
        {
            cout << "using snapshot at: " << config["snapshot_path"] << endl;
            if (storage.deserialize(snapshot)==-1)
            {
                cout << "error while deserializing snapshot" << endl;
                return 1;
            }
        }
        else
        {
            cout << "snapshot doesn't exist at: " << config["snapshot_path"] << endl;
        }
    }
    
    if (config.find("AOF_path")!=config.end())
    {
        ifstream aof(config["AOF_path"]);
        if (aof)
        {
            cout << "using aof at: " << config["AOF_path"] << endl;
            useAOF(aof);
        }
        else
        {
            cout << "AOF doesn't exist at: " << config["AOF_path"] << endl;
        }
    }
    cout << "Storage initialization complete" << endl;




// getting ip address and port
    string ip = getIPv4address();
    if (ip.empty())
    {
        cout << "was unable to find local ipaddress" << endl;
        return 1;
    }
    int port;
    if (config.find("port")!=config.end())
    {
        try
        {
            size_t x=0;
            port=stoi(config["port"],&x);
            if (x!=config["port"].size()) throw invalid_argument("");
        }
        catch(const std::exception& e)
        {
            cout << "Invalid port: " << config["port"] << endl;
            return 1;
        }
    }
    else
    {
        cout << "there is no value for port in config file" << endl;
        return 1;
    }



// setting up listening socket
    fd_listening_socket = socket(AF_INET, SOCK_STREAM|SOCK_NONBLOCK, 0);
    if (fd_listening_socket==-1)
    {
        cout << "not able to get a socket" << endl;
        return 1;
    }
    sockaddr_in addr;
    addr.sin_family=AF_INET;
    addr.sin_port=htons(port);
    inet_pton(AF_INET,ip.data(),&addr.sin_addr);

    if (bind(fd_listening_socket,(sockaddr*)&addr,sizeof(addr))==-1)
    {
        perror("bind");
        close(fd_listening_socket);
        return 1;
    }

    if (listen(fd_listening_socket,backlog)==-1)
    {
        perror("listen");
        close(fd_listening_socket);
        return 1;
    }
    cout << "Listening on http://" << ip << ":" << port << endl;





// creating epoll instances
    epfd_in=epoll_create1(0);
    if (epfd_in==-1)
    {
        cout << "wasn't able to create epoll instance for inputs" << endl;
        close(fd_listening_socket);
        return 1;
    }
    epfd_out=epoll_create1(0);
    if (epfd_out==-1)
    {
        cout << "wasn't able to create epoll instance for outputs" << endl;
        close(fd_listening_socket);
        close(epfd_in);
        return 1;
    }
    
    shutdown_in_fd=eventfd(0,EFD_NONBLOCK);
    epoll_event ev{};
    ev.events=EPOLLIN;
    ev.data.fd=shutdown_in_fd;
    if (shutdown_in_fd==-1 or epoll_ctl(epfd_in,EPOLL_CTL_ADD,shutdown_in_fd,&ev)==-1)
    {
        cout << "wasn't able to create shutdown for input epoll instance" << endl;
        close(fd_listening_socket);
        close(epfd_in);
        close(epfd_out);
        if (shutdown_in_fd>0) close(shutdown_in_fd);
        return 1;
    }
    
    shutdown_out_fd=eventfd(0,EFD_NONBLOCK);
    ev.events=EPOLLIN;
    ev.data.fd=shutdown_out_fd;
    if (shutdown_out_fd==-1 or epoll_ctl(epfd_out,EPOLL_CTL_ADD,shutdown_out_fd,&ev)==-1)
    {
        cout << "wasn't able to create shutdown for output epoll instance" << endl;
        close(fd_listening_socket);
        close(epfd_in);
        close(epfd_out);
        close(shutdown_in_fd);
        if (shutdown_out_fd>0) close(shutdown_out_fd);
        return 1;
    }
    cout << "successfully created both epoll instances" << endl;

    
    
    
    
// setup signal handling
    init_signal_handler();
    
    
    

    
// creating threads for different purposes    
    pthread_t listening_thread, input_thread, working_thread, output_thread;
    
    f=false;
    if (pthread_create(&working_thread,NULL,handle_work,NULL))
    {
        cout << "unable to create worker thread" << endl;
        f=true;
        raise(SIGTERM);
    }
    else if (pthread_create(&output_thread,NULL,handle_output,NULL))
    {
        cout << "unable to create output thread" << endl;
        f=true;
        raise(SIGTERM);
        pthread_join(working_thread,NULL);
    }
    else if (pthread_create(&input_thread,NULL,handle_input,NULL))
    {
        cout << "unable to create listening thread" << endl;
        f=true;
        raise(SIGTERM);
        pthread_join(working_thread,NULL);
        pthread_join(output_thread,NULL);
    }
    else if (pthread_create(&listening_thread,NULL,handle_listening,NULL))
    {
        cout << "unable to create listening thread" << endl;
        f=true;
        raise(SIGTERM);
        pthread_join(working_thread,NULL);
        pthread_join(output_thread,NULL);
        pthread_join(input_thread,NULL);
    }
    if (f)
    {
        // currently havent decided how to close threads
        close(fd_listening_socket);
        close(epfd_in);
        close(epfd_out);
        close(shutdown_in_fd);
        close(shutdown_out_fd);
        
        return 1;
    }
    cout << "in memory database is running" << endl;

    
    
    
    
    // joining threads to shutdown
    pthread_join(listening_thread,NULL);
    pthread_join(input_thread,NULL);
    pthread_join(working_thread,NULL);
    pthread_join(output_thread,NULL);
    close(fd_listening_socket);
    close(epfd_in);
    close(epfd_out);
    close(shutdown_in_fd);
    close(shutdown_out_fd);
    for(auto &const [fd,connectiondata] : connections.table)
    {
        close(fd);
    }
    
    cout << "in memory database shutdown" << endl;

    return 0;
}