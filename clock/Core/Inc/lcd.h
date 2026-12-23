/*
 * lcd.h
 *
 *  Created on: 27 sept. 2026
 *      Author: User
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "main.h"
#include <stdint.h>

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t address;
} LCD_HandleTypeDef;

void LCD_Init(LCD_HandleTypeDef *lcd, I2C_HandleTypeDef *hi2c, uint8_t address);
void LCD_Clear(LCD_HandleTypeDef *lcd);
void LCD_SetCursor(LCD_HandleTypeDef *lcd, uint8_t row, uint8_t col);
void LCD_Print(LCD_HandleTypeDef *lcd, char *str);

#endif /* INC_LCD_H_ */
