#include <signal.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <iostream>
#include <errno.h>
#include <sys/epoll.h>
#include "connection.h"
#include <fcntl.h>
using namespace std;

extern volatile sig_atomic_t shutdown_signal;
extern int fd_listening_socket;
extern int epfd_in;
extern int epfd_out;
extern ConnectionTable connections;

void* handle_listening(void* arg)
{
    while (shutdown_signal==0)
    {
        sockaddr_in addr;
        socklen_t addrlen=sizeof(addr);
        int fd=accept4(fd_listening_socket,(sockaddr*)&addr,&addrlen,0);
        if (fd<0)
        {
            if (errno==EINTR) continue;
            perror("accept");
        }
        else
        {
            int flags = fcntl(fd,F_GETFL,0);
            fcntl(fd,F_SETFL,flags|O_NONBLOCK);
            epoll_event ev;
            ev.events=EPOLLIN|EPOLLET;
            ev.data.fd=fd;
            if (epoll_ctl(epfd_in,EPOLL_CTL_ADD,fd,&ev)==-1)
            {
                perror("epfd_in epoll_ctl_add");
            }
            else
            {
                ev.events=EPOLLIN;
                ev.data.fd=fd;
                if (epoll_ctl(epfd_out,EPOLL_CTL_ADD,fd,&ev)==-1)
                {
                    perror("epfd_out epoll_ctl_add");
                }
                else
                {
                    cout <<"established connection with fd : " << fd << endl;
                    connections.table[fd].str="";
                }
            }
        }
    }

    return 0;
}
