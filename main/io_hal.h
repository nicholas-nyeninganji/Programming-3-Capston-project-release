/* ============================================================================
 * @File: io_hal.h 
 * @Target: ESP32-S3-DevKitC-1-N8R2
 * @Course:      Programming 3 — Capstone Project
 *
 * @Description: 
 * 
 * REQUIRED ESP32S3 COMPONENTS & SETUP:
 *   - MPU-6050
 *   - 4x4 Matrix Keypad
 *   - LCD1602 
 *   - 2N7000
 * ============================================================================ */
#ifndef IO_HAL_H
#define IO_HAL_H

#include <string.h>
#include "freertos/FreeRTOS.h" 
#include "freertos/task.h" 
#include "driver/gpio.h"
/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define ROWS  4
#define COLS  4
#define RED   10
#define GREEN 11
#define BLUE  12


extern int scanRowPins[ROWS];
extern int colPins[COLS];
extern char keys[ROWS][COLS];
 /*******************************************************************************
 * Prototypes
 ******************************************************************************/
char scan_keypad();
void GPIO_SETUP();
void rgb_set(int r, int g, int b);
#endif 