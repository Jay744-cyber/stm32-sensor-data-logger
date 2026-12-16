/* USER CODE BEGIN Header */

/**

  ******************************************************************************

  * @file           : main.c

  * @brief          : STM32 DHT11 Sensor Data Logger

  ******************************************************************************

  */

/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/

#include "main.h"

#include "fatfs.h"

#include "sd_spi.h"

/* Private includes ----------------------------------------------------------*/

/* USER CODE BEGIN Includes */

#include <stdio.h>

#include <string.h>
#include <stdint.h>

/* USER CODE END Includes */

/* Private variables ---------------------------------------------------------*/

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;

/* Private function prototypes -----------------------------------------------*/

void SystemClock_Config(void);

static void MX_GPIO_Init(void);

static void MX_USART1_UART_Init(void);

static void MX_SPI1_Init(void);

/* Diagnostics defined in user_diskio.c */

extern volatile uint8_t USER_SD_WriteError;

extern volatile uint8_t USER_SD_DiskWriteStatus;

/* USER CODE BEGIN 0 */

#define DHT11_PORT GPIOA

#define DHT11_PIN  GPIO_PIN_1

#define CSV_FILENAME "DATA_WEEKDAY.CSV"

/* Laptop-synchronized clock baseline (seconds since 2000-01-01). */
static uint64_t g_base_seconds = 0;
static uint32_t g_time_sync_tick = 0;
static uint8_t g_time_synced = 0U;
static uint32_t g_boot_tick = 0U;
static uint8_t g_uart_rx_byte = 0U;
static char g_uart_line[32];
static volatile uint8_t g_uart_line_ready = 0U;
static volatile size_t g_uart_line_length = 0U;
static void UART_Print(const char *message);
static void TimeSync_StartUARTReceive(void);
static void TimeSync_ProcessPendingUART(void);

static uint8_t IsLeapYear(uint32_t year)
{
    return ((year % 4U == 0U) &&
            ((year % 100U != 0U) || (year % 400U == 0U)));
}

static uint8_t DaysInMonth(uint32_t year, uint32_t month)
{
    static const uint8_t days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (month < 1U || month > 12U) return 0U;
    if (month == 2U && IsLeapYear(year)) return 29U;
    return days[month - 1U];
}

static uint8_t IsValidDateTime(uint32_t year, uint32_t month, uint32_t day,
                               uint32_t hour, uint32_t minute, uint32_t second)
{
    return (year >= 2000U && year <= 2099U &&
            month >= 1U && month <= 12U &&
            day >= 1U && day <= DaysInMonth(year, month) &&
            hour <= 23U && minute <= 59U && second <= 59U);
}

static uint64_t DateTimeToSeconds(uint32_t year, uint32_t month, uint32_t day,
                                  uint32_t hour, uint32_t minute, uint32_t second)
{
    uint64_t days = 0U;
    for (uint32_t y = 2000U; y < year; y++)
        days += IsLeapYear(y) ? 366U : 365U;
    for (uint32_t m = 1U; m < month; m++)
        days += DaysInMonth(year, m);
    days += (uint64_t)(day - 1U);
    return days * 86400ULL + (uint64_t)hour * 3600ULL +
           (uint64_t)minute * 60ULL + second;
}

static void SecondsToDateTime(uint64_t value,
                              uint32_t *year, uint32_t *month, uint32_t *day,
                              uint32_t *hour, uint32_t *minute, uint32_t *second)
{
    uint64_t days = value / 86400ULL;
    uint32_t rem = (uint32_t)(value % 86400ULL);
    *year = 2000U;
    while (days >= (IsLeapYear(*year) ? 366U : 365U) && *year < 2100U)
    {
        days -= IsLeapYear(*year) ? 366U : 365U;
        (*year)++;
    }
    *month = 1U;
    while (*month < 12U && days >= DaysInMonth(*year, *month))
    {
        days -= DaysInMonth(*year, *month);
        (*month)++;
    }
    *day = (uint32_t)days + 1U;
    *hour = rem / 3600U;
    *minute = (rem % 3600U) / 60U;
    *second = rem % 60U;
}

/* Calculate weekday from the synchronized calendar date.
 * Index 0 = Monday, ... index 6 = Sunday.
 * 2000-01-01 was a Saturday (index 5).
 */
static const char *WeekdayFromDate(uint32_t year, uint32_t month, uint32_t day)
{
    static const char *names[] = {
        "Monday", "Tuesday", "Wednesday", "Thursday",
        "Friday", "Saturday", "Sunday"
    };
    uint64_t days = DateTimeToSeconds(year, month, day, 0U, 0U, 0U) / 86400ULL;
    return names[(days + 5ULL) % 7ULL];
}

/* Arm one-byte interrupt reception. */
static void TimeSync_StartUARTReceive(void)
{
    if (HAL_UART_Receive_IT(&huart1, &g_uart_rx_byte, 1U) != HAL_OK)
        UART_Print("UART receive interrupt could not be started.\r\n");
}

/* Collect a timestamp line in interrupt context without blocking the main loop. */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1)
        return;

    char ch = (char)g_uart_rx_byte;

    if (g_uart_line_ready == 0U)
    {
        if (ch == '\r')
        {
            /* Ignore carriage return. */
        }
        else if (ch == '\n')
        {
            g_uart_line[g_uart_line_length] = '\0';
            g_uart_line_ready = 1U;
        }
        else if (g_uart_line_length < sizeof(g_uart_line) - 1U)
        {
            g_uart_line[g_uart_line_length++] = ch;
        }
        else
        {
            g_uart_line_length = 0U;
        }
    }

    if (g_uart_line_ready == 0U)
        (void)HAL_UART_Receive_IT(&huart1, &g_uart_rx_byte, 1U);
}

/* Parse a pending laptop timestamp outside interrupt context. */
static void TimeSync_ProcessPendingUART(void)
{
    char line[sizeof(g_uart_line)];
    unsigned int year, month, day, hour, minute, second;

    if (g_uart_line_ready == 0U)
        return;

    memcpy(line, g_uart_line, sizeof(line));
    line[sizeof(line) - 1U] = '\0';
    g_uart_line_ready = 0U;
    g_uart_line_length = 0U;

    if (strlen(line) == 19U &&
        sscanf(line, "%4u-%2u-%2u %2u:%2u:%2u",
               &year, &month, &day, &hour, &minute, &second) == 6 &&
        IsValidDateTime(year, month, day, hour, minute, second))
    {
        g_base_seconds = DateTimeToSeconds(year, month, day, hour, minute, second);
        g_time_sync_tick = HAL_GetTick();
        g_time_synced = 1U;
        UART_Print("TIME_OK\r\n");
        UART_Print("Laptop clock synchronized.\r\n");
    }
    else
    {
        UART_Print("TIME_INVALID: expected YYYY-MM-DD HH:MM:SS.\r\n");
    }

    TimeSync_StartUARTReceive();
}

/* Send a string through UART. */

static void UART_Print(const char *message)

{

    HAL_UART_Transmit(

        &huart1,

        (uint8_t *)message,

        strlen(message),

        HAL_MAX_DELAY

    );

}

/* Configure DHT11 DATA as open-drain output. */

static void DHT11_Pin_Output(void)

{

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;

    GPIO_InitStruct.Pull = GPIO_PULLUP;

    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);

}

/* Configure DHT11 DATA as input. */

static void DHT11_Pin_Input(void)

{

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = DHT11_PIN;

    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;

    GPIO_InitStruct.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(DHT11_PORT, &GPIO_InitStruct);

}

/* Microsecond delay using the Cortex-M3 DWT counter. */

static void delay_us(uint32_t us)

{

    uint32_t start = DWT->CYCCNT;

    uint32_t ticks =

        us * (HAL_RCC_GetHCLKFreq() / 1000000U);

    while ((uint32_t)(DWT->CYCCNT - start) < ticks)

    {

    }

}

/* Send the DHT11 start signal. */

static void DHT11_Start(void)

{

    DHT11_Pin_Output();

    HAL_GPIO_WritePin(

        DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET

    );

    HAL_Delay(20);

    HAL_GPIO_WritePin(

        DHT11_PORT, DHT11_PIN, GPIO_PIN_SET

    );

    delay_us(30);

    DHT11_Pin_Input();

}

/* Check the DHT11 response pulses. */

static uint8_t DHT11_CheckResponse(void)

{

    uint32_t start;

    /* Wait for DATA to go LOW. */

    start = DWT->CYCCNT;

    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET)

    {

        if ((uint32_t)(DWT->CYCCNT - start) >

            (HAL_RCC_GetHCLKFreq() / 100000U))

        {

            return 0;

        }

    }

    /* Wait for the LOW response pulse to end. */

    start = DWT->CYCCNT;

    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_RESET)

    {

        if ((uint32_t)(DWT->CYCCNT - start) >

            (HAL_RCC_GetHCLKFreq() / 10000U))

        {

            return 0;

        }

    }

    /* Wait for the HIGH response pulse to end. */

    start = DWT->CYCCNT;

    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET)

    {

        if ((uint32_t)(DWT->CYCCNT - start) >

            (HAL_RCC_GetHCLKFreq() / 10000U))

        {

            return 0;

        }

    }

    return 1;

}

/* Read one bit from the DHT11. */

static uint8_t DHT11_ReadBit(void)

{

    uint32_t start;

    /* Wait for a HIGH level to end. */

    start = DWT->CYCCNT;

    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET)

    {

        if ((uint32_t)(DWT->CYCCNT - start) >

            (HAL_RCC_GetHCLKFreq() / 10000U))

        {

            return 0;

        }

    }

    /* Wait for the bit's LOW pulse to end. */

    start = DWT->CYCCNT;

    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_RESET)

    {

        if ((uint32_t)(DWT->CYCCNT - start) >

            (HAL_RCC_GetHCLKFreq() / 10000U))

        {

            return 0;

        }

    }

    delay_us(40);

    return (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET);

}

/* Read eight bits to form one byte. */

static uint8_t DHT11_ReadByte(void)

{

    uint8_t value = 0;

    for (uint8_t i = 0; i < 8; i++)

    {

        value <<= 1;

        value |= DHT11_ReadBit();

    }

    return value;

}

/*

 * Read the five DHT11 bytes:

 * data[0] = humidity integer

 * data[1] = humidity decimal

 * data[2] = temperature integer

 * data[3] = temperature decimal

 * data[4] = checksum

 */

static uint8_t DHT11_ReadData(uint8_t data[5])

{

    DHT11_Start();

    if (!DHT11_CheckResponse())

    {

        return 0;

    }

    for (uint8_t i = 0; i < 5; i++)

    {

        data[i] = DHT11_ReadByte();

    }

    uint8_t checksum =

        (uint8_t)(data[0] + data[1] + data[2] + data[3]);

    if (checksum != data[4])

    {

        return 0;

    }

    return 1;

}

/* Print SD initialization status. */

static void SD_PrintStatus(uint8_t status)

{

    char message[50];

    snprintf(

        message,

        sizeof(message),

        "SD init status: %u\r\n",

        (unsigned int)status

    );

    UART_Print(message);

}

/*

 * Create DATA.CSV and its header if the file is empty.

 * Existing records are preserved.

 */

static FRESULT SD_EnsureCsvHeader(void)

{

    FRESULT result;

    FRESULT close_result;

    UINT bytes_written = 0;

    char path[32];

    const char header[] =

        "Date,Weekday,Time,Temperature,Humidity\r\n";

    snprintf(

        path,

        sizeof(path),

        "%s/%s",

        USERPath,

        CSV_FILENAME

    );

    result = f_open(

        &USERFile,

        path,

        FA_OPEN_ALWAYS | FA_WRITE

    );

    if (result != FR_OK)

    {

        return result;

    }

    /* Write the header only when the file is empty. */

    if (f_size(&USERFile) == 0)

    {

        result = f_write(

            &USERFile,

            header,

            sizeof(header) - 1,

            &bytes_written

        );

        if (result == FR_OK &&

            bytes_written != sizeof(header) - 1)

        {

            result = FR_DISK_ERR;

        }

        if (result == FR_OK)

        {

            result = f_sync(&USERFile);

        }

    }

    close_result = f_close(&USERFile);

    if (result == FR_OK)

    {

        result = close_result;

    }

    return result;

}

/*

 * Append one valid temperature/humidity reading with elapsed time to DATA_TM.CSV.

 * The existing contents are never overwritten.

 */

static FRESULT SD_AppendReading(
    uint8_t temperature,
    uint8_t humidity
)
{
    FRESULT result;
    FRESULT close_result;
    UINT bytes_written = 0U;
    char path[32];
    char row[96];
    char message[100];
    int row_length;

    snprintf(path, sizeof(path), "%s/%s", USERPath, CSV_FILENAME);

    if (g_time_synced)
    {
        uint32_t year, month, day, hour, minute, second;
        uint64_t current_seconds = g_base_seconds +
            (uint64_t)((uint32_t)(HAL_GetTick() - g_time_sync_tick) / 1000U);

        SecondsToDateTime(current_seconds, &year, &month, &day,
                          &hour, &minute, &second);

        row_length = snprintf(
            row, sizeof(row),
            "%04lu-%02lu-%02lu,%s,%02lu:%02lu:%02lu,%u C,%u%%\r\n",
            (unsigned long)year, (unsigned long)month, (unsigned long)day,
            WeekdayFromDate(year, month, day),
            (unsigned long)hour, (unsigned long)minute, (unsigned long)second,
            (unsigned int)temperature, (unsigned int)humidity);
    }
    else
    {
        uint32_t uptime = (uint32_t)(HAL_GetTick() - g_boot_tick) / 1000U;
        uint32_t hours = uptime / 3600U;
        uint32_t minutes = (uptime % 3600U) / 60U;
        uint32_t seconds = uptime % 60U;

        row_length = snprintf(
            row, sizeof(row),
            "UNSYNCED,UNKNOWN,UPTIME+%02lu:%02lu:%02lu,%u C,%u%%\r\n",
            (unsigned long)hours, (unsigned long)minutes,
            (unsigned long)seconds,
            (unsigned int)temperature, (unsigned int)humidity);
    }

    if (row_length < 0 || (size_t)row_length >= sizeof(row))
        return FR_INVALID_PARAMETER;

    result = f_open(&USERFile, path, FA_OPEN_ALWAYS | FA_WRITE);
    if (result != FR_OK)
    {
        snprintf(message, sizeof(message), "CSV open failed: %d\r\n", (int)result);
        UART_Print(message);
        return result;
    }

    result = f_lseek(&USERFile, f_size(&USERFile));
    if (result == FR_OK)
    {
        USER_SD_WriteError = 0U;
        USER_SD_DiskWriteStatus = 255U;
        result = f_write(&USERFile, row, (UINT)row_length, &bytes_written);
    }

    if (result == FR_OK && bytes_written != (UINT)row_length)
        result = FR_DISK_ERR;

    if (result == FR_OK)
        result = f_sync(&USERFile);

    close_result = f_close(&USERFile);
    if (result == FR_OK && close_result != FR_OK)
        result = close_result;

    if (result == FR_OK)
    {
        snprintf(message, sizeof(message), "CSV saved: %u C, %u%%\r\n",
                 (unsigned int)temperature, (unsigned int)humidity);
        UART_Print(message);
    }
    else
    {
        snprintf(message, sizeof(message), "CSV write failed: %d, bytes: %u\r\n",
                 (int)result, (unsigned int)bytes_written);
        UART_Print(message);
        snprintf(message, sizeof(message), "SD write error: %u, disk status: %u\r\n",
                 (unsigned int)USER_SD_WriteError,
                 (unsigned int)USER_SD_DiskWriteStatus);
        UART_Print(message);
    }

    return result;
}

/* USER CODE END 0 */

/**

  * @brief The application entry point.

  * @retval int

  */

int main(void)

{

    HAL_Init();

    g_boot_tick = HAL_GetTick();

    SystemClock_Config();

    MX_GPIO_Init();

    MX_USART1_UART_Init();

    MX_SPI1_Init();

    MX_FATFS_Init();

    /* Enable DWT for microsecond timing. */

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0;

    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    UART_Print("\r\nSTM32 Sensor Data Logger\r\n");

    /* Receive laptop time asynchronously; do not block startup. */
    TimeSync_StartUARTReceive();
    UART_Print("UART time sync ready; logging can start without laptop time.\r\n");

    /* Mount the SD card. */

    FRESULT mount_result =

        f_mount(&USERFatFS, USERPath, 1);

    char message[100];

    snprintf(

        message,

        sizeof(message),

        "SD mount result: %d\r\n",

        (int)mount_result

    );

    UART_Print(message);

    if (mount_result != FR_OK)

    {

        UART_Print("SD mount failed. Logging stopped.\r\n");

        while (1)

        {

            HAL_Delay(1000);

        }

    }

    /* Initialize the SD SPI driver. */

    uint8_t sd_status = SD_SPI_Init();

    SD_PrintStatus(sd_status);

    if (sd_status != 0)

    {

        UART_Print("SD initialization failed. Logging stopped.\r\n");

        while (1)

        {

            HAL_Delay(1000);

        }

    }

    /* Create the CSV header if required. */

    FRESULT header_result = SD_EnsureCsvHeader();

    snprintf(

        message,

        sizeof(message),

        "CSV header result: %d\r\n",

        (int)header_result

    );

    UART_Print(message);

    if (header_result != FR_OK)

    {

        UART_Print("CSV preparation failed. Logging stopped.\r\n");

        while (1)

        {

            HAL_Delay(1000);

        }

    }

    UART_Print("Sensor logging started.\r\n");

    /* Main logging loop. */

    while (1)

    {

        /* Apply a laptop timestamp if one has arrived over USART1. */
        TimeSync_ProcessPendingUART();

        uint8_t dht_data[5];

        if (DHT11_ReadData(dht_data))

        {

            uint8_t humidity = dht_data[0];

            uint8_t temperature = dht_data[2];

            snprintf(

                message,

                sizeof(message),

                "Temperature: %u C, Humidity: %u%%\r\n",

                (unsigned int)temperature,

                (unsigned int)humidity

            );

            UART_Print(message);

            /* Save each valid reading to the SD card. */

            SD_AppendReading(temperature, humidity);

        }

        else

        {

            UART_Print("DHT11 read failed; no row saved.\r\n");

        }

        /* DHT11 readings are taken approximately every 2 seconds. */

        HAL_Delay(2000);

    }

}

/**

  * @brief System Clock Configuration

  * @retval None

  */

void SystemClock_Config(void)

{

    RCC_OscInitTypeDef RCC_OscInitStruct = {0};

    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;

    RCC_OscInitStruct.HSEState = RCC_HSE_ON;

    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;

    RCC_OscInitStruct.HSIState = RCC_HSI_ON;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;

    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;

    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)

    {

        Error_Handler();

    }

    RCC_ClkInitStruct.ClockType =

        RCC_CLOCKTYPE_HCLK |

        RCC_CLOCKTYPE_SYSCLK |

        RCC_CLOCKTYPE_PCLK1 |

        RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;

    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;

    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;

    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(

            &RCC_ClkInitStruct,

            FLASH_LATENCY_2) != HAL_OK)

    {

        Error_Handler();

    }

}

/**

  * @brief SPI1 Initialization Function

  */

static void MX_SPI1_Init(void)

{

    hspi1.Instance = SPI1;

    hspi1.Init.Mode = SPI_MODE_MASTER;

    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;

    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;

    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;

    hspi1.Init.NSS = SPI_NSS_SOFT;

    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;

    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;

    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;

    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;

    hspi1.Init.CRCPolynomial = 10;

    if (HAL_SPI_Init(&hspi1) != HAL_OK)

    {

        Error_Handler();

    }

}

/**

  * @brief USART1 Initialization Function

  */

static void MX_USART1_UART_Init(void)

{

    huart1.Instance = USART1;

    huart1.Init.BaudRate = 115200;

    huart1.Init.WordLength = UART_WORDLENGTH_8B;

    huart1.Init.StopBits = UART_STOPBITS_1;

    huart1.Init.Parity = UART_PARITY_NONE;

    huart1.Init.Mode = UART_MODE_TX_RX;

    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;

    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart1) != HAL_OK)

    {

        Error_Handler();

    }

}

/**

  * @brief GPIO Initialization Function

  */

static void MX_GPIO_Init(void)

{

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOC_CLK_ENABLE();

    __HAL_RCC_GPIOD_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();

    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

    /* PC13 output. */

    GPIO_InitStruct.Pin = GPIO_PIN_13;

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* PA1 is switched between output and input by the DHT11 functions.

       PA4 is the SD-card chip-select output. */

    GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_4;

    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;

    GPIO_InitStruct.Pull = GPIO_NOPULL;

    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

}

/**

  * @brief Error Handler

  */

void Error_Handler(void)

{

    __disable_irq();

    while (1)

    {

    }

}

#ifdef USE_FULL_ASSERT

void assert_failed(uint8_t *file, uint32_t line)

{

    /* Add optional assert reporting here. */

}

#endif