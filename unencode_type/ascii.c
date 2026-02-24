#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unencode_manager.h"

uint32_t ascii_get_code(FILE *fp, uint8_t character, uint8_t sizeof_character)
{
    return (uint32_t)character;
}

static Unencode_Opr ascii_unencode_opr = {
    .name = "ascii",
    .headlen = 0,
    .get_code = ascii_get_code
};

void ascii_register(void)
{
    unencode_put_linklist(&ascii_unencode_opr);
}
