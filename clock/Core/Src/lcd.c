#include "lcd.h"

#define LCD_RS        0x01
#define LCD_ENABLE    0x04
#define LCD_BACKLIGHT 0x08

static void LCD_Send(LCD_HandleTypeDef *lcd, uint8_t data, uint8_t rs) {

	uint8_t high = (data & 0xF0) | rs | LCD_BACKLIGHT;
	uint8_t low = ((data << 4) & 0xF0) | rs | LCD_BACKLIGHT;

	//LCD reads data when Enable changes from 1 to 0
	uint8_t buffer[4];
	buffer[0] = high | LCD_ENABLE;
	buffer[1] = high;
	buffer[2] = low | LCD_ENABLE;
	buffer[3] = low;

	HAL_I2C_Master_Transmit(lcd->hi2c, lcd->address, buffer, 4, 100);
}

static void LCD_SendCommand(LCD_HandleTypeDef *lcd, uint8_t cmd) {
	LCD_Send(lcd, cmd, 0x00); //RS=0 for command
}

static void LCD_SendData(LCD_HandleTypeDef *lcd, uint8_t data) {
	LCD_Send(lcd, data, 0x01); //RS=1 for data
}

void LCD_Init(LCD_HandleTypeDef *lcd, I2C_HandleTypeDef *hi2c, uint8_t address) {
	lcd->hi2c = hi2c;
	lcd->address = address << 1;

	HAL_Delay(50);


	LCD_SendCommand(lcd, 0x30);
	HAL_Delay(5);
	LCD_SendCommand(lcd, 0x30);
	HAL_Delay(1);
	LCD_SendCommand(lcd, 0x30);
	HAL_Delay(10);
	LCD_SendCommand(lcd, 0x20);
	HAL_Delay(10);

	// Display configuration
	LCD_SendCommand(lcd, 0x28); //4bit, 2 lines, 5x8 dots
	HAL_Delay(1);
	LCD_SendCommand(lcd, 0x08); //display off
	HAL_Delay(1);
	LCD_SendCommand(lcd, 0x01); //clear display
	HAL_Delay(2);
	LCD_SendCommand(lcd, 0x06); //increment cursor
	HAL_Delay(1);
	LCD_SendCommand(lcd, 0x0C); //display on, cursor off, blink off
}

void LCD_Clear(LCD_HandleTypeDef *lcd) {
	LCD_SendCommand(lcd, 0x01);
	HAL_Delay(2);
}

void LCD_SetCursor(LCD_HandleTypeDef *lcd, uint8_t row, uint8_t col) {
	uint8_t row_offsets[] = { 0x00, 0x40 };
	LCD_SendCommand(lcd, 0x80 | (col + row_offsets[row]));
}

void LCD_Print(LCD_HandleTypeDef *lcd, char *str) {
	while (*str) {
		LCD_SendData(lcd, (uint8_t) (*str));
		str++;
	}
}
