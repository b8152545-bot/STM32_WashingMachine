#ifndef FONT_SITKA_TEXT_H
#define FONT_SITKA_TEXT_H

#include <stdint.h>

/*
 * Структуры формата lcd-image-converter (шаблон "Font").
 * В сгенерированном .c они есть только в комментарии — объявляем здесь.
 */
typedef struct {
    const uint8_t *data;
    uint16_t width;
    uint16_t height;
    uint8_t  dataSize;
} tImage;

typedef struct {
    long int code;          /* для этого шрифта — упакованные байты UTF-8 (big-endian) */
    const tImage *image;
} tChar;

typedef struct {
    int length;
    const tChar *chars;
} tFont;

/* Шрифт из Font_Sitka_Text.c (224 глифа: ASCII + кириллица) */
extern const tFont Font;

#endif /* FONT_SITKA_TEXT_H */
