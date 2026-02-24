#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unencode_manager.h"

uint32_t unicode_get_code(FILE *fp, uint8_t character, uint8_t char_len)
{
    char_len = 4;

    return (uint32_t)character;
}

static Unencode_Opr unicode_unencode_opr = {
    .name = "unicode",
    .headlen = 0,
    .get_code = unicode_get_code
};

void unicode_register(void)
{
    unencode_put_linklist(&unicode_unencode_opr);
}
