/* ============================================================================
- @File: io_hal.c 
- @Target: ESP32-S3-DevKitC-1-N8R2
- @Course:      Programming 3 — Capstone Project
- 
- @Description: Contains setup on Macros states, led pinouts,definition on the rgb led states as well as definition on pullup config and input and output on pins
- 
- REQUIRED ESP32S3 COMPONENTS & SETUP:
-   - MPU-6050
-   - 4x4 Matrix Keypad
-   - LCD1602 
-   - 2N7000
- ============================================================================ */
#include "io_hal.h"

#define LED_ON  1
#define LED_OFF 0

int scanRowPins[ROWS] = {4, 5, 6, 7};
int colPins[COLS]     = {15, 16, 17, 18};

char keys[ROWS][COLS] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

/*------------------------------------------------------
* Function Name:            GPIO_SETUP()
* Description:              This is setting up the rgb led pins as outputs with pullups, keypad rows as outputs set high, and keypad cols as inputs with pullups
* Return Type:              void
* Parameters:               N/A This is a pin in/out setup
------------------------------------------------------*/
void GPIO_SETUP(void){
    int led[3] = {RED, GREEN, BLUE};
    for (int i = 0; i < 3; i++)
    {
        gpio_reset_pin(led[i]);
        gpio_set_direction(led[i], GPIO_MODE_OUTPUT);
        gpio_set_pull_mode(led[i], GPIO_PULLUP_ONLY); 
    }
    for (int i = 0; i < ROWS; i++) 
    {
        gpio_set_direction(scanRowPins[i], GPIO_MODE_OUTPUT);
        gpio_set_level(scanRowPins[i], 1);        
    }
    for (int i = 0; i < COLS; i++) {
        gpio_set_direction(colPins[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(colPins[i], GPIO_PULLUP_ONLY); 
    }  
}
/*------------------------------------------------------
* Function Name:            rgb_set()
* Description:              This is setting the red, green, and blue led pin states based on the given values
* Return Type:              void 
* Parameters:               int r, int g, int b each for the red, blue, and green pin of the led
------------------------------------------------------*/
void rgb_set(int r, int g, int b)
    {
        gpio_set_level(RED,    r? LED_ON : LED_OFF);
        gpio_set_level(GREEN,  g? LED_ON : LED_OFF);
        gpio_set_level(BLUE,   b? LED_ON : LED_OFF);
    }
/*------------------------------------------------------
* Function Name:            scan_keypad()
* Description:              This is scanning the 4x4 matrix keypad row by row, waiting for key release, and returning the pressed char or '\0'
* Return Type:              char
* Parameters:               N/A This is meant to use the predefined pins for the matrix pad for scanning
------------------------------------------------------*/
char scan_keypad(void) {
    for (int i = 0; i < ROWS; i++) {

        gpio_set_level(scanRowPins[i], 0); 
        vTaskDelay(pdMS_TO_TICKS(5));

        for (int k = 0; k < COLS; k++) {
            // 2. pullup configuration
            if (gpio_get_level(colPins[k]) == 0) { 
                while (gpio_get_level(colPins[k]) == 0) {
                    vTaskDelay(pdMS_TO_TICKS(50));
                }
                gpio_set_level(scanRowPins[i], 1);
                return keys[i][k];
            }
        }
        gpio_set_level(scanRowPins[i], 1); 
    }

    return '\0';
}