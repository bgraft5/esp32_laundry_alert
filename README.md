# ESP32 Laundry Alert System



An ESP32-C3 device that detects when a washing machine cycle finishes and sends a push notification to your phone, alerting you that it's time to move the laundry.



**Status:** In progress



## Hardware

- ESP32-C3 SuperMini

- MPU-6050 accelerometer (I2C)



## Build log

1. `experiments/1-blink`: blink the onboard LED (GPIO8) every half a second
2. `experiments/2-button`: LED controlled by the BOOT button (GPIO9), prints "LED on/off" on press/release
3. `experiments/3-i2c-scan`: set up the ESP32's I2C bus on GPIO6 (SDA) and GPIO7 (SCL), probe every valid address (0x08–0x77), and print the ones that ACK. Found the MPU-6050 at 0x68, confirming power, ground, and both I2C wires work.

