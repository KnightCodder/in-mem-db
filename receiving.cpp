#include <signal.h>
#include <sys/epoll.h>
#include "connection.h"
#include <sys/socket.h>
#include <queue>
#include <pthread.h>
#include <iostream>

#define MAX_EVENTS 10

extern int epfd_in;
extern int shutdown_in_fd;
extern ConnectionTable connections;
extern volatile sig_atomic_t shutdown_signal;

queue<Request> inQueue;
pthread_mutex_t inQueueMutex;
pthread_cond_t inQueueNotfull;
pthread_cond_t inQueueNotempty;

void* handle_input(void* arg)
{
    epoll_event events[MAX_EVENTS];
    bool f=true;
    while (f)
    {
        int n=epoll_wait(epfd_in,events,MAX_EVENTS,-1);
        if (n==-1)
        {
            if (errno==EINTR)
            {
                continue;
            }
            perror("handle_input epol_wait");
            return 0;
        }
        for (int i = 0; i < n; i++)
        {
            int fd=events[i].data.fd;
            if (fd==shutdown_in_fd)
            {
                f=false;
                break;
            }

            Connection* con=&(connections.table[fd]);
            char buff[1024];
            while(1)
            {
                if (con->readingFinished)break;
                int n=recv(fd,buff,sizeof(buff),0);
                if (n>0)
                {
                    for (int i = 0; i < n; i++)
                    {
                        if (con->readingFinished) break;
                        switch (con->state)
                        {
                        case 0:
                            if (buff[i]=='*')
                            {
                                con->arraylen=0;
                                con->str.clear();
                                con->req.clear();
                                con->stringlen=0;
                                con->arridx=0;
                                con->state=1;
                            }
                            else
                            {
                                con->readingFinished=true;
                            }
                            break;

                        case 1:
                            if (buff[i]>='0' and buff[i]<='9')
                            {
                                con->arraylen*=10;
                                con->arraylen+=buff[i]-'0';
                                if (con->arraylen > MAX_ARRAY_LENGTH)
                                {
                                    con->readingFinished=true;
                                }
                            }
                            else if (buff[i]=='\r')
                            {
                                if (con->arraylen) con->state=2;
                                else con->readingFinished=true;
                            }
                            else
                            {
                                con->readingFinished=true;
                            }
                            break;

                        case 2:
                            if (buff[i]=='\n')
                            {
                                con->state=3;
                            }
                            else
                            {
                                con->readingFinished=true;
                            }
                            break;

                        case 3:
                            if (buff[i]=='$')
                            {
                                if (con->arridx < con->arraylen)
                                {
                                    con->str.clear();
                                    con->stringlen=0;
                                    con->stridx=0;
                                    con->isStrLen=false;
                                    con->state=4;
                                }
                                else con->readingFinished=true;
                            }
                            else con->readingFinished=true;
                            break;

                        case 4:
                            if (buff[i]>='0' and buff[i]<='9')
                            {
                                con->stringlen*=10;
                                con->stringlen+=buff[i]-'0';
                                con->isStrLen=true;
                                if (con->stringlen > MAX_STRING_LENGTH)
                                {
                                    con->readingFinished=true;
                                }
                            }
                            else if (buff[i]=='\r')
                            {
                                if (con->isStrLen) con->state=5;
                                else con->readingFinished=true;
                            }
                            else
                            {
                                con->readingFinished=true;
                            }
                            break;
                            
                        case 5:
                            if (buff[i]=='\n') con->state=6;
                            else con->readingFinished=true;
                            break;

                        case 6:
                            if (con->stridx<con->stringlen)
                            {
                                con->str.push_back(buff[i]);
                                con->stridx++;
                            }
                            if (con->stridx==con->stringlen)
                            {
                                con->req.push_back(con->str);
                                con->state=7;
                            }
                            break;

                        case 7:
                            if (buff[i]=='\r') con->state=8;
                            else con->readingFinished=true;
                            break;

                        case 8:
                            if (buff[i]=='\n')
                            {
                                con->arridx++;
                                if (con->arridx < con->arraylen)
                                {
                                    con->state=3;
                                }
                                else
                                {
                                    pthread_mutex_lock(&inQueueMutex);
                                    while (inQueue.size()==IN_QUEUE_CAPACITY and shutdown_signal==0)
                                    {
                                        pthread_cond_wait(&inQueueNotfull,&inQueueMutex);
                                    }
                                    if (shutdown_signal==1)
                                    {
                                        pthread_mutex_unlock(&inQueueMutex);
                                        return 0;
                                    }
                                    inQueue.push(Request{fd,con->req});
                                    pthread_cond_signal(&inQueueNotempty);
                                    pthread_mutex_unlock(&inQueueMutex);
                                    con->state=0;
                                }
                            }
                            else con->readingFinished=true;
                            break;

                        default:
                            cout<<"erron in receiving.cpp"<<endl;
                        };
                    }
                }
                else if (n==0)
                {
                    con->readingFinished=true;
                }
                else
                {
                    if (errno==EAGAIN or errno==EWOULDBLOCK)
                    {
                        break;
                    }
                    else if (errno==EINTR)
                    {
                        continue;
                    }
                    else if (errno==ECONNRESET)
                    {
                        con->readingFinished=true;
                    }
                    else
                    {
                        perror("recv");
                        con->readingFinished=true;
                        
                    }
                }
                if (con->readingFinished)
                {
                    epoll_ctl(epfd_in,EPOLL_CTL_DEL,fd,NULL);
                    shutdown(fd,SHUT_RD);
                }
            }
        }
    }

    return 0;
}
