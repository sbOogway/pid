#include <time.h>
#include <stdio.h>
#include <unistd.h>

int main() {
    struct timespec timer;
    

    clock_gettime(CLOCK_MONOTONIC, &timer);

    printf("%ld\n", timer.tv_nsec);
    printf("%ld\n", timer.tv_sec);
}