/* src/lib/devices/acs_310_modbus.c */
int read_register(modbus_t *ctx, int addr, uint16_t *value);
modbus_t *get_client(void);
void check_faults(modbus_t *ctx);
_Bool send_command(modbus_t *ctx, int register_addr, uint16_t command);
_Bool stop_inverter(modbus_t *ctx);
_Bool start_inverter(modbus_t *ctx);
_Bool emergency_stop_inverter(modbus_t *ctx);
_Bool reset_faults_inverter(modbus_t *ctx);
_Bool set_reference_percentage(modbus_t *ctx, float percentage);
