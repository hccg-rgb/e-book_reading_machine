#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fb.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <stdlib.h>

#include "disp_manager.h"

static int fd_fb;
static struct fb_var_screeninfo var;	/* Current var */
static int screen_size;
static unsigned char *fb_base;
static unsigned int line_width;
static unsigned int pixel_width;

static int fb_device_init(void)
{
    fd_fb = open("/dev/fb0", O_RDWR);
	if (fd_fb < 0)
	{
		printf("can't open /dev/fb0\n");
		return -1;
	}
	if (ioctl(fd_fb, FBIOGET_VSCREENINFO, &var))
	{
		printf("can't get var\n");
		return -1;
	}

	line_width  = var.xres * var.bits_per_pixel / 8;
	pixel_width = var.bits_per_pixel / 8;
	screen_size = var.xres * var.yres * var.bits_per_pixel / 8;
	fb_base = (unsigned char *)mmap(NULL , screen_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd_fb, 0);
	if (fb_base == (unsigned char *)-1)
	{
		printf("can't mmap\n");
		return -1;
	}

	memset(fb_base, 0, screen_size);

	printf("framebuffer init succed!\n");
    return 0;
}

static int fb_get_framebuf(Pdisp_Buff pdisp_buff)
{
    pdisp_buff -> xres 			 = var.xres;
    pdisp_buff -> yres 			 = var.yres;
    pdisp_buff -> bpp  			 = var.bits_per_pixel;
	pdisp_buff -> disp_buff_base = fb_base;
	pdisp_buff -> line_width  	 = line_width;
	pdisp_buff -> pixel_width    = pixel_width;

    return 0;
}

static Pdisp_Buff fb_get_offscreen_framebuf(Pdisp_Buff pdisp_buff)
{
	Pdisp_Buff offscreen_buf = (Pdisp_Buff)malloc(sizeof(Disp_Buff));

	offscreen_buf->xres 		  = pdisp_buff->xres;
	offscreen_buf->yres 	      = pdisp_buff->yres;
	offscreen_buf->bpp 			  = pdisp_buff->bpp;
	offscreen_buf->disp_buff_base = (unsigned char *)malloc(screen_size);
	offscreen_buf->line_width 	  = pdisp_buff->line_width;
	offscreen_buf->pixel_width 	  = pdisp_buff->pixel_width;

	memset(offscreen_buf->disp_buff_base, 0, screen_size);

	return offscreen_buf;
}


int fb_flush_region(Pdisp_Region_Buff pdisp_region_buff, Pdisp_Buff src_pdisp_buff)
{
	memcpy(fb_base, src_pdisp_buff->disp_buff_base, screen_size);

	return 0;
}

static void fb_clean(Pdisp_Buff pdisp_buff, int32_t color)
{
	memset(pdisp_buff->disp_buff_base, color, screen_size);
}

static int fb_device_exit(void)
{
    munmap(fb_base, screen_size);
    close(fd_fb);

    return 0;
}

static disp_opr g_framebuffer_opr = {
    .name         		= "framebuffer",
    .device_init  		= fb_device_init,
    .device_exit  		= fb_device_exit,
    .get_framebuf 		= fb_get_framebuf,
    .flush_region 		= fb_flush_region,
	.clean 		  		= fb_clean,
	.get_offscreen_buff = fb_get_offscreen_framebuf
};

void framebuffer_init(void)
{
    if (display_register(&g_framebuffer_opr) == 0)
	{
		printf("framebuffer register succeed!\n");
	}
}
