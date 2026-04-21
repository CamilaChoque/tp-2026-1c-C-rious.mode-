#include "../include/kernel_scheduler_handler.h"

void *kernel_scheduler_handler(void *argumento)
{
    int socket_kernel_scheduler = *((int *)argumento);
    sleep(3000);
    return NULL;
}