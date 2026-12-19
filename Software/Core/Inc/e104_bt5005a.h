#include "main.h"

void e104_init(UART_HandleTypeDef *huart, void (*rx)(const uint8_t* rx_buffer, uint8_t len));

void e104_tx_complete(UART_HandleTypeDef *huart);

void e104_rx_complete(UART_HandleTypeDef *huart);

void e104_on_error(UART_HandleTypeDef *huart);

void transmit(const uint8_t* cmd, uint8_t len);

