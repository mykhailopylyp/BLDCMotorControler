#include "drv8305.h"

static uint8_t input_buffer[2];
static uint8_t output_buffer[2];

void drv_init(SPI_HandleTypeDef* spi)
{
    hspi = spi;
    drv_write_cmd(0xA, 0b111111);
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET);
}

void drv_deinit()
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET);
}

uint16_t drv_write(uint16_t input)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    input_buffer[0] = input & ((1 << 8) - 1);
    input_buffer[1] = input >> 8 & ((1 << 8) - 1);
    
    if (HAL_SPI_TransmitReceive(hspi, input_buffer, output_buffer, 2, HAL_MAX_DELAY) != HAL_OK)
    {
        Error_Handler();
    }

    uint16_t output = ((uint16_t)output_buffer[1] << 8) | output_buffer[0];
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
    //HAL_DELAY(1);
    return output;
}

uint16_t drv_read_cmd(uint16_t addr)
{
    uint16_t input = (1 << 15) | (addr << 11);
    uint16_t output = drv_write(input);
    return output & ((1 << 11) - 1);
}

uint16_t drv_write_cmd(uint16_t addr, uint16_t data)
{
    uint16_t input = ((addr & 0b1111) << 11) | (data & 0b1111111111);
    uint16_t output = drv_write(input);
    return output;
}

void drv_on_gpio_even(uint16_t GPIO_Pin)
{
    if (GPIO_Pin != GPIO_PIN_8)
        return;

    GPIO_PinState state = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_8);
    if (state == GPIO_PIN_RESET)
    {
        // fault
        // Read 0x1 registry and verify if FAULT bit is set
        uint16_t data = drv_read_cmd(0x1);
        // verify if FAULT registry is set
        if (data & (1 << 10)){
            // real fault
            Error_Handler();  
        }
        else {
            // warning
            Error_Handler();
        }
    }
}
