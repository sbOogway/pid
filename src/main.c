// entry point for the pid controller, temperature sensor and modbus communication 

// author: Mattia Papaccioli mattiapapaccioli@gmail.com

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <modbus/modbus-rtu.h>


#include "pid_controller.h"
#include "ACS310-03E-02A1-4.h"

int main() {
    struct timespec timer;

    clock_gettime(CLOCK_MONOTONIC, &timer);
    
    printf("%ld\n", timer.tv_nsec);
    printf("%ld\n", timer.tv_sec);

    printf("%d\n", frequencyAddress);

    PIDControl * PIDControl = malloc(sizeof(PIDControl));

    PIDInit(PIDControl, 1.0, 1.0, 1.0, 5.0, 1.0, 5.0, AUTOMATIC, DIRECT);

    usleep(1);

    printf("%f\n", PIDControl->sampleTime);

    free(PIDControl);

}
