#include "eeprom_images.h"
#include <string.h>
#include <stddef.h>

#define PARAMS_MAGIC 0xA5

// v1 — прежний формат структуры параметров (до появления struct_version/cal_*).
// Нужен только для проверки байт-совместимости при миграции.
typedef struct {
    uint8_t magic;
    ProgramParam programs[PROG_COUNT];
    int32_t pid_kp;
    int32_t pid_ki;
    int32_t pid_kd;
    uint16_t crc;
} EepromParamsV1;

// Проверки на этапе компиляции: если хоть одна сломалась — миграция небезопасна.
typedef char eeprom_v1_size_check[  (sizeof(EepromParamsV1) == 52)                 ? 1 : -1];
typedef char eeprom_v1_crc_off[     (offsetof(EepromParamsV1, crc) == 48)          ? 1 : -1];
typedef char eeprom_v2_ver_off[     (offsetof(EepromParams, struct_version) == 48) ? 1 : -1];
typedef char eeprom_v2_size_check[  (sizeof(EepromParams) <= 128)                  ? 1 : -1];

#define BLOCK_ROWS 16   // число строк в блоке
static uint8_t block_data[BLOCK_ROWS * 40];   // буфер для блока
static uint8_t line_buffer[640];

WashState wash_state;

// структура для редактирования параметров режимлв
ProgramParam default_params[PROG_COUNT] = {
    {60, 1200},     // хлопок
    {40, 1000},     // синтетика
    {30, 800},      // деликатные
    {30, 400},      // шерсть
    {30, 400},      // быстрая 15
    {30, 400},      // полоскание
    {0, 800},       // отжим
    {0, 0}          // настройки (можно оставить нули)
};
EepromParams eeprom_params;

//функция проверки соединения с EEPROM
uint8_t eeprom_test_connection(void)
{
    uint32_t timeout = 100000;   
    
    i2c_start(1);
    
    // Пытаемся обратиться к устройству
    I2C1->DR = EEPROM_I2C_ADDR;  // Адрес + запись
    
    while((I2C1->SR1 & 2) == 0)
    {
        if(--timeout == 0)
        {
            i2c_stop(1);
            return 0;  // Нет ответа
        }
    }
    
    // Получили ответ - устройство присутствует
    volatile int tmp = I2C1->SR1;
    tmp = I2C1->SR2;
    (void)tmp;
    
    i2c_stop(1);
    return 1;  // Устройство ответило
}

/*
* Универсальная функция для записи любого изображения в EEPROM
*/
void EEPROM_WriteImage(uint16_t start_addr, const uint8_t *image_data, uint16_t image_size)
{
    if (!eeprom_test_connection()) {
        ILI9341_FillScreen_DMA(COLOR_RED);
        while(1);
    }
    ILI9341_FillScreen_DMA(COLOR_BLACK);
    // Попытки записи с ретраями
    {
        const int attempts = 3;
        int rc = 1;
        for (int a = 0; a < attempts; a++) {
            rc = i2c_write_mem(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, start_addr, (const char*)image_data, image_size);
            if (rc == 0) break;
            delay_ms(10);
        }
        if (rc != 0) {
            // Критическая ошибка записи EEPROM — показать красный экран и остановиться
            ILI9341_FillScreen_DMA(COLOR_RED);
            while (1);
        }
    }
    ILI9341_FillScreen_DMA(COLOR_GREEN);
    delay_ms(500);
}

/* Функцмя чтения картинки из EEPROM
 * @param x, y          координаты верхнего левого угла
 * @param image_addr    указатель на адрес в EEPROM
 * @param width         ширина в пикселях
 * @param height        высота в пикселях
 */
void DrawImage_FromEEPROM(uint16_t x, uint16_t y,
                          uint16_t image_addr,
                          uint16_t width, uint16_t height)
{
    uint8_t bytes_per_row = (width + 7) / 8;
    int center = height / 2;
    int total_blocks = (height + BLOCK_ROWS - 1) / BLOCK_ROWS; // общее количество блоков
    int center_block = center / BLOCK_ROWS;                    // блок, содержащий центр

    // Перебираем блоки, начиная с центрального, расходясь к краям
    for (int offset = 0; offset <= total_blocks; offset++) {
        // Блок выше центра (если существует)
        int block_above = center_block - offset;
        if (block_above >= 0) {
            uint16_t start_row = block_above * BLOCK_ROWS;
            uint16_t end_row = start_row + BLOCK_ROWS - 1;
            if (end_row >= height) end_row = height - 1;
            uint16_t rows_in_block = end_row - start_row + 1;

            // Читаем блок из EEPROM
            uint16_t addr = image_addr + start_row * bytes_per_row;
            // Чтение с ретраями
            {
                const int attempts = 3;
                int rc = 1;
                for (int a = 0; a < attempts; a++) {
                    rc = i2c_read_eeprom(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, addr,
                                         (char*)block_data, rows_in_block * bytes_per_row);
                    if (rc == 0) break;
                    delay_ms(5);
                }
                if (rc != 0) {
                    // Ошибка чтения — можно пропустить блок или индицировать ошибку
                    ILI9341_FillScreen_DMA(COLOR_RED);
                    while (1);
                }
            }

            // Выводим строки блока (от начала блока к концу)
            for (uint16_t r = 0; r < rows_in_block; r++) {
                uint16_t row = start_row + r;
                const uint8_t *row_data = block_data + r * bytes_per_row;

                // Устанавливаем окно на одну строку
                ILI9341_SetAddressWindow_DMA(x, y + row, x + width - 1, y + row);
                if (ILI9341_WaitForDMA()) {
                    // таймаут DMA — можно добавить логику восстановления или повторной передачи
                    // TODO: обработать ошибку DMA (перезапуск SPI/DMA)
                }
                GPIOB->BRR = GPIO_BRR_BR12;
                GPIOB->BSRR = GPIO_BSRR_BS10;

                // Конвертация в RGB565
                for (uint16_t col = 0; col < width; col++) {
                    uint8_t byte = row_data[col / 8];
                    uint8_t bit = (byte >> (7 - (col % 8))) & 1;
                    uint16_t pixel = bit ? COLOR_YELLOW : COLOR_BLACK;
                    line_buffer[2 * col]     = pixel >> 8;
                    line_buffer[2 * col + 1] = pixel & 0xFF;
                }

                SPI2_Transfer_DMA_NoCS(line_buffer, width * 2);
                if (ILI9341_WaitForDMA()) {
                    // TODO: обработать ошибку DMA
                }
            }
        }

        // Блок ниже центра (если есть и не совпадает с только что выведенным)
        int block_below = center_block + offset;
        if (offset > 0 && block_below < total_blocks) {
            uint16_t start_row = block_below * BLOCK_ROWS;
            uint16_t end_row = start_row + BLOCK_ROWS - 1;
            if (end_row >= height) end_row = height - 1;
            uint16_t rows_in_block = end_row - start_row + 1;

            uint16_t addr = image_addr + start_row * bytes_per_row;
            // Чтение с ретраями
            {
                const int attempts = 3;
                int rc = 1;
                for (int a = 0; a < attempts; a++) {
                    rc = i2c_read_eeprom(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, addr,
                                         (char*)block_data, rows_in_block * bytes_per_row);
                    if (rc == 0) break;
                    delay_ms(5);
                }
                if (rc != 0) {
                    ILI9341_FillScreen_DMA(COLOR_RED);
                    while (1);
                }
            }

            for (uint16_t r = 0; r < rows_in_block; r++) {
                uint16_t row = start_row + r;
                const uint8_t *row_data = block_data + r * bytes_per_row;

                ILI9341_SetAddressWindow_DMA(x, y + row, x + width - 1, y + row);
                if (ILI9341_WaitForDMA()) {
                    // TODO: обработка ошибки
                }
                GPIOB->BRR = GPIO_BRR_BR12;
                GPIOB->BSRR = GPIO_BSRR_BS10;

                for (uint16_t col = 0; col < width; col++) {
                    uint8_t byte = row_data[col / 8];
                    uint8_t bit = (byte >> (7 - (col % 8))) & 1;
                    uint16_t pixel = bit ? COLOR_YELLOW : COLOR_BLACK;
                    line_buffer[2 * col]     = pixel >> 8;
                    line_buffer[2 * col + 1] = pixel & 0xFF;
                }

                SPI2_Transfer_DMA_NoCS(line_buffer, width * 2);
                if (ILI9341_WaitForDMA()) {
                    // TODO: обработка ошибки
                }
            }
        }
    }

    while (SPI2->SR & SPI_SR_BSY);
    GPIOB->BSRR = GPIO_BSRR_BS12;
}

// ---- EEPROM: параметры программ и PID (с миграцией v1 -> v2) ----

// Чтение с ретраями: транзиентный сбой I2C не должен приводить к сбросу параметров.
static int eeprom_read_retry(uint16_t addr, void *dst, uint16_t len)
{
    for (int a = 0; a < 3; a++) {
        if (i2c_read_eeprom(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, addr, (char*)dst, len) == 0) {
            return 0;
        }
        delay_ms(5);
    }
    return 1;
}

// Обнуление v2-полей (используется при миграции и как страховка от мусора).
static void ClearV2Fields(void)
{
    eeprom_params.cal_pending = 0;
    eeprom_params.cal_last_valid = 0;
    eeprom_params.cal_last_year = 0;
    eeprom_params.cal_last_month = 0;
    eeprom_params.cal_last_day = 0;
    eeprom_params.cal_last_hour = 0;
    eeprom_params.cal_last_min = 0;
    eeprom_params.cal_last_kp_x1000 = 0;
    eeprom_params.cal_last_ki_x1000 = 0;
    eeprom_params.cal_last_kd_x1000 = 0;
    eeprom_params.cal_last_accuracy = 0;
    eeprom_params.cal_run_count = 0;
    eeprom_params.crc = 0;
}

// Инициализация параметров дефолтными значениями (формат v2).
static void SetDefaultsV2(void)
{
    eeprom_params.magic = PARAMS_MAGIC;
    eeprom_params.struct_version = EEPROM_PARAMS_VERSION;
    memcpy(eeprom_params.programs, default_params, sizeof(default_params));
    eeprom_params.pid_kp = 400;   // 0.4
    eeprom_params.pid_ki = 100;   // 0.1 (совпадает с оптимумом автотюна)
    eeprom_params.pid_kd = 0;
    ClearV2Fields();
}

// функции для чтения блока данных в EEPROM
void LoadProgramParams(void)
{
    // Префикс v1 (offset 0..47) и v2 совпадают байт-в-байт, поэтому читаем
    // сразу всю v2-структуру: если в EEPROM лежит v1 — programs/pid прочтутся
    // корректно, а новые поля окажутся мусором (отличим по struct_version).
    if (eeprom_read_retry(PARAMS_EEPROM_ADDR, &eeprom_params, sizeof(eeprom_params)) != 0) {
        // EEPROM недоступна даже с ретраями — работаем на дефолтах
        SetDefaultsV2();
        SaveProgramParams();
        return;
    }

    // 1. Полностью валидная v2?
    if (eeprom_params.magic == PARAMS_MAGIC &&
        eeprom_params.struct_version == EEPROM_PARAMS_VERSION) {

        // Страховка от ложного совпадения версии: если новые поля — мусор, чистим
        if (eeprom_params.cal_run_count > 200 ||
            eeprom_params.cal_last_valid > 1 ||
            eeprom_params.cal_pending > 1) {
            ClearV2Fields();
        }
        return;
    }

    // 2. Старый формат (v1)? magic тот же, а поля struct_version тогда не было
    //    (на его месте лежал crc) — значит, пришло из старой прошивки.
    if (eeprom_params.magic == PARAMS_MAGIC) {
        EepromParamsV1 v1;
        memcpy(&v1, &eeprom_params, sizeof(v1));   // первые 52 байта == v1

        eeprom_params.magic = PARAMS_MAGIC;
        eeprom_params.struct_version = EEPROM_PARAMS_VERSION;
        memcpy(eeprom_params.programs, v1.programs, sizeof(v1.programs));
        eeprom_params.pid_kp = v1.pid_kp;
        eeprom_params.pid_ki = v1.pid_ki;
        eeprom_params.pid_kd = v1.pid_kd;
        ClearV2Fields();

        SaveProgramParams();   // фиксируем миграцию в EEPROM
        return;
    }

    // 3. Ни v1, ни v2 — свежая EEPROM или сбой: дефолтные значения
    SetDefaultsV2();
    SaveProgramParams();
}

// функции для записи блока данных в EEPROM
void SaveProgramParams(void) {
    
    static EepromParams previous;   // статическая копия последних сохранённых данных
    static uint8_t first = 1;

    if (!first && memcmp(&previous, &eeprom_params, sizeof(eeprom_params)) == 0) {
        return;
    }
    if (memcmp(&previous, &eeprom_params, sizeof(eeprom_params)) == 0) {
        return;  // ничего не изменилось
    }
    // иначе сохраняем
    i2c_write_mem(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, PARAMS_EEPROM_ADDR,
                  (const char*)&eeprom_params, sizeof(eeprom_params));
    // обновляем копию
    memcpy(&previous, &eeprom_params, sizeof(eeprom_params));
}

// записали точку программы
void SaveWashState(void) {
    // Обновляем CRC перед записью
    wash_state.crc = 0; // или вычислить реальную CRC
    i2c_write_mem(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, STATE_EEPROM_ADDR,
                  (const char*)&wash_state, sizeof(wash_state));
    // ILI9341_FillRect_DMA(170, 1, 20, 20, COLOR_GREEN); // использовалось для отладки
}

void LoadWashState(void) {
    i2c_read_eeprom(EEPROM_I2C_NUM, EEPROM_I2C_ADDR, STATE_EEPROM_ADDR,
                    (char*)&wash_state, sizeof(wash_state));
    // ILI9341_FillRect_DMA(130, 1, 20, 20, COLOR_MAGENTA); // использовалось для отладки                
    // Проверка magic и CRC (опционально)
}