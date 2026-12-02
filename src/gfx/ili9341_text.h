

#pragma once
#include <stdint.h>



extern void ILI9341_DrawChar_Opaque_DMA_LineByLine(uint16_t x, uint16_t y,
                                           char c,
                                           const uint8_t *font,
                                           uint8_t width, uint8_t height,
                                           uint16_t color, uint16_t bg);                                 

void DrawNumber_NoFlicker(uint16_t x, uint16_t y,
                          float value, uint8_t is_float,
                          uint8_t decimals,
                          uint8_t align_right, uint8_t max_digits,
                          const uint8_t* font,
                          uint8_t width, uint8_t height,
                          uint16_t color, uint16_t bg);

void ILI9341_DrawChar_Bitmap(uint16_t x, uint16_t y,
                              const uint8_t *bitmap,
                              uint8_t width, uint8_t height,
                              uint16_t color, uint16_t bg);

void ResetNumberCache(uint16_t x, uint16_t y);

//---06,05,2026

void ILI9341_PrintString(uint16_t x, uint16_t y,
                         const char *str,
                         const uint8_t *font,
                         uint8_t width, uint8_t height,
                         uint16_t color,
                         uint16_t bg);

// --- UTF-8 рендер пропорциональным шрифтом кириллицы (Font_Sitka_Text.c) ---
// Вывод строки (латиница + кириллица). font/width/height не нужны.
void ILI9341_PrintStringUtf8(uint16_t x, uint16_t y,
                             const char *str,
                             uint16_t color, uint16_t bg);

// Ширина строки в пикселях (для центрирования/выравнивания)
uint16_t ILI9341_Utf8Width(const char *str);

// Печать строки с предварительной очисткой области (убирает «хвосты» от
// предыдущего, более длинного текста — актуально для пропорционального шрифта).
// clear_w = 0 → чистим до правого края экрана.
void ILI9341_PrintStringUtf8_Clear(uint16_t x, uint16_t y,
                                   const char *str,
                                   uint16_t color, uint16_t bg,
                                   uint16_t clear_w);