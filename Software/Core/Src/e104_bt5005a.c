#include "e104_bt5005a.h"
#include "string.h"

static uint8_t select_slave_cmd[] = "AT+ROLE=0";
static uint8_t enable_status_conn_cmd[] = "AT+LOGMSG=0";
// static uint8_t enable_status_conn_cmd[] = "AT";
static uint8_t enter_adv_cmd[] = "AT+ADV=1";
static uint8_t exit_adv_cmd[] = "AT+ADV=0";

static uint8_t connected_msg[] = "\r\nSTA:connected\r\n";
static uint8_t disconnected_msg[] = "\r\nSTA:disconnected\r\n";
static uint8_t wakeup_msg[] = "\r\nSTA:wakeup\r\n";
static uint8_t sleep_msg[] = "\r\nSTA:sleep\r\n";
static uint8_t ok_restore_msg[] = "OK\r\n";
static uint8_t ok_msg[] = "+OK\r\n";
static uint8_t wakeup1_msg[] = "\r\nST:aep\n";

static uint8_t* status_array[] = {
    ok_msg,
    ok_restore_msg,
    sleep_msg,
    wakeup_msg,
    disconnected_msg,
    connected_msg,
    wakeup1_msg
};

typedef enum{
    STATUS_OK = 0,
    STATUS_RESTORE_OK = 1,
    STATUS_SLEEP = 2,
    STATUS_WAKEUP = 3,
    STATUS_DISCONNECTED = 4,
    STATUS_CONNECTED = 5,
    STATUS_WAKEUP1 = 6,
    STATUS_INPROGRESS = 7,
    STATUS_UNKNOWN = 8
} STATUS; 

static UART_HandleTypeDef *uart;
static uint8_t rx_buffer[256];
static uint8_t ptr = 0;
static uint8_t conn_state = 0;
static uint8_t transmition_in_progress = 0;

static const uint8_t* tx_buffer[256];
static uint8_t tx_len[256];
static uint8_t tx_ptr1 = 0;
static uint8_t tx_ptr2 = 0;

void (*receive)(const uint8_t* rx_buffer, uint8_t len);

void transmit(const uint8_t* cmd, uint8_t len)
{
    if (transmition_in_progress)
    {
        tx_buffer[tx_ptr2] = cmd;
        tx_len[tx_ptr2] = len;
        tx_ptr2++;
        return;
    }

    transmition_in_progress = 1;
    if (HAL_UART_Transmit_IT(uart, cmd, len) != HAL_OK)
    {
        Error_Handler();
    }
}

void read()
{
    if (HAL_UART_Receive_IT(uart, rx_buffer + ptr, 1) != HAL_OK)
    {
        Error_Handler();
    }
}

void e104_init(UART_HandleTypeDef *huart, void (*rx)(const uint8_t* rx_buffer, uint8_t len))
{
    uart = huart;
    receive = rx;
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_11, GPIO_PIN_SET);
    HAL_Delay(10);

    read();
    transmit(enable_status_conn_cmd, sizeof(enable_status_conn_cmd) - 1);
}

void e104_tx_complete(UART_HandleTypeDef *huart)
{
    if (huart != uart)
        return;

    transmition_in_progress = 0;
    if (tx_ptr1 != tx_ptr2)
    {
        transmit(tx_buffer[tx_ptr1], tx_len[tx_ptr1]);
        tx_ptr1++;
    }
}

int equal(uint8_t* msg)
{
    int i;
    for(i = 0; i <= ptr; i++)
    {
        if (msg[i] == '\0' || msg[i] != rx_buffer[i])
            break;
    }

    if (i == ptr + 1)
    {
        if (msg[i] == '\0')
            return 0;
        return 1;
    }

    if (msg[i] == '\0')
    {
        // This must not be possible. Otherwise it would've been detected before
        Error_Handler();
    }

    return 2;
}

STATUS get_status()
{
    int cnt = 0;
    for(uint8_t i = 0; i < (uint8_t)STATUS_INPROGRESS; i++)
    {
        int result = equal(status_array[i]);
        if (result == 0)
            return i;

        if (result == 1)
            cnt++;
    }

    if (cnt > 0)
        return STATUS_INPROGRESS;
    return STATUS_UNKNOWN;
}

void execute_connection_seq()
{
    if (conn_state == 0)
    {
        transmit(select_slave_cmd, sizeof(select_slave_cmd) - 1);
    }

    if (conn_state == 1)
    {
        transmit(enter_adv_cmd, sizeof(enter_adv_cmd) - 1);
    }

    if (conn_state == 2)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_4, GPIO_PIN_SET);
    }

    conn_state++;
}

void e104_rx_complete(UART_HandleTypeDef *huart)
{
    if (huart != uart)
        return;

    if (conn_state >= 3)
    {
        receive(rx_buffer, ptr+1);
        ptr = 0;
        read();
        return;
    }

    STATUS result = get_status();
    if (result == STATUS_UNKNOWN)
    {
        Error_Handler();
    }
    else if (result != STATUS_INPROGRESS)
    {
        execute_connection_seq();

        ptr = 0;
    }
    else
    {
        ptr++;
    }

    read();
}

void e104_on_error(UART_HandleTypeDef *huart)
{
    if (huart == uart)
    {
        uint32_t error = HAL_UART_GetError(huart);
// #define HAL_UART_ERROR_NONE              0x00000000U   /*!< No error            */
// #define HAL_UART_ERROR_PE                0x00000001U   /*!< Parity error        */
// #define HAL_UART_ERROR_NE                0x00000002U   /*!< Noise error         */
// #define HAL_UART_ERROR_FE                0x00000004U   /*!< Frame error         */
// #define HAL_UART_ERROR_ORE               0x00000008U   /*!< Overrun error       */
// #define HAL_UART_ERROR_DMA               0x00000010U   /*!< DMA transfer error  */
        uint8_t err = 0;
        switch (error)
        {
            case HAL_UART_ERROR_PE:
                err = 1;
                break;
            case HAL_UART_ERROR_NE:
                err = 1;
                break;
            case HAL_UART_ERROR_FE:
                err = 1;
                break;
            case HAL_UART_ERROR_ORE:
                err = 1;
                break;
            case HAL_UART_ERROR_DMA:
                err = 1;
                break;
            default:
                err = 1;
        }
        Error_Handler();
    }
}