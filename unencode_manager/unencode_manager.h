#ifndef __UNENCODE_MANAGER_H__
#define __UNENCODE_MANAGER_H__

#include <stdint.h>
#include <stdio.h>

// 定义支持的编码类型（可扩展）
typedef enum {
    ENCODE_UNKNOWN,  // 未知编码
    ENCODE_ASCII,    // ASCII
    ENCODE_UTF8,     // UTF-8
    ENCODE_UTF16_LE, // UTF-16 小端（带BOM）
    ENCODE_UTF16_BE, // UTF-16 大端（带BOM）
    ENCODE_GB2312,   // GB2312
    ENCODE_UNICODE
} Encode_Type;

typedef struct Unencode_Opr{
    char *name;
    int headlen;
    uint32_t (*get_code)(FILE *fp, uint8_t character, uint8_t sizeof_character);
    struct Unencode_Opr* pNext;
} Unencode_Opr;

void utf8_register(void);
void ascii_register(void);
void unicode_register(void);

void unencode_opr_register(void);
void unencode_put_linklist(Unencode_Opr *punencode_opr);
Unencode_Opr *unencode_select_opr(char *name);
uint32_t unencode_get_code(FILE *fp, uint8_t character, uint8_t *sizeof_character);

#endif /* __UNENCODE_MANAGER_H__ */
