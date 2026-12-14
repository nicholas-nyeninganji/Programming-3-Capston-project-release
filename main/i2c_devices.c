/* ============================================================================
- @File: i2c_devices.c 
- @Target: ESP32-S3-DevKitC-1-N8R2
- @Course:      Programming 3 — Capstone Project
- 
- @Description: drivers for the two devices on the ESP32-S3's shared I²C bus (SDA: GPIO 38, SCL: GPIO 37).
  It sets up the bus as master, drives an LCD1602 display in 4-bit mode through a PCF8574 backpack, and wakes and reads an MPU-6050, converting its raw data into acceleration (g), rotation (°/s) and temperature (°C).
  The LCD sits on the 5 V side of a 2N7000 level shifter, and the MPU-6050 on the 3.3 V side.
- 
- Shared I2C bus (GPIO 38 SDA / GPIO 37 SCL), legacy driver (ESP-IDF 5.1.x):
-   - LCD1602 + PCF8574 backpack (5 V side of the 2N7000 level shifter)
-   - MPU-6050 (3.3 V side) - bus + register code taken from the prof's example
 *
- REQUIRED ESP32S3 COMPONENTS & SETUP:
-   - MPU-6050
-   - 4x4 Matrix Keypad
-   - LCD1602
-   - 2N7000
- ============================================================================ */
#include "i2c_devices.h"
/*******************************************************************************
- LCD
 ******************************************************************************/
/*------------------------------------------------------
* Function Name:            lcd_write_nibble()
* Description:              This is sending a 4-bit nibble over i2c to the pcf8574 and toggling the enable pin so the lcd latches it
* Return Type:              void
* Parameters:               uint8_t nibble, uint8_t r
------------------------------------------------------*/
void lcd_write_nibble(uint8_t nibble, uint8_t rs)// rs = register selection
{
    uint8_t data = (nibble & 0xF0) | rs | 0x08;// saying data is the culmination of rs, nibbles upper 4 bits and bit 3
    uint8_t seq[2] = { data | 0x04, data };
    i2c_master_write_to_device(I2C_MASTER_NUM, LCD_ADDR, seq, sizeof(seq), 100 / portTICK_PERIOD_MS);
    esp_rom_delay_us(50);
}
/*------------------------------------------------------
* Function Name:            lcd_send_cmd()
* Description:              This is splitting a command byte into upper and lower nibbles and sending them as commands to the lcd
* Return Type:              void
* Parameters:               uint8_t cmd
------------------------------------------------------*/
void lcd_send_cmd(uint8_t cmd)
{
    lcd_write_nibble(cmd & 0xF0, 0x00);
    lcd_write_nibble((cmd << 4) & 0xF0, 0x00);
    if (cmd == 0x01 || cmd == 0x02)
    {
        esp_rom_delay_us(2000);
    }
}
/*------------------------------------------------------
* Function Name:            lcd_send_char()
* Description:              This is splitting a char into two nibbles and sending it to lcd data memory (rs = 1)
* Return Type:              void
* Parameters:               char c
------------------------------------------------------*/
void lcd_send_char(char c)
{
    lcd_write_nibble(c & 0xF0, 0x01);
    lcd_write_nibble((c << 4) & 0xF0, 0x01);
}
/*------------------------------------------------------
* Function Name:            lcd_send_string ()
* Description:              This is looping through a string and printing each char to the lcd
* Return Type:              void
* Parameters:               const char *str
------------------------------------------------------*/
void lcd_send_string(const char *str)
{
    while (*str)
    {
        lcd_send_char(*str++);
    }
}
/*------------------------------------------------------
* Function Name:            lcd_set_cursor()
* Description:              This is moving the lcd cursor to the given col and row using the row offsets
* Return Type:              void
* Parameters:               uint8_t col, uint8_t row
------------------------------------------------------*/
void lcd_set_cursor(uint8_t col, uint8_t row) {
    uint8_t row_offsets[] = {0x00, 0x40};
    lcd_send_cmd(0x80 | (col + row_offsets[row]));
}
/*------------------------------------------------------
* Function Name:            lcd_init()
* Description:              This is running the power-up reset sequence, switching to 4-bit mode, and setting up the display and cursor
* Return Type:              void
* Parameters:               N/A This is turning on the lcd backlight as well as setting up font display
------------------------------------------------------*/
void lcd_init(void) {
    vTaskDelay(pdMS_TO_TICKS(500)); // Wait for LCD power-on
    lcd_write_nibble(0x30, 0x00);
    vTaskDelay(pdMS_TO_TICKS(500));
    lcd_write_nibble(0x30, 0x00);
    vTaskDelay(pdMS_TO_TICKS(150));
    lcd_write_nibble(0x30, 0x00);
    lcd_write_nibble(0x20, 0x00);  // Switch to 4-bit mode

    lcd_send_cmd(0x28); // 4-bit, 2 lines, 5x8 font
    lcd_send_cmd(0x0C); // Display ON, cursor OFF
    lcd_send_cmd(0x06); // Entry mode: auto-increment cursor
    lcd_send_cmd(0x01); // Clear display
}

/*******************************************************************************
- I2C bus + MPU-6050 (Ash's code)
 ******************************************************************************/
/**
- @brief   Configures and installs the ESP-IDF I2C Master driver on I2C_NUM_0.
 *
- @param   None
- @return  esp_err_t   ESP_OK on success, or an ESP-IDF error code if
-                      parameter configuration or driver installation fails.
 */
esp_err_t i2c_master_init()
{
    // Define I2C Master configuration parameters
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,               // Configure ESP32-S3 as I2C Controller (Master)
        .sda_io_num = I2C_MASTER_SDA_IO,       // Route SDA signal to GPIO 38
        .scl_io_num = I2C_MASTER_SCL_IO,       // Route SCL signal to GPIO 37
        .sda_pullup_en = GPIO_PULLUP_ENABLE,   // Enable internal weak pull-up on SDA
        .scl_pullup_en = GPIO_PULLUP_ENABLE,   // Enable internal weak pull-up on SCL
        .master.clk_speed = I2C_MASTER_FREQ_HZ,// Set clock frequency
    };

    // Apply configuration structure to the I2C hardware port
    esp_err_t err = i2c_param_config(I2C_MASTER_NUM, &conf);
    if (err != ESP_OK) return err;

    // Install the I2C driver in Master mode
    return i2c_driver_install(I2C_MASTER_NUM,
                              conf.mode,
                              I2C_MASTER_RX_BUF_DISABLE,
                              I2C_MASTER_TX_BUF_DISABLE,
                              0);
}

/**
- @brief   Writes a single byte of data to a specific internal register of the MPU-6050.
-          Executes: START -> [MPU6050_ADDR + W] -> reg_addr -> data -> STOP.
 *
- @param   reg_addr    The 8-bit internal register address in the MPU-6050 to write to.
- @param   data        The 8-bit value to write into that register.
- @return  esp_err_t   ESP_OK if the device acknowledged all bytes, or error code on failure.
 */
esp_err_t mpu6050_write_byte(uint8_t reg_addr, uint8_t data)
{
    // Pack the target register address and the data byte into a 2-byte transmission buffer
    uint8_t buf[2] = { reg_addr, data };

    // Transmit both bytes over the I2C bus to the MPU-6050
    return i2c_master_write_to_device(I2C_MASTER_NUM,
                                      MPU6050_ADDR,
                                      buf,
                                      sizeof(buf),
                                      1000 / portTICK_PERIOD_MS);
}

/**
- @brief   Reads one or more consecutive bytes from the MPU-6050 starting at a
-          specified register address using a Combined Format transaction
-          (Write register address -> Repeated Start -> Read 'len' bytes).
 *
- @param   reg_addr    The starting 8-bit register address inside the MPU-6050.
- @param   data        Pointer to the destination buffer where read bytes will be stored.
- @param   len         Number of consecutive bytes to read into the buffer.
- @return  esp_err_t   ESP_OK on success, or an ESP-IDF error code on timeout/NACK.
 */
esp_err_t mpu6050_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len)
{
    // Perform combined write-then-read transaction using a Repeated Start (Sr) condition
    return i2c_master_write_read_device(I2C_MASTER_NUM,
                                        MPU6050_ADDR,
                                        &reg_addr,
                                        1,
                                        data,
                                        len,
                                        1000 / portTICK_PERIOD_MS);
}

/**
- @brief   Wakes the MPU-6050 from sleep mode by writing 0x00 to PWR_MGMT_1 (0x6B)
-          (same step as in the prof's app_main).
 */
esp_err_t mpu6050_init(void)
{
    return mpu6050_write_byte(MPU6050_PWR_MGMT_1, 0x00);
}

/**
- @brief   Burst-reads 14 bytes starting at ACCEL_XOUT_H (0x3B) exactly like the
-          prof's example, then converts the raw values to real units.
 */
esp_err_t mpu6050_read(mpu_data_t *d)
{
    // data[0..5]  -> Accelerometer X, Y, Z (High & Low bytes: 0x3B - 0x40)
    // data[6..7]  -> Temperature High & Low bytes (0x41 - 0x42)
    // data[8..13] -> Gyroscope X, Y, Z (High & Low bytes: 0x43 - 0x48)
    uint8_t data[14];
    esp_err_t err = mpu6050_read_bytes(MPU6050_ACCEL_XOUT_H, data, sizeof(data));
    if (err != ESP_OK) return err;

    // Reconstruct 16-bit signed integers (High byte << 8 | Low byte)
    int16_t ax = (data[0] << 8) | data[1];    // Accel X (0x3B, 0x3C)
    int16_t ay = (data[2] << 8) | data[3];    // Accel Y (0x3D, 0x3E)
    int16_t az = (data[4] << 8) | data[5];    // Accel Z (0x3F, 0x40)
    int16_t temp = (data[6] << 8) | data[7];  // Temp    (0x41, 0x42)  (added: prof's example skipped it)
    int16_t gx = (data[8] << 8) | data[9];    // Gyro X  (0x43, 0x44)
    int16_t gy = (data[10] << 8) | data[11];  // Gyro Y  (0x45, 0x46)
    int16_t gz = (data[12] << 8) | data[13];  // Gyro Z  (0x47, 0x48)

    // Added: convert raw values to real units (default ranges: +/-2 g, +/-250 deg/s)
    d->ax = ax / 16384.0f;  d->ay = ay / 16384.0f;  d->az = az / 16384.0f;
    d->gx = gx / 131.0f;    d->gy = gy / 131.0f;    d->gz = gz / 131.0f;
    d->temp_c = temp / 340.0f + 36.53f;         // MPU-6050 datasheet formula
    return ESP_OK;
}