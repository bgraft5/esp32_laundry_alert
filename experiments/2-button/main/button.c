/* GOAL:
LED stays on only while I hold BOOT button on esp32

LEARNING:
GPIO input, pullups, active-low

HARDWARE: 
- BOOT button (GPIO pin 9)
- onboard LED(GPIO pin 8)
*/

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

#define LED_PIN GPIO_NUM_8
#define BUTTON_PIN GPIO_NUM_9

void app_main(void)
{
    // setup LED pin as an output & button pin as input
    gpio_reset_pin(LED_PIN); 
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT); // LED = Output
    
    gpio_reset_pin(BUTTON_PIN);
    gpio_set_direction(BUTTON_PIN, GPIO_MODE_INPUT); // BUTTON = Input
    gpio_set_pull_mode(BUTTON_PIN, GPIO_PULLUP_ONLY); //turn on button pin's pull-up

    int last = 1; // creating a variable to avoid printing every 10ms (not pressed = 1)
    gpio_set_level(LED_PIN, 1); //start with LED pin off
    printf("LED off\n");

    while(1){
        int active = gpio_get_level(BUTTON_PIN); //read button pin
        if (active == 0 && active != last){ //active low, so 0 means button is pressed
            gpio_set_level(LED_PIN, 0);
            printf("LED on\n");
        }
        else if (active == 1 && active != last){
            gpio_set_level(LED_PIN, 1);
            printf("LED off\n");
        }
        last = active;
        vTaskDelay(pdMS_TO_TICKS(10)); //waits 10ms before running again
    }


}
