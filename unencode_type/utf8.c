#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "unencode_manager.h"

uint32_t utf8_get_code(FILE *fp, uint8_t character, uint8_t sizeof_character)
{
    uint32_t unicode;
    // uint8_t *p = (uint8_t *)malloc(sizeof_character + 1);
    uint8_t p[5];
    p[4] = '\0';
    p[0] = character;

    for (int i = 1; i < sizeof_character; i++)
    {
        p[i] = fgetc(fp);
    }
    //4. 计算 Unicode 码点，并校验范围合法性
    switch (sizeof_character) {
        case 2:
            unicode = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
            break;
        case 3:
            unicode = ((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            break;
        case 4:
            unicode = ((p[0] & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            break;
        default:
            unicode = 0;
            break;
    }

    // 5. 输出结果
    return unicode;
}

static Unencode_Opr utf8_unencode_opr = {
    .name = "utf8",
    .headlen = 3,
    .get_code = utf8_get_code
};

void utf8_register(void)
{
    unencode_put_linklist(&utf8_unencode_opr);
}
