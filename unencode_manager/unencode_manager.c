#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#include "unencode_manager.h"

Unencode_Opr *punencode_opr_head = NULL;
Unencode_Opr *punencode_selected_opr = NULL;

void unencode_opr_register(void)
{
    utf8_register();
    ascii_register();
    unicode_register();
}

void unencode_put_linklist(Unencode_Opr *punencode_opr)
{
    punencode_opr->pNext = punencode_opr_head;
    punencode_opr_head = punencode_opr;
}

Unencode_Opr *unencode_select_opr(char *name)
{
    Unencode_Opr *pTemp = punencode_opr_head;

    while (pTemp)
    {
        if (strcmp(name, pTemp->name) == 0)
        {
            punencode_selected_opr = pTemp;

            return pTemp;
        }
        pTemp = pTemp->pNext;
    }
    printf("can't find unencode_opr %s\n", name);

    return NULL;
}

static int unencode_sizeof_utf8(uint8_t character, uint8_t *len) 
{
    if ((character & 0x80) == 0x00) 
    {
        *len = 1;
    } 
    else if ((character & 0xE0) == 0xC0) 
    {
        *len = 2;
    } 
    else if ((character & 0xF0) == 0xE0) 
    {
        *len = 3;
    } 
    else if ((character & 0xF8) == 0xF0) 
    {
        *len = 4;
    } 
    else 
    {
        return 0; // 无效起始字节
    }

    return 1;
}

// static int is_valid_unicode_code_point(uint32_t code_point) {
//     if (code_point > 0x10FFFF) return 0;          // 超出 Unicode 最大范围
//     if (code_point >= 0xD800 && code_point <= 0xDFFF) return 0; // 代理区
//     if ((code_point >= 0xFDD0 && code_point <= 0xFDEF) || (code_point & 0xFFFE) == 0xFFFE) return 0; // 非字符
//     return 1;
// }

Encode_Type unencode_detect_char_encode(uint8_t character, uint8_t *sizeof_character) 
{
    // // 1. 检查 UTF-16 BOM（字节顺序标记）
    // if (data_len >= 2) {
    //     // UTF-16 LE BOM: 0xFF 0xFE
    //     if (data[0] == 0xFF && data[1] == 0xFE) {
    //         return ENCODE_UTF16_LE;
    //     }
    //     // UTF-16 BE BOM: 0xFE 0xFF
    //     if (data[0] == 0xFE && data[1] == 0xFF) {
    //         return ENCODE_UTF16_BE;
    //     }
    // }

    // 2. 校验 UTF-8 编码
    if (unencode_sizeof_utf8(character, sizeof_character)) 
    {
        // 判断是否纯 ASCII（UTF-8 的子集）
        if (*sizeof_character == 1)
        {
            return ENCODE_ASCII;
        }
        // for (int i = 0; i < data_len; i++) {
        //     if (data[i] >= 0x80) {
        //         is_ascii = 0;
        //         break;
        //     }
        // }
        return ENCODE_UTF8;
    }

    // 3. 校验 GB2312 编码（简化版，核心特征）
    // int is_gb2312 = 1;
    // for (int i = 0; i < data_len; ) {
    //     if (data[i] < 0x80) {
    //         // ASCII 字符，单字节
    //         i++;
    //     } else {
    //         // GB2312 双字节：首字节 0xA1-0xF7，次字节 0xA1-0xFE
    //         if (i+1 >= data_len) {
    //             is_gb2312 = 0;
    //             break;
    //         }
    //         if (!((data[i] >= 0xA1 && data[i] <= 0xF7) && 
    //               (data[i+1] >= 0xA1 && data[i+1] <= 0xFE))) {
    //             is_gb2312 = 0;
    //             break;
    //         }
    //         i += 2;
    //     }
    // }
    // if (is_gb2312) {
    //     return ENCODE_GB2312;
    // }

    // uint32_t auto_code = *(uint32_t *)character;
    // if (is_valid_unicode_code_point(auto_code)) {
    //     return ENCODE_UNICODE; // 是合法的 Unicode 码点（uint32_t 格式）
    // } else {
    //     // 尝试按 UTF-32 字节序列解析
    //     const uint8_t *auto_data = (const uint8_t *)character;
    //     uint32_t be_code = (auto_data[0] << 24) | (auto_data[1] << 16) | (auto_data[2] << 8) | auto_data[3];
    //     uint32_t le_code = (auto_data[3] << 24) | (auto_data[2] << 16) | (auto_data[1] << 8) | auto_data[0];
    //     if (is_valid_unicode_code_point(be_code) || is_valid_unicode_code_point(le_code))
    //     {
    //         return ENCODE_UNICODE;
    //     }
    // }
    // 4. 无法识别的编码
    return ENCODE_UNKNOWN;
}

/**
 * @brief 获取编码类型的字符串描述
 * @param type 编码类型
 * @return 编码名称字符串
 */
const char *encode_type_to_str(Encode_Type type) {
    switch (type) {
        case ENCODE_ASCII: return "ascii";
        case ENCODE_UTF8: return "utf8";
        case ENCODE_UTF16_LE: return "utf16le";
        case ENCODE_UTF16_BE: return "utf16be";
        case ENCODE_GB2312: return "gb2312";
        case ENCODE_UNICODE: return "unicode";
        default: return "UNKNOWN";
    }
}

uint32_t unencode_get_code(FILE* fp, uint8_t character, uint8_t *sizeof_character)
{
    char *encode_name;
    encode_name = (char *)encode_type_to_str(unencode_detect_char_encode(character, sizeof_character));
    unencode_select_opr(encode_name);

    return punencode_selected_opr->get_code(fp, character, *sizeof_character);
}
