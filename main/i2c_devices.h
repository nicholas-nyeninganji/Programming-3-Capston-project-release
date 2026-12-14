/* ============================================================================
 * @File: i2c_devices.h 
 * @Target: ESP32-S3-DevKitC-1-N8R2
 * @Course:      Programming 3 — Capstone Project
 * 
 * @Description:Declaration of prototypes, inclusion of needed libraries and defintining addresses for i2c to work
 * 
 * REQUIRED ESP32S3 COMPONENTS & SETUP:
 *   - MPU-6050
 *   - 4x4 Matrix Keypad
 *   - LCD1602 
 *   - 2N7000
 * ============================================================================ */
#ifndef I2C_DEVICES_H
#define I2C_DEVICES_H

#include <stdbool.h>
#include <inttypes.h>           // Fixed-width integer types (uint8_t, int16_t)
#include "driver/i2c.h"         // ESP-IDF I2C Master driver API (legacy, ESP-IDF 5.1.x)
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
/*******************************************************************************
 * Definitions
 ******************************************************************************/
// ----------------------------------------------------------------------------
// ESP32-S3 I2C Master Bus Configuration Macros (from the Ash's MPU-6050 example)
// ----------------------------------------------------------------------------
#define I2C_MASTER_SCL_IO           37         // GPIO pin for I2C Serial Clock (SCL)
#define I2C_MASTER_SDA_IO           38         // GPIO pin for I2C Serial Data (SDA)
#define I2C_MASTER_NUM              I2C_NUM_0  // Hardware I2C Controller port 0
#define I2C_MASTER_FREQ_HZ          400000 
#define I2C_MASTER_TX_BUF_DISABLE   0          // Master mode does not require TX ring buffer
#define I2C_MASTER_RX_BUF_DISABLE   0          // Master mode does not require RX ring buffer

#define LCD_ADDR                    0x27       // LCD1602 PCF8574 backpack (some use 0x3F)

// ----------------------------------------------------------------------------
// MPU-6050 Device Address & Internal Register Map Definitions
// ----------------------------------------------------------------------------
#define MPU6050_ADDR                0x68       // 7-bit I2C address when AD0 pin is wired to GND
#define MPU6050_WHO_AM_I_REG        0x75       // Device identity register (read-only, returns 0x68)
#define MPU6050_PWR_MGMT_1          0x6B       // Power Management 1 register (controls sleep/clock)
#define MPU6050_ACCEL_XOUT_H        0x3B       // Starting register for 14-byte sensor burst read

// Converted MPU-6050 readings (real units, used by the LCD + Serial output)
typedef struct {
   float ax, ay, az;   // g
   float gx, gy, gz;   // deg/s
   float temp_c;       // Celsius
} mpu_data_t;
 /*******************************************************************************
 * Prototypes
 ******************************************************************************/
void lcd_write_nibble(uint8_t nibble, uint8_t rs);
void lcd_send_cmd(uint8_t cmd);
void lcd_send_char(char c);
void lcd_send_string(const char *str);
void lcd_set_cursor(uint8_t col, uint8_t row);
void lcd_init(void);

// I2C function prototypes
esp_err_t i2c_master_init();
esp_err_t mpu6050_write_byte(uint8_t reg_addr, uint8_t data);
esp_err_t mpu6050_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len);
esp_err_t mpu6050_init(void);               // wakes the MPU-6050 from sleep
esp_err_t mpu6050_read(mpu_data_t *d);      // burst read + convert to real units
#endif