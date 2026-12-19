#include "comm_service.h"
#include "e104_bt5005a.h"
#include "string.h"

void (*exec_cmd)(enum COMMAND cmd);

static uint8_t rx_buffer[256];
static uint8_t rx_ptr = 0;

static uint8_t start_cmd[] = "start+";
static uint8_t stop_cmd[] = "stop+";

void receive_blu(const uint8_t* buffer, uint8_t len)
{
    for(uint8_t i = 0; i < len; i++)
    {
        rx_buffer[rx_ptr++] = buffer[i];
    }

    if (rx_buffer[rx_ptr - 1] != '+')
        return;

    rx_buffer[rx_ptr++] = '\0';
    if (strcmp(rx_buffer, start_cmd) == 0)
    {
        exec_cmd(COMMAND_START);
    }else if (strcmp(rx_buffer, stop_cmd) == 0)
    {
        exec_cmd(COMMAND_STOP);
    } else{
        exec_cmd(UNKNOWN_CMD);
    }
    
    rx_ptr = 0;
}

void comm_init(UART_HandleTypeDef *huart, void (*execute_command)(enum COMMAND cmd))
{
    exec_cmd = execute_command;
    e104_init(huart, receive_blu);
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
  e104_tx_complete(huart);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  e104_rx_complete(huart);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  e104_on_error(huart);
}