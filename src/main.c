// entry point for the pid controller, temperature sensor and modbus
// communication

// author: Mattia Papaccioli mattiapapaccioli@gmail.com

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <modbus/modbus-rtu.h>
#include <fcntl.h>
#include <signal.h>

#include <common-control/common-control.h>

#include "lib/pid_controller.h"
#include "lib/devices/ACS310-03E-02A1-4.h"
#include "lib/devices/ds18x20.h"
#include "lib/onewire.h"

typedef struct
{
    char id[17];
    int16_t temperature;
    uint8_t uint_id[OW_ROMCODE_SIZE];
    char file[32];
} sensor;

char sensors_count = 0;
sensor *sensors;
int16_t temp_dc;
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

void init_onewire_sensors()
{
    uint8_t diff = OW_SEARCH_FIRST;

    while (diff != OW_LAST_DEVICE)
    {
        sensors_count++;
        DS18X20_find_sensor(&diff, id);
    }

    write_char_to_file(NUMBER_OF_SENSORS_FILE, sensors_count);
    LOG_INFO("Found %d sensors on the 1-wire bus", sensors_count);

    sensors = malloc(sizeof(sensor) * sensors_count);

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
        sprintf(s.id, "%02hx%02hx%02hx%02hx%02hx%02hx%02hx%02hx", id[0], id[1],
                id[2], id[3], id[4], id[5], id[6], id[7]);
        s.temperature = 0;
        sprintf(s.file, CURRENT_TEMPERATURE_FILE "/s%d", i);
        LOG_INFO("sensor %d id %s", i, s.id);
        sensors[i] = s;
        i++;
    }
}

int main()
{

    log_init();
    log_set_level(LOG_DEBUG);
    log_set_output(LOG_OUTPUT_CONSOLE);

    ow_init(SERIAL_PORT);

    init_onewire_sensors();

    /*
    now that we inited the sensors and wrote the appropriate files
    we can wake up the temp-control process
    */

    LOG_DEBUG("pgrep " TEMP_CONTROL_PROCESS_NAME " > " TEMP_CONTROL_PID_FILE);
    int success = system("pgrep -f " TEMP_CONTROL_PROCESS_NAME
                         " > " TEMP_CONTROL_PID_FILE);
    LOG_DEBUG("pgrep temp-control return code -> %d", success);
    pid_t temp_control_pid = get_pid_from_file(TEMP_CONTROL_PID_FILE);
    LOG_DEBUG("temp_control_pid %d", temp_control_pid);
    kill(temp_control_pid, SIGUSR1);

    struct timespec timer;
    clock_gettime(CLOCK_MONOTONIC, &timer);
    PIDControl *PIDControl = malloc(sizeof(PIDControl));

    while (1)
    {

        if (DS18X20_start_meas(DS18X20_POWER_EXTERN, NULL) != DS18X20_OK)
        {
            LOG_ERROR("error in starting measurement\n");
            // fflush(stdout);
            delay_ms(100);
            break;
        }

        for (int i = 0; i < sensors_count; i++)
        {
            sensor s = sensors[i];
            if (DS18X20_read_decicelsius(s.uint_id, &temp_dc) != DS18X20_OK)
            {

                LOG_ERROR("error in reading sensor %s\n", s.uint_id);
                // fflush(stdout);
                delay_ms(100);
                continue;
            }
            /* Copied from my MCU code, so no float point */

            LOG_INFO("sensor %s TEMP %3d.%01d C", s.id, temp_dc / 10,
                     temp_dc > 0 ? temp_dc % 10 : -temp_dc % 10);
            // fflush(stdout);

            LOG_DEBUG("temp_dc -> %d", temp_dc);
            float t = temp_dc / 10 + (temp_dc % 10) * 0.1 * sign(temp_dc);

            LOG_DEBUG("t -> %.1f", t);

            write_float_to_file(s.file, t);

            kill(temp_control_pid, SIGUSR1);
        }
        delay_ms(3000);
    }

    PIDInit(PIDControl, 1.0, 1.0, 1.0, 5.0, 1.0, 5.0, AUTOMATIC, DIRECT);

    usleep(1);

    printf("%f\n", PIDControl->sampleTime);

    ow_finit();
    free(PIDControl);
    free(sensors);

    log_cleanup();
}