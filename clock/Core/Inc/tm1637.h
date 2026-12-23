
#ifndef INC_TM1637_H_
#define INC_TM1637_H_

#include "main.h"
#include <stdint.h>
typedef struct {
    GPIO_TypeDef* clk_port;
    uint16_t clk_pin;
    GPIO_TypeDef* dio_port;
    uint16_t dio_pin;
    uint8_t brightness;
} TM1637_HandleTypeDef;


void TM1637_Init(TM1637_HandleTypeDef *dev, GPIO_TypeDef* clk_port, uint16_t clk_pin, GPIO_TypeDef* dio_port, uint16_t dio_pin);
void TM1637_SetBrightness(TM1637_HandleTypeDef *dev, uint8_t brightness);
void TM1637_DisplayTime(TM1637_HandleTypeDef *dev, uint8_t left_number, uint8_t right_number, uint8_t show_colon);
void TM1637_Clear(TM1637_HandleTypeDef *dev);
void TM1637_DisplayTimeBlink(TM1637_HandleTypeDef *ht, uint8_t hours, uint8_t minutes, uint8_t show_hours, uint8_t show_minutes);
#endif /* INC_TM1637_H_ */
