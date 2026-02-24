#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

#include "font_manager.h"
#include "disp_manager.h"
#include "unencode_manager.h"

static Font_Bit_Opr *font_bit_opr_first = NULL;
static Font_Bit_Opr *g_font_bit_opr = NULL;

void fonts_register(void)
{
    freetype_register();
}

void fonts_init(void)
{
    unencode_opr_register();
    fonts_register();
}

int fonts_put_linklist(Font_Bit_Opr *font_bit_opr)
{
    font_bit_opr->pNext = font_bit_opr_first;
    font_bit_opr_first = font_bit_opr;

    return 0;
}

int font_select_init(char *name, char *filename)
{
    Font_Bit_Opr *pTemp = font_bit_opr_first;

    while (pTemp)
    {
        if (strcmp(name, pTemp->name) == 0)
        {
            pTemp->init(filename);
            g_font_bit_opr = pTemp;

            return 0;
        }
        pTemp = pTemp->pNext;
    }

    return -1;
}

int font_setsize(int fontsize)
{
    return g_font_bit_opr->setsize(fontsize);
}

int font_get_bitmap(wchar_t dw_code, Font_Bitmap *font_bitmap)
{
    return g_font_bit_opr->get_bitmap(dw_code, font_bitmap);
}

int font_set_start_point(Font_Bitmap *pfont_bitmap, int x, int y)
{
    pfont_bitmap->cur_origin_x = x;
    pfont_bitmap->cur_origin_y = y;

    return 0;
}

int font_draw_bitmap(Font_Bitmap *font_bitmap, Disp_Buff *Pdisp_buff, unsigned int dwcolor)
{
    int i, j, p, q;
    int x = font_bitmap->disp_region_buff.xleftup;
    int y = font_bitmap->disp_region_buff.yleftup; 
    int x_max = x + font_bitmap->disp_region_buff.x_width;
    int y_max = y + font_bitmap->disp_region_buff.y_width;
    int width = font_bitmap->disp_region_buff.x_width;
    char *buffer = font_bitmap->pucbuffer;

    for ( j = y, q = 0; j < y_max; j++, q++ )
    {
        for ( i = x, p = 0; i < x_max; i++, p++ )
        {
            if ( i < 0      || j < 0       ||
                i >= Pdisp_buff->xres || j >= Pdisp_buff->yres )
            {
                // printf("beyond the line!\n");
                continue;
            }

            //image[j][i] |= bitmap->buffer[q * bitmap->width + p];
            if (buffer[q * width + p])
            {
                display_put_pixel(i, j, dwcolor);
            }
        }
    }

    return 0;
}

int font_compute_string_region(wchar_t *wstr, Pdisp_Region_Buff pdisp_region_buff)
{
    return g_font_bit_opr->compute_string_bbox(wstr, pdisp_region_buff);
}

int font_print_string(Font_Bitmap *pfont_bitmap, Disp_Buff *pdisp_buff, wchar_t *string, int dwcolor, int start_x, int start_y)
{
    int i = 0, j;
    Disp_Region_Buff cut_string_region;
    wchar_t cut_string[5];
    uint32_t dw_code;
    uint8_t len;
    for (j = 0; j < 5; j++)
    {
        cut_string[j] = string[j];
    }
    font_compute_string_region(cut_string, &cut_string_region);
    font_set_start_point(pfont_bitmap, start_x, start_y);
    while (string[i])
    {
        if (string[i] == L'\n')
        {
            i++;
            font_set_start_point(pfont_bitmap, start_x, pfont_bitmap->cur_origin_y + cut_string_region.y_width + 20);
            
            continue;
        }
        dw_code = unencode_get_code(NULL, string[i], &len);
        if (font_get_bitmap(dw_code, pfont_bitmap))
        {
            printf("failed to get bitmap!\n");
        }
        font_draw_bitmap(pfont_bitmap, pdisp_buff, dwcolor);
        font_set_start_point(pfont_bitmap, pfont_bitmap->next_origin_x, pfont_bitmap->next_origin_y);
        i++;
    }

    return 0;
}
