/* Mutex for the shared I2C1 bus (LCD, DS3231). */
#ifndef I2C_BUS_H
#define I2C_BUS_H

void i2c_bus_init(void);
void i2c_bus_lock(void);
void i2c_bus_unlock(void);

#endif /* I2C_BUS_H */
