#include <signal.h>

volatile sig_atomic_t shutdown_signal=0;
extern int shutdown_in_fd;
extern int shutdown_out_fd;

void handler(int sig)
{
    shutdown_signal=1;
    __uint64_t x=1;
    write(shutdown_in_fd,&x,sizeof(x));
    write(shutdown_out_fd,&x,sizeof(x));
}

void init_signal_handler()
{
    struct sigaction sa={};
    sa.sa_handler=handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags=0;

    sigaction(SIGINT,&sa,0);
    sigaction(SIGTERM,&sa,0);
}