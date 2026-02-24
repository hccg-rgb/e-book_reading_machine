#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fb.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <wchar.h>
#include <sys/ioctl.h>

#include <ft2build.h>
#include "font_manager.h"

#include FT_FREETYPE_H
#include FT_GLYPH_H

#define FONT_SIZE 12

static FT_Face g_face;

static int freetype_init(char *filename)
{
    FT_Library library;
    int error;

    error = FT_Init_FreeType(&library);              /* initialize library */
    if (error != 0)
    {
        printf("freetype library init failed!\n");
        return -1;
    }

    error = FT_New_Face(library, filename, 0, &g_face);
    if (error != 0)
    {
        printf("freetype new face init failed!\n");
        printf("maybe cannot open %s\n", filename);
        return -1;
    }

    FT_Set_Pixel_Sizes(g_face, FONT_SIZE, 0);

    return 0;
}

static int freetype_setsize(int fontsize)
{
    FT_Set_Pixel_Sizes(g_face, fontsize, 0);

    return 0;
}

static int freetype_get_bitmap(wchar_t dw_code, Font_Bitmap *font_bitmap)
{
    FT_Vector pen;
    FT_GlyphSlot slot = g_face->glyph;

    /* 反推原点 */
    pen.x = font_bitmap->cur_origin_x * 64; /* 单位: 1/64像素 */
    pen.y = font_bitmap->cur_origin_y * 64; /* 单位: 1/64像素 */

    /* 转换：transformation */
    FT_Set_Transform(g_face, 0, &pen);

    /* 加载位图: load glyph image into the slot (erase previous one) */
    FT_Load_Char(g_face, dw_code, FT_LOAD_RENDER);
    // if (error)
    // {
    //     printf("FT_Load_Char error, error code: %d\n", error);
    //     return -1;
    // }

    font_bitmap->pucbuffer                = slot->bitmap.buffer;
    font_bitmap->disp_region_buff.xleftup = slot->bitmap_left;
    font_bitmap->disp_region_buff.yleftup = font_bitmap->cur_origin_y * 2 - slot->bitmap_top;
    font_bitmap->disp_region_buff.y_width = slot->bitmap.rows;
    font_bitmap->disp_region_buff.x_width = slot->bitmap.width;
    font_bitmap->next_origin_x            = font_bitmap->cur_origin_x + slot->advance.x / 64;
    font_bitmap->next_origin_y            = font_bitmap->cur_origin_y;

    return 0;    
}

static int freetype_compute_string_bbox(wchar_t *wstr, Pdisp_Region_Buff pdisp_region_buff)
{
    int i;
    int error;
    FT_BBox bbox;
    FT_BBox glyph_bbox;
    FT_Vector pen;
    FT_Glyph  glyph;
    FT_GlyphSlot slot = g_face->glyph;

    /* 初始化 */
    bbox.xMin = bbox.yMin = 32000;
    bbox.xMax = bbox.yMax = -32000;

    /* 指定原点为(0, 0) */
    pen.x = 0;
    pen.y = 0;
    /* 计算每个字符的bounding box */
    /* 先translate, 再load char, 就可以得到它的外框了 */
    for (i = 0; i < wcslen(wstr); i++)
    {
        /* 转换：transformation */
        FT_Set_Transform(g_face, 0, &pen);

        /* 加载位图: load glyph image into the slot (erase previous one) */
        error = FT_Load_Char(g_face, wstr[i], FT_LOAD_RENDER);
        // if (error)
        // {
        //     printf("FT_Load_Char error\n");
        //     return -1;
        // }

        /* 取出glyph */
        error = FT_Get_Glyph(g_face->glyph, &glyph);
        if (error)
        {
            printf("FT_Get_Glyph error!\n");
            return -1;
        }
        
        /* 从glyph得到外框: bbox */
        FT_Glyph_Get_CBox(glyph, FT_GLYPH_BBOX_TRUNCATE, &glyph_bbox);

        /* 更新外框 */
        if ( glyph_bbox.xMin < bbox.xMin )
            bbox.xMin = glyph_bbox.xMin;

        if ( glyph_bbox.yMin < bbox.yMin )
            bbox.yMin = glyph_bbox.yMin;

        if ( glyph_bbox.xMax > bbox.xMax )
            bbox.xMax = glyph_bbox.xMax;

        if ( glyph_bbox.yMax > bbox.yMax )
            bbox.yMax = glyph_bbox.yMax;
        
        /* 计算下一个字符的原点: increment pen position */
        pen.x += slot->advance.x;
        pen.y += slot->advance.y;
    }

    /* return string bbox */
    pdisp_region_buff->xleftup = bbox.xMin;
    pdisp_region_buff->yleftup = bbox.yMin;
    pdisp_region_buff->x_width = bbox.xMax - bbox.xMin + 1;
    pdisp_region_buff->y_width = bbox.yMax - bbox.yMin + 1;
    
    return 0;
}

static Font_Bit_Opr g_font_bit_opr = {
    .name = "freetype",
    .init = freetype_init,
    .setsize = freetype_setsize,
    .get_bitmap = freetype_get_bitmap,
    .compute_string_bbox = freetype_compute_string_bbox
};

void freetype_register(void)
{
    fonts_put_linklist(&g_font_bit_opr);
}
