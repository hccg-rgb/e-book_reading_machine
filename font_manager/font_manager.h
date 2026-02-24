#ifndef __FONT_MANAGER_H__
#define __FONT_MANAGER_H__

#include "disp_manager.h"
#include "font_manager.h"
#include <ft2build.h>
#include <wchar.h>

#include FT_FREETYPE_H
#include FT_GLYPH_H

typedef struct Font_Bitmap{
    Disp_Region_Buff disp_region_buff;
    int cur_origin_x;
    int cur_origin_y;
    int next_origin_x;
    int next_origin_y;
    char *pucbuffer;
} Font_Bitmap;

typedef struct Font_Bit_Opr{
    char *name;
    int (*init)(char *filename);
    int (*setsize)(int size);
    int (*get_bitmap)(wchar_t dw_code, Font_Bitmap *font_bitmap);
    int (*compute_string_bbox)(wchar_t *wstr, Pdisp_Region_Buff pdisp_region_buff);
    struct Font_Bit_Opr *pNext;
} Font_Bit_Opr;

void freetype_register(void);

void fonts_register(void);
int fonts_put_linklist(Font_Bit_Opr *font_bit_opr);
int font_select_init(char *name, char *filename);
int font_setsize(int fontsize);
int font_get_bitmap(wchar_t dw_code, Font_Bitmap *font_bitmap);
int font_draw_bitmap(Font_Bitmap *font_bitmap, Disp_Buff *Pdisp_buff, unsigned int dwcolor);
int font_set_start_point(Font_Bitmap *pfont_bitmap, int x, int y);
int font_compute_string_region(wchar_t *wstr, Pdisp_Region_Buff pdisp_region_buff);
int font_print_string(Font_Bitmap *pfont_bitmap, Disp_Buff *pdisp_buff, wchar_t *string, int dwcolor, int start_x, int start_y);

#endif /* __FONT_MANAGER_H__ */
