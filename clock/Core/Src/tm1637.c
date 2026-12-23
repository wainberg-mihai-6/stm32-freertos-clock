#include "tm1637.h"

//0-9 numbers on 7 segment
const uint8_t TM1637_DigitToSegment[] = { 0b00111111, 0b00000110, 0b01011011,
		0b01001111, 0b01100110, 0b01101101, 0b01111101, 0b00000111, 0b01111111,
		0b01101111 };

//delay to adjust frequency for the display
static void TM1637_Delay(void) {
	for (volatile int i = 0; i < 100; i++)
		;
}

static void TM1637_Start(TM1637_HandleTypeDef *dev) {
	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(dev->dio_port, dev->dio_pin, GPIO_PIN_SET);
	TM1637_Delay();
	HAL_GPIO_WritePin(dev->dio_port, dev->dio_pin, GPIO_PIN_RESET);
	TM1637_Delay();
	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_RESET);
}

static void TM1637_Stop(TM1637_HandleTypeDef *dev) {
	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(dev->dio_port, dev->dio_pin, GPIO_PIN_RESET);
	TM1637_Delay();
	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_SET);
	TM1637_Delay();
	HAL_GPIO_WritePin(dev->dio_port, dev->dio_pin, GPIO_PIN_SET);
}

//writing 8 bits on a display
static void TM1637_WriteByte(TM1637_HandleTypeDef *dev, uint8_t data) {
	for (uint8_t i = 0; i < 8; i++) {
		HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_RESET);
		TM1637_Delay();
		if (data & 0x01) {
			HAL_GPIO_WritePin(dev->dio_port, dev->dio_pin, GPIO_PIN_SET);
		} else {
			HAL_GPIO_WritePin(dev->dio_port, dev->dio_pin, GPIO_PIN_RESET);
		}
		TM1637_Delay();
		HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_SET);
		TM1637_Delay();
		data >>= 1;
	}

	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_RESET);
	TM1637_Delay();
	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_SET);
	TM1637_Delay();
	HAL_GPIO_WritePin(dev->clk_port, dev->clk_pin, GPIO_PIN_RESET);
}

void TM1637_Init(TM1637_HandleTypeDef *dev, GPIO_TypeDef *clk_port,
		uint16_t clk_pin, GPIO_TypeDef *dio_port, uint16_t dio_pin) {
	dev->clk_port = clk_port;
	dev->clk_pin = clk_pin;
	dev->dio_port = dio_port;
	dev->dio_pin = dio_pin;
	dev->brightness = 0x8f;
}


void TM1637_DisplayTime(TM1637_HandleTypeDef *dev, uint8_t left_number,
		uint8_t right_number, uint8_t show_colon) {
	uint8_t segments[4];
	segments[0] = TM1637_DigitToSegment[left_number / 10];
	segments[1] = TM1637_DigitToSegment[left_number % 10];
	segments[2] = TM1637_DigitToSegment[right_number / 10];
	segments[3] = TM1637_DigitToSegment[right_number % 10];

	if (show_colon) {
		segments[1] |= 0x80;
	}

	//transmission protocol
	TM1637_Start(dev);
	TM1637_WriteByte(dev, 0x40);
	TM1637_Stop(dev);

	TM1637_Start(dev);
	TM1637_WriteByte(dev, 0xC0);
	for (uint8_t i = 0; i < 4; i++) {
		TM1637_WriteByte(dev, segments[i]);
	}
	TM1637_Stop(dev);

	TM1637_Start(dev);
	TM1637_WriteByte(dev, dev->brightness);
	TM1637_Stop(dev);
}

void TM1637_Clear(TM1637_HandleTypeDef *dev) {
	TM1637_Start(dev);
	TM1637_WriteByte(dev, 0x40);
	TM1637_Stop(dev);

	TM1637_Start(dev);
	TM1637_WriteByte(dev, 0xC0);
	for (uint8_t i = 0; i < 4; i++) {
		TM1637_WriteByte(dev, 0x00);
	}
	TM1637_Stop(dev);
}

void TM1637_DisplayTimeBlink(TM1637_HandleTypeDef *ht, uint8_t hours,
		uint8_t minutes, uint8_t show_hours, uint8_t show_minutes) {
	uint8_t digits[4];
	if (show_hours) {
		digits[0] = TM1637_DigitToSegment[hours / 10];
	} else {
		digits[0] = 0x00;
	}

	if (show_hours) {
		digits[1] = TM1637_DigitToSegment[hours % 10];
	} else {
		digits[1] = 0x00;
	}

	if (show_minutes) {
		digits[2] = TM1637_DigitToSegment[minutes / 10];
	} else {
		digits[2] = 0x00;
	}

	if (show_minutes) {
		digits[3] = TM1637_DigitToSegment[minutes % 10];
	} else {
		digits[3] = 0x00;
	}

	digits[1] |= 0x80;

	TM1637_Start(ht);
	TM1637_WriteByte(ht, 0x40);
	TM1637_Stop(ht);

	TM1637_Start(ht);
	TM1637_WriteByte(ht, 0xC0); //start address
	for (uint8_t i = 0; i < 4; i++) {
		TM1637_WriteByte(ht, digits[i]);
	}
	TM1637_Stop(ht);

	TM1637_Start(ht);
	TM1637_WriteByte(ht, ht->brightness);
	TM1637_Stop(ht);
}
