#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fb.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include "disp_manager.h"
#include "show_ascii.h"

static Pdisp_opr p_first_disp_opr = NULL;
static Pdisp_opr g_selected_disp_opr = NULL;
static Disp_Buff g_tdisp_buff;
static Pdisp_Buff p_offscreen_disp_buff = NULL;

void display_init(void)
{
    framebuffer_init();
}

int display_register(Pdisp_opr pdis_opr)
{
    pdis_opr->pNext = p_first_disp_opr;
    p_first_disp_opr = pdis_opr;
    return 0;
}

int display_select(char *name)
{
    Pdisp_opr ptemp = p_first_disp_opr;

    while (ptemp)
    {
        if (strcmp(ptemp -> name, name) == 0)
        {
            g_selected_disp_opr = ptemp;
			printf("find match device: %s\n", name);
            return 0;
        }

        ptemp = ptemp -> pNext;
    }

    printf("select %s failed!\n", name);
    return -1;
}

int display_selected_init(void)
{
    int ret;

    ret = g_selected_disp_opr->device_init();
    if (ret)
    {
        printf("init selected display failed!\n");
		return -1;
    }

	/* 获得真实framebuff，存入全局变量 */
    g_selected_disp_opr->get_framebuf(&g_tdisp_buff);

	/* 获得离线framebuff，存入全局变量 */
	p_offscreen_disp_buff = g_selected_disp_opr->get_offscreen_buff(&g_tdisp_buff);

    return 0;
}

int display_selected_exit(void)
{
    g_selected_disp_opr -> device_exit();

    return 0;
}

void display_put_pixel(int x, int y, unsigned int color)
{
    unsigned char *pen_8 = g_tdisp_buff.disp_buff_base + y * g_tdisp_buff.line_width + x * g_tdisp_buff.pixel_width;
	unsigned short *pen_16;	
	unsigned int *pen_32;	
	unsigned int red, green, blue;	

	pen_16 = (unsigned short *)pen_8;
	pen_32 = (unsigned int *)pen_8;

	switch (g_tdisp_buff.bpp)
	{
		case 8:
		{
			*pen_8 = color;
			break;
		}
		case 16:
		{
			/* 565 */
			red   = (color >> 16) & 0xff;
			green = (color >> 8) & 0xff;
			blue  = (color >> 0) & 0xff;
			color = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3);
			*pen_16 = color;
			break;
		}
		case 32:
		{
			*pen_32 = color;
			break;
		}
		default:
		{
			printf("can't surport %dbpp\n", g_tdisp_buff.bpp);
			break;
		}
	}
}

void display_put_ascii(int x, int y, unsigned char c)
{
	unsigned char *dots = (unsigned char *)&fontdata_8x16[c*16];
	int i, b;
	unsigned char byte;

	for (i = 0; i < 16; i++)
	{
		byte = dots[i];
		for (b = 7; b >= 0; b--)
		{
			if (byte & (1<<b))
			{
				/* show */
				display_put_pixel(x+7-b, y+i, 0xffffff); /* 白 */
			}
			else
			{
				/* hide */
				display_put_pixel(x+7-b, y+i, 0); /* 黑 */
			}
		}
	}
}

void display_def_reg_buf(Pdisp_Region_Buff pdisp_region_buff, int xleftup, int yleftup, int x_width, int y_width)
{
	pdisp_region_buff->xleftup = xleftup;
	pdisp_region_buff->x_width = x_width;
	pdisp_region_buff->yleftup = yleftup;
	pdisp_region_buff->y_width = y_width;
}

int display_flush_region(Pdisp_Region_Buff pdisp_region_buff, Pdisp_Buff offscreen_disp_buff)
{
    return g_selected_disp_opr->flush_region(pdisp_region_buff, p_offscreen_disp_buff);
}

int display_get_dispbuff(Pdisp_Buff pdisp_buff)
{
	return g_selected_disp_opr->get_framebuf(pdisp_buff);
}

Pdisp_Buff display_get_offscreen_buf(void)
{
	return p_offscreen_disp_buff;
}

void disp_clean(Disp_Buff *offscreen_disp_buff, int32_t color)
{
	memset(g_tdisp_buff.disp_buff_base, color, offscreen_disp_buff->xres * offscreen_disp_buff->yres * offscreen_disp_buff->bpp / 8);
}
