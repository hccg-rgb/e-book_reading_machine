#ifndef __DISP_MANAGER_H__
#define __DISP_MANAGER_H__

#include <stdint.h>

#include "common.h"

typedef struct Disp_Buff{
    int xres;
    int yres;
    int line_width;
    int pixel_width;
    int bpp;
    uint32_t page_idx;
    unsigned char *disp_buff_base;
    struct Disp_Buff *pNext;
    struct Disp_Buff *pLast;
}Disp_Buff, *Pdisp_Buff;

typedef struct disp_opr{
    char *name;
    int (*device_init)(void);
    int (*device_exit)(void);
    int (*get_framebuf)(Pdisp_Buff pdisp_buff);
    int (*flush_region)(Pdisp_Region_Buff pdisp_region_buff, Pdisp_Buff src_pdisp_buff);
    void (*clean)(Pdisp_Buff pdisp_buff, int32_t color);
    Pdisp_Buff (*get_offscreen_buff)(Pdisp_Buff pdisp_buff);
    struct disp_opr *pNext;
}disp_opr, *Pdisp_opr;

void framebuffer_init(void);

void display_init(void);
int display_register(Pdisp_opr pdis_opr);
int display_select(char *name);
int display_selected_init(void);
void display_def_reg_buf(Pdisp_Region_Buff pdisp_region_buff, int xleftup, int yleftup, int x_width, int y_width);
void display_put_pixel(int x, int y, unsigned int color);
void display_put_ascii(int x, int y, unsigned char c);
int display_flush_region(Pdisp_Region_Buff pdisp_region_buff, Pdisp_Buff offscreen_disp_buff);
int display_get_dispbuff(Pdisp_Buff pdisp_buff);
void disp_clean(Disp_Buff *offscreen_disp_buff, int32_t color);
Pdisp_Buff display_get_offscreen_buf(void);

#endif /* __DISP_MANAGER_H__ */ 
