#include <signal.h>
extern volatile sig_atomic_t shutdown_signal;

void* handle_output(void* arg)
{
    while (shutdown_signal==0);

    return 0;
}