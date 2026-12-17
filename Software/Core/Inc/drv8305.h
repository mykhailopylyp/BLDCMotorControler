
#include "main.h"

static SPI_HandleTypeDef* hspi;

void drv_init(SPI_HandleTypeDef* spi);
void drv_deinit();
uint16_t drv_read_cmd(uint16_t addr);
uint16_t drv_write_cmd(uint16_t addr, uint16_t data);
uint16_t drv_write(uint16_t input);
void drv_on_gpio_even(uint16_t GPIO_Pin);
