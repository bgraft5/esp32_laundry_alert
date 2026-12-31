/*GOAL:
Read real acceleration from the MPU-6050 and print X, Y and Z in g's repeatedly.
-Board lying flat (w/ chip side up) should read X = 0, Y = 0, Z = +1 g
-Tilting the board should move the 1 g between the axes (using gravity as a reference point)
-Expand on experiment 3's purpose and getting actual readings from MPU instead of just ACK

Building this in sections (going to commit after each) -
    Setup: same I2C bus as experiment 3 (GPIO6 = SDA, GPIO7 = SCL)
    4a: Add the MPU as a device on the bus, read WHO_AM_I, check that it equals 0x68
    4b: Wake the MPU (write 0x00 to PWR_MGMT_1), read the 6 raw acceleration bytes
    4c: Combine each high/low byte pair into a signed 16-bit number and convert to g's
    4d: name the registers, move I2C reads/writes into helper functions
LEARNING:
-Device handles: adding a specific chip to the bus (address + speed)
-Register reads and writes over I2C
-Reading the MPU-6050 register map and product specification, and using them in code
-Auto-increment: reading several registers in one transaction
-Bit shifting and two's complement: (int16_t)((high << 8) | low)
-Scaling raw sensor counts into real units (16384 counts = 1 g +/-2 g)

HARDWARE:
-ESP32 C3 SuperMini
-MPU-6050 (GY-521)
    Wiring: (esp -> mpu)
        3.3 -> VCC
        G -> GND
        GPIO6 -> SDA
        GPIO7 -> SCL
    AD0 left unconnected -> I2C address 0x68

MPU-6050 REGISTERS USED: (hex = decimal, ctrl f "register *decimal form*" in the register map)
    0x75 = 117  WHO_AM_I      reads 0x68, identity check
    0x6B = 107  PWR_MGMT_1    resets to 0x40 (SLEEP bit 6 set), write 0x00 to wake
    0x1C = 28   ACCEL_CONFIG  AFS_SEL (bits 4:3) resets to 0 -> +/-2 g, 16384 LSB/g
    0x3B-0x40 = 59-64  ACCEL_XOUT_H/L, ACCEL_YOUT_H/L, ACCEL_ZOUT_H/L (6 bytes)

*note to remember for later - register map, product spec and ESP-IDF I2C page are crucial here
*/

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

#define SDA_PIN GPIO_NUM_6
#define SCL_PIN GPIO_NUM_7

// MPU-6050 on the bus
#define MPU_ADDR      0x68     // I2C address (AD0 unconnected)
#define MPU_SPEED_HZ  100000   // 100 kHz, standard I2C speed
#define I2C_TIMEOUT_MS 100     // how long to wait for a transfer before giving up

// MPU-6050 registers (from the register map)
#define REG_WHO_AM_I      0x75     // identity register
#define REG_PWR_MGMT_1    0x6B     // bit 6 = SLEEP, write 0x00 to wake
#define REG_ACCEL_XOUT_H  0x3B     // first of the 6 acceleration bytes

#define WHO_AM_I_VALUE    0x68     // what a real MPU-6050 answers
#define ACCEL_LSB_PER_G   16384.0f // counts per g at +/-2 g (product spec)

// Write one byte to one MPU register
// A register write is one transfer: [register number, value]
static esp_err_t mpu_write_reg(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = {reg, value};
    return i2c_master_transmit(dev, buf, 2, I2C_TIMEOUT_MS);
}

// Read len bytes starting at register reg (the MPU moves to the next register after each)
static esp_err_t mpu_read_regs(i2c_master_dev_handle_t dev, uint8_t reg, uint8_t *buf, size_t len)
{
    return i2c_master_transmit_receive(dev, &reg, 1, buf, len, I2C_TIMEOUT_MS);
}

void app_main(void)
{
    // set up the ESP32's I2C controller (copied from experiment 3)
    // Check i2c_scan.c for more detailed comments
    i2c_master_bus_config_t bus_config = { 
        .clk_source = I2C_CLK_SRC_DEFAULT, //so the i2c controller knows when to tick SCL
        .i2c_port = I2C_NUM_0, //only I2c on the C3
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    //now, create the bus
    i2c_master_bus_handle_t bus; //makes slot in memory
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus)); //sets up the bus and fills the slot with the handle

    // 4a: add the MPU as a device, check WHO_AM_I
    i2c_device_config_t mpu_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, // normal 7-bit address
        .device_address = MPU_ADDR,
        .scl_speed_hz = MPU_SPEED_HZ,
    };

    i2c_master_dev_handle_t mpu; // empty slot for the MPU's handle
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &mpu_config, &mpu));

    // Read one register: send the register number, then read 1 byte back
    uint8_t who_am_i = 0; // where the answer will go
    ESP_ERROR_CHECK(mpu_read_regs(mpu, REG_WHO_AM_I, &who_am_i, 1));

    // check that the mpu answers 0x68
    if (who_am_i == WHO_AM_I_VALUE) {
        printf("MPU-6050 found (WHO_AM_I = 0x%02X)\n", who_am_i);
    } else {
        printf("ERROR: WHO_AM_I = 0x%02X, does not match expected 0x68.\n", who_am_i);
        return; // stop. early ret
    }

    // 4b: wake the MPU
    // write 0x00 to register 0x6B, then pause ~100 ms
    ESP_ERROR_CHECK(mpu_write_reg(mpu, REG_PWR_MGMT_1, 0x00)); // clear SLEEP bit
    vTaskDelay(pdMS_TO_TICKS(100)); // give the sensor time to start measuring
    printf("MPU awake\n");

    uint8_t data[6]; // room for the 6 acceleration bytes

    while (1) {
        // 4b: read raw bytes
        // read 6 bytes starting at 0x3B, print them in hex
        //mpu moves to next register after each
        ESP_ERROR_CHECK(mpu_read_regs(mpu, REG_ACCEL_XOUT_H, data, 6));

        printf("raw values\nX: %02X %02X\nY: %02X %02X\nZ: %02X %02X\n",
               data[0], data[1], data[2], data[3], data[4], data[5]);

        // 4c: convert to g's
        // combine high/low bytes into int16_t, divide by 16384, print X/Y/Z
        int16_t raw_x = (int16_t)((data[0] << 8) | data[1]);
        int16_t raw_y = (int16_t)((data[2] << 8) | data[3]);
        int16_t raw_z = (int16_t)((data[4] << 8) | data[5]);

        float x_g = raw_x / ACCEL_LSB_PER_G; // because 16384 counts/g
        float y_g = raw_y / ACCEL_LSB_PER_G;
        float z_g = raw_z / ACCEL_LSB_PER_G;

        printf("X: %+.2f g\nY: %+.2f g\nZ: %+.2f g\n\n", x_g, y_g, z_g);

        vTaskDelay(pdMS_TO_TICKS(500)); 
    }
}