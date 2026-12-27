#include <signal.h>
extern volatile sig_atomic_t shutdown_signal;

void* handle_work(void* arg)
{
    // use condition variable and also include them in signal handler
    while (shutdown_signal==0);

    return 0;
}