#if 0
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include <locale.h>

#include "disp_manager.h"
#include "input_manager.h"
#include "ui.h"
#include "page_manager.h"
#include "config.h"

Button g_buttons[CONFIG_ITEM_MAX_NUM];

wchar_t wchar_name[100] = {0};

#define X_GAP 5
#define Y_GAP 5
#define PRESSED_FORCE 45

static Input_Event g_input_event;
static int item_count;
static Disp_Buff disp_buff;
static int g_font_size;

int main_page_get_font_size(void);

int ms_sleep(unsigned int ms)
{
    struct timespec ts;
    // 分解毫秒为 秒 + 纳秒
    ts.tv_sec = ms / 1000;          // 秒数（1秒=1000毫秒）
    ts.tv_nsec = (ms % 1000) * 1000000;  // 剩余毫秒转为纳秒（1毫秒=1e6纳秒）
    
    // nanosleep 可能被信号中断，需要循环重试
    nanosleep(&ts, &ts); 
    
    return 0;
}

Button *main_page_tchscr()
{
    /* judge region */
    int i;
    int in_x = g_input_event.in_x;
    int in_y = g_input_event.in_y;

    for (i = 0; i < item_count; i++)
    {
        int xleftup = g_buttons[i].region.xleftup;
        int yleftup = g_buttons[i].region.yleftup;
        int xwidth  = g_buttons[i].region.x_width;
        int ywidth  = g_buttons[i].region.y_width;

        if ((in_x > xleftup) && (in_x < xleftup + xwidth) && (in_y > yleftup) && (in_y < yleftup + ywidth))
        {
            if (config_get_item_by_index(i)->can_be_touched)
            {
                if (g_input_event.in_presssure == 0)
                {
                    g_buttons[i].status = !g_buttons[i].status;
                }
            }
            return &g_buttons[i];
        }
    }

    printf("can't find button\n");
    return NULL;
}

Button *main_page_internet(void)
{
    /* message format: "<devices name> ok(or percent)" */
    int i;
    char *message = g_input_event.in_string;
    char name[100];
    char status[100];
    sscanf(message, "%s %s", name, status);
    name[99] = '\0';
    status[99] = '\0';
    
    for (i = 0; i < item_count; i++)
    {
        if (strcmp(name, g_buttons[i].name) == 0)
        {
            g_buttons[i].status = !strcmp(status, "ok");

            return &g_buttons[i];
        }
    }

    return NULL;
}

Button *main_page_get_button_from_event(Input_Event *pinput_event)
{
    if (pinput_event->in_type == TOUCH_SCREEN)
    {
        return main_page_tchscr();
    }
    else if (pinput_event->in_type == INTERNET)
    {
        return main_page_internet();
    }
    else
    {
        return NULL;
    }
}

int main_page_button_trigger(Button* pbutton, Pdisp_Buff pdisp_buff, Input_Event *input_event)
{
    if (pbutton->status)
    {
        pbutton->fill_region(pbutton, GREEN);
        pbutton->print_string(pbutton, &disp_buff, g_font_size, BLACK);

        return 0;
    }
    else if (!pbutton->status)
    {
        pbutton->fill_region(pbutton, RED);
        pbutton->print_string(pbutton, &disp_buff, g_font_size, BLACK);

        return 0;
    }
    else
    {
        return -1;
    }
}

int main_page_get_font_size(void)
{
    Disp_Region_Buff font_all_region;
    int i, index = 0;
    int len, max_len = -1;
    float k, kx, ky;
    for (i = 0; i < item_count; i++)
    {
        len = strnlen(g_buttons[i].name, 100);
        if (len > max_len)
        {
            max_len = len;
            index = i;
        }
    }

    setlocale(LC_ALL, "");
    mbstowcs(wchar_name, g_buttons[index].name, strlen(g_buttons[index].name) + 1);

    font_setsize(100);
    font_compute_string_region(wchar_name, &font_all_region);

    kx = (float)g_buttons[index].region.x_width / 1.618f / font_all_region.x_width;
    ky = (float)g_buttons[index].region.y_width / 1.618f / font_all_region.y_width;
    k = kx < ky ? kx : ky;

    return 100 * k;
}

int main_page_generate(void)
{
    display_get_dispbuff(&disp_buff);

    int line, list, button_index = 0;
    item_count = config_get_item_count();
    int xres = disp_buff.xres;
    int yres = disp_buff.yres;
    int xwidth = sqrt(1.0f / 0.618f * xres * yres / item_count);
    int buttons_per_line = xres / xwidth + 1;
    int buttons_per_list = (item_count / buttons_per_line * buttons_per_line) < item_count ? (item_count / buttons_per_line + 1) : (item_count / buttons_per_line);
    xwidth = xres / buttons_per_line;
    int ywidth = 0.618f * xwidth;
    int xstart = (xres - buttons_per_line * xwidth) / 2;
    int ystart = (yres - buttons_per_list * ywidth) / 2;

    for (line = 0; (line < buttons_per_line) && (button_index < item_count); line++)
    {
        for (list = 0; (list < buttons_per_list) && (button_index < item_count); list++)
        {
            g_buttons[button_index].region.xleftup = xstart + line * xwidth;
            g_buttons[button_index].region.yleftup = ystart + list * ywidth;
            g_buttons[button_index].region.x_width = xwidth - X_GAP;
            g_buttons[button_index].region.y_width = ywidth - Y_GAP;

            button_init(&g_buttons[button_index], config_get_item_by_index(button_index)->name, NULL, NULL, main_page_button_trigger);
            
            g_buttons[button_index].fill_region(&g_buttons[button_index], RED);
            button_index++;
        }
    }

    g_font_size = main_page_get_font_size();

    for (int i = 0; i < item_count; i++)
    {
        g_buttons[i].print_string(&g_buttons[i], &disp_buff, g_font_size, BLACK);
    }

    return 0;
}

int main_page_func(void *parameter)
{
    int error;
    Button *triggered_button = NULL;
    
    /* read config file */
    error = config_analyze_file(CONFIG_FILE);
    if (error)
    {
        printf("can't read file %s\n", CONFIG_FILE);

        return -1;
    }
    /* initialize as config file */
    main_page_generate();
    while (1)
    {
        /* read input event */
        input_get_event(&g_input_event);

        triggered_button = main_page_get_button_from_event(&g_input_event);
        if (triggered_button == NULL)
        {
            printf("triggered_button doesn't exit\n");
            return -1;
        }
        triggered_button->ispressed(triggered_button, NULL, NULL);
    }
}

static Page_Opr g_main_page_opr = {
    .name = "main",
    .run_func = main_page_func
};

void main_page_register(void)
{
    page_put_linklist(&g_main_page_opr);
}
#endif