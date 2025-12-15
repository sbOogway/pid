// entry point for the pid controller, temperature sensor and modbus communication

// author: Mattia Papaccioli mattiapapaccioli@gmail.com

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <modbus/modbus-rtu.h>
#include <fcntl.h>

#include <control-common-0.1.0/control-common/control-common.h>

#include "lib/pid_controller.h"
#include "lib/devices/ACS310-03E-02A1-4.h"
#include "lib/devices/ds18x20.h"
#include "lib/onewire.h"

uint8_t id[OW_ROMCODE_SIZE];

char *get_type_by_id(uint8_t id)
{
    switch (id)
    {
    case DS18S20_FAMILY_CODE:
        return "DS18S20";
    case DS18B20_FAMILY_CODE:
        return "DS18B20";
    case DS1822_FAMILY_CODE:
        return "DS1822";
    default:
        return "error: sensor type not recognized";
    }
}

typedef struct
{
    char id[16];
    int16_t temperature;
    uint8_t uint_id[OW_ROMCODE_SIZE];
} sensor;

int sensors_count = 0;

int main()
{
    char *serial_port = "/dev/ttyUSB0";
    struct timespec timer;

    const char *current_temperature = "/opt/amel/current-temperature";
    const char *target_temperature = "/opt/amel/target-temperature";
    clock_gettime(CLOCK_MONOTONIC, &timer);

    // printf("%ld\n", timer.tv_nsec);
    // printf("%ld\n", timer.tv_sec);

    // printf("%d\n", frequencyAddress);

    PIDControl *PIDControl = malloc(sizeof(PIDControl));

    ow_init(serial_port);

    uint8_t c = 0, diff = OW_SEARCH_FIRST;
    int16_t temp_dc;

    while (diff != OW_LAST_DEVICE)
    {
        sensors_count++;

        // if (
        DS18X20_find_sensor(&diff, id);
        // {
        //     fprintf(stdout, "error in finding sensor\n");
        //     fflush(stdout);
        //     return -1;
        // }
        printf("%d\n", sensors_count);
    }

    sensor *sensors = malloc(sizeof(sensor) * sensors_count);

    diff = OW_SEARCH_FIRST;
    int i = 0;
    while (diff != OW_LAST_DEVICE)
    {

        DS18X20_find_sensor(&diff, id);

        sensor s;

        for (int i = 0; i < OW_ROMCODE_SIZE; i++)
        {
            s.uint_id[i] = id[i];
        }

        sprintf(s.id, "%02hx%02hx%02hx%02hx%02hx%02hx%02hx%02hx", id[0], id[1], id[2], id[3], id[4], id[5], id[6], id[7]);
        s.temperature = 0;

        fprintf(stdout, "%s\n", s.id);

        sensors[i] = s;

        i++;
    }
    // exit(1);

    while (1)
    {

        if (DS18X20_start_meas(DS18X20_POWER_EXTERN, NULL) != DS18X20_OK)
        {
            fprintf(stdout, "error in starting measurement\n");
            fflush(stdout);
            delay_ms(100);
            break;
        }
        for (int i = 0; i < sensors_count; i++)
        {
            sensor s = sensors[i];
            if (DS18X20_read_decicelsius(s.uint_id, &temp_dc) != DS18X20_OK)
            {

                fprintf(stdout, "error in reading sensor %s\n", s.uint_id);
                fflush(stdout);
                delay_ms(100);
                continue;
            }
            /* Copied from my MCU code, so no float point */
            fprintf(stdout, "sensor %s TEMP %3d.%01d C\n", s.id, temp_dc / 10, temp_dc > 0 ? temp_dc % 10 : -temp_dc % 10);
            fflush(stdout);

            FILE *current_temperature_fd = fopen(current_temperature, "w");
            // rewind(current_temperature_fd);
            char buf[8];
            sprintf(buf, "%d.%01d\n", temp_dc / 10, temp_dc > 0 ? temp_dc % 10 : -temp_dc % 10);
            // fwrite(buf, strlen(buf), 1, current_temperature_fd);
            if (fputs(buf, current_temperature_fd) == EOF)
            {
                fprintf(stderr, "Error writing to file\n");
            }
            fclose(current_temperature_fd);

            // fprintf(current_temperature_fd, "%3d.%01d\n", temp_dc / 10, temp_dc > 0 ? temp_dc % 10 : -temp_dc % 10);
            // fsync(current_temperature_fd);
        }
        delay_ms(1000);
    }

    PIDInit(PIDControl, 1.0, 1.0, 1.0, 5.0, 1.0, 5.0, AUTOMATIC, DIRECT);

    usleep(1);

    printf("%f\n", PIDControl->sampleTime);

    ow_finit();
    free(PIDControl);
    free(sensors);
}