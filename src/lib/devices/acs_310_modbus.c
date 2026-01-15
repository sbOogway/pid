#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <modbus/modbus.h>
#include <errno.h>

// #include <common-control/common-control.h>
#include <common-control/config.h>
#include <common-control/logging.h>

#define SLAVE_ID 1
#define BAUDRATE 19200
#define PARITY 'N'
#define DATA_BITS 8
#define STOP_BITS 1
#define TIMEOUT_SEC 2

#define STOP 0x0476
#define START 0x0477
#define EMERGENCY_STOP 0x0470
#define RESET_FAULT 0x04f6

#define CONTROL_WORD 0
#define REF_1 1
#define REF_2 2
#define STATUS_WORD 3

int read_register(modbus_t *ctx, int addr, uint16_t *value) {
    int rc = modbus_read_registers(ctx, addr, 1, value);
    if (rc == -1) {
        LOG_ERROR("Failed to read register %d: %s\n", addr, modbus_strerror(errno));
        return -1;
    }
    return 0;
}

modbus_t* get_client(void) {
    modbus_t *ctx = modbus_new_rtu(SERIAL_PORT_INVERTER, BAUDRATE, PARITY, DATA_BITS, STOP_BITS);
    if (!ctx) {
        LOG_ERROR("Failed to create modbus context\n");
        return NULL;
    }
    modbus_set_slave(ctx, SLAVE_ID);
    modbus_set_response_timeout(ctx, TIMEOUT_SEC, 0);
    return ctx;
}

void check_faults(modbus_t *ctx) {
    uint16_t regs[2];
    int rc;

    rc = modbus_read_registers(ctx, 50, 1, &regs[0]);
    if (rc == -1) {
        LOG_INFO("Unable to read status word\n");
        return;
    }

    rc = modbus_read_registers(ctx, 102, 1, &regs[1]);
    if (rc == -1) {
        LOG_INFO("Unable to read fault code\n");
        return;
    }

    uint16_t sw = regs[0];
    uint16_t last_fault = regs[1];
    int is_faulted = sw & 0x0008;

    LOG_INFO("\n--- DIAGNOSTIC STATUS ---\n");
    if (is_faulted) {
        LOG_INFO("STATUS: [!] IN FAULT (Code: %d)\n", last_fault);
        if (last_fault == 0) LOG_INFO("Note: Fault detected but code unavailable.\n");
    } else {
        LOG_INFO("STATUS: OK (No active fault)\n");
    }

    if (sw & 0x0080) {
        LOG_INFO("WARNING: Alarm/Warning active.\n");
    }
}

bool send_command(modbus_t *ctx, int register_addr, uint16_t command) {
    if (!ctx) return false;

    if (modbus_connect(ctx) == -1) {
        LOG_ERROR("Connection failed: %s\n", modbus_strerror(errno));
        modbus_free(ctx);
        return false;
    }

    int rc = modbus_write_register(ctx, register_addr, command);
    if (rc == -1) {
        LOG_ERROR("Failed to send command 0x%04X: %s\n", command, modbus_strerror(errno));
        return false;
    } else {
        LOG_INFO("Inverter command 0x%04X sent successfully.\n", command);
        return true;
    }
}


bool stop_inverter(modbus_t *ctx) {
    return send_command(ctx, CONTROL_WORD, STOP);
}

bool start_inverter(modbus_t *ctx) {
    return send_command(ctx, CONTROL_WORD, START);
}

bool emergency_stop_inverter(modbus_t *ctx) {
    return send_command(ctx, CONTROL_WORD, EMERGENCY_STOP);
}

bool reset_faults_inverter(modbus_t *ctx) {
    return send_command(ctx, CONTROL_WORD, RESET_FAULT);
}

bool set_reference(modbus_t *ctx, float reference) {
    if (reference < 0.0 || reference > MAX_OUTPUT) {
        LOG_INFO("Reference  must be between 0 and MAX_OUTPUT.\n");
        return false;
    }
    uint16_t ref_value = (uint16_t)(reference); // Scale to 0-20000
    return send_command(ctx, REF_1, ref_value);
}