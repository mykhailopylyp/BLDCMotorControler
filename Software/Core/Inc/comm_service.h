#include "main.h"

enum COMMAND{
    COMMAND_START = 0,
    COMMAND_STOP = 1,
    UNKNOWN_CMD = 2
};

void comm_init(UART_HandleTypeDef *huart, void (*execute_command)(enum COMMAND cmd));
