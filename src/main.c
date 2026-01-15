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
#include <sys/timerfd.h>
#include <sched.h>

#include <common-control/common-control.h>
#include <common-control/config.h>

#include "lib/pid_controller.h"
#include "lib/devices/acs_310_modbus.h"
#include "lib/devices/ds18x20.h"
#include "lib/onewire.h"

typedef struct
{
    char id[17];
    int16_t temperature;
    uint8_t uint_id[OW_ROMCODE_SIZE];
    char file[32];
} sensor;

pid_t temp_control_pid;
char sensors_count = 0;
float current_temperature_avg = 0;
float target_temperature;
sensor *sensors;
int16_t temp_dc;
uint8_t id[OW_ROMCODE_SIZE];
PIDControl * pid_control;



void update_target_temperature() {
    target_temperature = get_float_from_file(TARGET_TEMPERATURE_FILE);
    PIDSetpointSet(pid_control, target_temperature);
    LOG_DEBUG("updating pid target_temperature", target_temperature);
}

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

void measure_onewire_sensors()
{
    if (DS18X20_start_meas(DS18X20_POWER_EXTERN, NULL) != DS18X20_OK)
    {
        LOG_ERROR("error in starting measurement\n");
        delay_ms(100);
        return;
    }

    current_temperature_avg = 0;

    for (int i = 0; i < sensors_count; i++)
    {
        sensor s = sensors[i];
        if (DS18X20_read_decicelsius(s.uint_id, &temp_dc) != DS18X20_OK)
        {
            LOG_ERROR("error in reading sensor %s\n", s.uint_id);
            delay_ms(100);
            continue;
        }

        LOG_INFO("sensor %s TEMP %3d.%01d C", s.id, temp_dc / 10,
                 temp_dc > 0 ? temp_dc % 10 : -temp_dc % 10);
        LOG_DEBUG("temp_dc -> %d", temp_dc);
        float t = temp_dc / 10 + (temp_dc % 10) * 0.1 * sign(temp_dc);

        current_temperature_avg += t;

        LOG_DEBUG("t -> %.1f", t);

        write_float_to_file(s.file, t);
    }
    kill(temp_control_pid, SIGUSR1);

    current_temperature_avg /= sensors_count;

    LOG_DEBUG("=============================================================");
}


int main()
{
    modbus_t *ctx = get_client();
    log_init();
    log_set_level(LOG_DEBUG);
    log_set_output(LOG_OUTPUT_CONSOLE);

    ow_init(SERIAL_PORT_SENSORS);

    // target_temperature = get_float_from_file(TARGET_TEMPERATURE_FILE);

    pid_control = malloc(sizeof(PIDControl));
    PIDInit(pid_control, KP, KI, KD, SAMPLE_TIME, MIN_OUTPUT, MAX_OUTPUT, AUTOMATIC, DIRECT);

    update_target_temperature();

    // signal(SIGUSR1, update_target_temperature);

    init_onewire_sensors();

    /*
    now that we inited the sensors and wrote the appropriate files
    we can wake up the temp-control process
    */

    LOG_DEBUG("pgrep " TEMP_CONTROL_PROCESS_NAME " > " TEMP_CONTROL_PID_FILE);
    int success = system("pgrep -f " TEMP_CONTROL_PROCESS_NAME
                         " > " TEMP_CONTROL_PID_FILE);
    LOG_DEBUG("pgrep temp-control return code -> %d", success);
    temp_control_pid = get_pid_from_file(TEMP_CONTROL_PID_FILE);
    LOG_DEBUG("temp_control_pid %d", temp_control_pid);
    kill(temp_control_pid, SIGUSR1);

    struct timespec timer;
    clock_gettime(CLOCK_MONOTONIC, &timer);

    LOG_DEBUG("monotonic clock: sec %d nanosec %d", timer.tv_sec,
              timer.tv_nsec);

    struct sched_param param;
    param.sched_priority = 99;

    if (sched_setscheduler(0, SCHED_FIFO, &param) == -1)
    {
        LOG_FATAL("sched_setscheduler failed (run as sudo)");
    }

    int fd_timer = timerfd_create(CLOCK_MONOTONIC, 0);

    if (fd_timer == -1)
    {
        LOG_FATAL("failed to create timer_fd");
    }

    struct itimerspec its;
    // it_value is the time for the first expiration
    its.it_value.tv_sec = SAMPLE_TIME;
    its.it_value.tv_nsec = 0;
    // it_interval is the period for subsequent expirations
    its.it_interval.tv_sec = SAMPLE_TIME;
    its.it_interval.tv_nsec = 0;

    if (timerfd_settime(fd_timer, 0, &its, NULL) == -1)
    {
        LOG_FATAL("failed to set up timer_fd");
    }
    
    start_inverter(ctx);

    uint64_t missed;
    while (1)
    {
        ssize_t s = read(fd_timer, &missed, sizeof(missed));
        if (s != sizeof(missed))
        {
            continue;
        }

        measure_onewire_sensors();
        update_target_temperature();
        PIDInputSet(pid_control, current_temperature_avg);
        PIDCompute(pid_control);

        float pid_output = PIDOutputGet(pid_control);

        set_reference_percentage(ctx, pid_output);

    }

    


    printf("%f\n", pid_control->sampleTime);

    stop_inverter(ctx);

    modbus_close(ctx);
    modbus_free(ctx);

    ow_finit();
    free(pid_control);
    free(sensors);

    log_cleanup();
}