#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>
#include <locale.h>

#include "disp_manager.h"
#include "font_manager.h"
#include "unencode_manager.h"
#include "page_manager.h"

Disp_Buff g_disp_buff;
Disp_Buff *p_offscreen_buff = NULL;
Page_Parameter g_page_para;
Page_Opr *g_selected_page = NULL;

#define WHITE 0xffffff
#define FILE_PATH "/root/reading_machine/threebodys_utf8.txt"

#if 1

int main(int argc, char **argv)
{   
    int error;
    // if (argc != 2)
    // {
    //     printf("Usage: %s <fontfile>\n", argv[0]);

    //     return -1;
    // }

    /* initialize display system */
    display_init();
    display_select("framebuffer");
    display_selected_init();
    display_get_dispbuff(&g_disp_buff);
    p_offscreen_buff = display_get_offscreen_buf();

    input_dev_register();
    input_init_dev();

    /* initialize font system */
    fonts_init();
    error = font_select_init("freetype", "simsun.ttc");
    if (error)
    {
        printf("SelectAndInitFont err\n");
		return -1;
    }

    font_setsize(20);
    /* remember first set start point, then get bitmap!!!!!! */
     
    g_page_para.fname = FILE_PATH;
    g_page_para.start_x = 50;
    g_page_para.start_y = 50;
    page_register();
    g_selected_page = page_select("threebody");
    page_set_para(&g_page_para);
    g_selected_page->run_func(p_offscreen_buff);
   
    return 0;
}
#endif
