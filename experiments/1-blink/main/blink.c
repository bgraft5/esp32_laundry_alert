#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define LED_PIN GPIO_NUM_8

void app_main(void)
{
    gpio_reset_pin(LED_PIN); 
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT); //sets the LED pin to be an output

    while(1){ //I'm not sure about 1 yet. I remember this from the hello world prog.
        gpio_set_level(LED_PIN, 0); //sets to 0V. current flows to pin, so LED on
        printf("LED on\n");
        vTaskDelay(pdMS_TO_TICKS(500)); //waits 500 ms (.5s)

        gpio_set_level(LED_PIN, 1); //sets to 3.3V. no current flows to pin, so LED off
        printf("LED off\n");
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
