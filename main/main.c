/* ============================================================================
 * @File: main.c 
 * @Target: ESP32-S3-DevKitC-1-N8R2
 * @Course:      Programming 3 — Capstone Project
 *
 * @Description: Simulation of a circuit that reads the weather gyro and acceleration data, prompts user to input a password in order to display this data
 * 
 * REQUIRED ESP32S3 COMPONENTS & SETUP:
 *   - MPU-6050
 *   - 4x4 Matrix Keypad
 *   - LCD1602 
 *   - 2N7000
 * ============================================================================ */
#include <stdio.h>
 #include "io_hal.h"
#include "i2c_devices.h"
/*******************************************************************************
 * Definitions
 ******************************************************************************/
char password[] = "1234";
char YourInput[16];
int inputindex = 0;

#define IDLE_PRINT_LOOPS  25      // ~1 s of idle loops between "System running..." prints
#define CLEARED_MS        1000    // "Cleared!" message time
#define DENIED_MS         2000    // red LED / "Access Denied!" time
/*******************************************************************************
 * Helpers
 ******************************************************************************/
static void show_idle(void)
{
  rgb_set(1, 1, 0);                         // set blue to active
  lcd_send_cmd(0x01);                       // clear screen
  lcd_set_cursor(0, 0);
  lcd_send_string("Enter Key Code:");
  lcd_set_cursor(0, 1);
  inputindex = 0;                       // reset pin buffer
  memset(YourInput, 0, sizeof(YourInput));
}

static void show_mpu(void)
{
    mpu_data_t d;
    char buf[32], line[17];

    for (int screen = 0; screen < 3; screen++) {        // 0=Accel 1=Gyro 2=Temp
        lcd_send_cmd(0x01);
        lcd_set_cursor(0, 0);
        lcd_send_string(screen == 0 ? "Accel (g):" :
                        screen == 1 ? "Gyro (deg/s):" : "Temp (C):");

        for (int t = 0; t < 6; t++) {                   // 6 x 500 ms = 3 s per screen
            if (mpu6050_read(&d) != ESP_OK) {
                printf("MPU-6050 read error\n");
                vTaskDelay(pdMS_TO_TICKS(500));
                continue;
            }
            printf("Accel: X=%.2f Y=%.2f Z=%.2f | Gyro: X=%.1f Y=%.1f Z=%.1f | Temp: %.1f C\n",
                   d.ax, d.ay, d.az, d.gx, d.gy, d.gz, d.temp_c);

            if      (screen == 0) snprintf(buf, sizeof buf, "%.1f %.1f %.1f", d.ax, d.ay, d.az);
            else if (screen == 1) snprintf(buf, sizeof buf, "%.0f %.0f %.0f", d.gx, d.gy, d.gz);
            else                  snprintf(buf, sizeof buf, "%.1f C", d.temp_c);
            snprintf(line, sizeof line, "%-16.16s", buf);   // pad to 16 so old chars are overwritten
            lcd_set_cursor(0, 1);
            lcd_send_string(line);
            vTaskDelay(pdMS_TO_TICKS(500));
        }
    }
}
/*******************************************************************************
 * Code
 ******************************************************************************/
void app_main(void)
{ 
  int idle_loops = 0;

    GPIO_SETUP();
    ESP_ERROR_CHECK(i2c_master_init());
    if (mpu6050_init() != ESP_OK)
    {
        printf("MPU-6050 not found - check wiring / level shifter\n");    
    }
    lcd_init();
    show_idle();

  while (1) {
        char key = scan_keypad();
 
        // No key: keep printing the idle message without freezing
        if (key == '\0') {
            if (++idle_loops >= IDLE_PRINT_LOOPS) {
                idle_loops = 0;
                printf("System running...\n");
            }
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
        // '*' = clear the current entry (LED stays blue)
        if (key == '*') {
            printf("PIN entry cleared.\n");
            lcd_send_cmd(0x01);
            lcd_set_cursor(0, 0);
            lcd_send_string("Cleared!");
            vTaskDelay(pdMS_TO_TICKS(CLEARED_MS));
            show_idle();
            continue;
        }
 
        // Ignore A-D and '#': only digits 0-9 count as PIN input
        if (key < '0' || key > '9') {
            continue;
        }
 
        // Store the digit and show one '*' per digit on row 1
        YourInput[inputindex++] = key;
        lcd_set_cursor(inputindex - 1, 1);
        lcd_send_string("*");
 
        // Wait until all digits are entered, then check the PIN
        if (inputindex < (int)strlen(password)) {
            continue;
        }
        YourInput[inputindex] = '\0';
 
        if (strcmp(YourInput, password) == 0) {
            // ---- Access Granted: GREEN (stays on during the sensor screens) ----
            printf("Access Granted\n");
            rgb_set(1, 0, 1);
            lcd_send_cmd(0x01);
            lcd_set_cursor(0, 0);
            lcd_send_string("Access Granted!");
            vTaskDelay(pdMS_TO_TICKS(1000));
            show_mpu();                          // Accel -> Gyro -> Temp, 3 s each
        } else {
            // ---- Access Denied: RED ----
            printf("Access Denied\n");
            rgb_set(0, 1, 1);
            lcd_send_cmd(0x01);             // clear first so no leftover chars
            lcd_set_cursor(0, 0);
            lcd_send_string("Access Denied!");
            vTaskDelay(pdMS_TO_TICKS(DENIED_MS));
        }
 
        show_idle();                        // back to blue + prompt, buffer reset
    }
}