/* GOAL:
Scan the I2C bus; print out the address of the MPU-6050 (if ACK).
-proves the address is 0x68 (depending on print statement)
-Vcc and GND work
-SDA and SCL work and are properly wired

LEARNING: 
-How I2C works (SDA/SCL, addresses, ACK/NACK)
-Setting up an I2C bus with the ESP-IDF driver
-Testing addresses to check whether a device is there

HARDWARE:
-ESP32 C3 SuperMini
-MPU-6050 (GY-521)
    Wiring: (esp -> mpu)
        3.3 -> Vcc
        G -> GND
        GPIO6 -> SDA
        GPIO7 -> SCL
*note for future - the ESP-idf ref sheet helps a lot with this prog, so have it on hand
*/

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

#define SDA_PIN GPIO_NUM_6
#define SCL_PIN GPIO_NUM_7

// the range of valid addresses are x08-x77. 
//anything outside the range are special modes and could cause errors
//if addr found inside this range, you can conclude that a device lives at that addr
#define FIRST_ADDR 0x08
#define LAST_ADDR 0x77

#define PROBE_TIMEOUT_MS 50

void app_main(void)
{
    //Espressif's I2C page tells you to fill this struct
    //I used this ref sheet (https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/i2c.html)
    //need to decribe the bus:
    //  which i2c port, which pins, pull-ups on
    i2c_master_bus_config_t bus_config = { 
        .clk_source = I2C_CLK_SRC_DEFAULT, //so the i2c controller knows when to tick SCL
        .i2c_port = I2C_NUM_0, //only I2c on the C3
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    //now, create the bus
    //
    i2c_master_bus_handle_t bus; //makes slot in memory
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus)); //sets up the bus and fills the slot with the handle

    while(1){
        printf("Scanning for address in progress...\n");
        int addrFound = 0;

        //try addresses in range described by the #define section
        for (int address = FIRST_ADDR; address <= LAST_ADDR; address++){
            esp_err_t result = i2c_master_probe(bus, address, PROBE_TIMEOUT_MS); //actually checking the address to see if match
            //ESP_OK -> device ACK'd (there)
            //ESP_ERR_NOT_FOUND -> NACK (not there)
            //ESP_ERR_TIMEOUT -> didn't update in time
            if (result == ESP_OK){
                printf("Found device at 0x%02X\n", address);
                addrFound++;
            }
        }
        printf("DONE. %d devices found\n\n", addrFound);
        //pause before continuing infinite loop
        vTaskDelay(pdMS_TO_TICKS(4000)); // 4 sec
    }

}
