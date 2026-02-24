#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>

#include "common.h"
#include "page_manager.h"
#include "unencode_manager.h"
#include "font_manager.h"
#include "disp_manager.h"
#include "input_manager.h"

#define LEFT_X_MIN  0
#define LEFT_X_MAX  300
#define RIGHT_X_MIN 724
#define RIGHT_X_MAX 1024

static Page_Opr g_page_threebody_opr;
static Font_Bitmap g_font_bitmap;
static Disp_Region_Buff g_font_region;
static Page_Elcbook_Addr *page_addr_head = NULL;
static Page_Elcbook_Addr *page_addr_tail = NULL;
static pthread_mutex_t list_mutex = PTHREAD_MUTEX_INITIALIZER;   // 保护链表的互斥锁
static pthread_cond_t list_cond = PTHREAD_COND_INITIALIZER;      // 用于休眠/唤醒的条件变量
static uint8_t g_thread_should_exit = 0;
static Disp_Buff *g_disp_buff = NULL;
static uint32_t g_screen_size;
static uint8_t g_exit_flag = 0;
static pthread_t show_page_tid;

static void put_file_addr_linklist(Page_Elcbook_Addr *page)
{
    pthread_mutex_lock(&list_mutex);
    page->pNext = NULL;
    page->pLast = page_addr_tail;
    page_addr_tail = page;
    if (page->pLast)
    {
        page->pLast->pNext = page;
    }
    if (page->pLast == NULL)
    {
        page_addr_head = page;
    }
    printf("page %d\n", page->page_index);
    printf("page start pos %ld\n", page->start_pos);
    printf("page end pos %ld\n", page->end_pos);
    // 唤醒等待条件变量的子线程
    pthread_cond_signal(&list_cond);
    pthread_mutex_unlock(&list_mutex);
}

Page_Elcbook *page_addr_to_real(FILE *fp, Page_Elcbook_Addr *p_addr)
{
    int32_t ch;
    off_t start_pos = p_addr->start_pos;
    off_t end_pos   = p_addr->end_pos;

    Font_Bitmap font_bitmap;
    Disp_Region_Buff font_region;
    uint8_t sizeof_character = 0;
    uint32_t y_width_max = 0;
    uint32_t dwcode;
    uint32_t start_x = g_page_threebody_opr.page_parameter.start_x;
    uint32_t start_y = g_page_threebody_opr.page_parameter.start_y;
    uint32_t line_y = start_y;
    uint32_t x_max = g_disp_buff->xres - start_x;
    uint32_t y_max = g_disp_buff->yres - start_y;

    disp_clean(g_disp_buff, WHITE);

    font_set_start_point(&font_bitmap, start_x, start_y);

    printf("target_start_ps = %ld\n", start_pos);
    printf("target_end_ps = %ld\n", end_pos);

    if (fseek(fp, start_pos, SEEK_SET))
    {
        printf("跳转到 %ld 失败\n", start_pos);
    }
    printf("current start pos = %ld\n", ftell(fp));
    while (((ch =fgetc(fp)) != EOF) && (ftell(fp) <= end_pos))
    {
        switch (ch)
        {
            case '\n':
                line_y += y_width_max + LINE_GAP;
                y_width_max = 0;
                pthread_mutex_lock(&list_mutex);
                font_set_start_point(&font_bitmap, start_x, line_y);
                pthread_mutex_unlock(&list_mutex);
                break;

            default:
                dwcode = unencode_get_code(fp, ch, &sizeof_character);
                pthread_mutex_lock(&list_mutex);
                font_get_bitmap(dwcode, &font_bitmap);
                font_compute_string_region(&dwcode, &font_region);
                pthread_mutex_unlock(&list_mutex);
                y_width_max = font_region.y_width > y_width_max? font_region.y_width : y_width_max;

                /* judge if change line or page */
                if ((font_bitmap.next_origin_x < x_max) && (line_y < y_max))
                {
                    pthread_mutex_lock(&list_mutex);
                    font_draw_bitmap(&font_bitmap, g_disp_buff, BLACK);
                    font_set_start_point(&font_bitmap, font_bitmap.next_origin_x, line_y);
                    pthread_mutex_unlock(&list_mutex);
                }
                /* 换行 */
                else if ((font_bitmap.next_origin_x >= x_max) && (line_y + y_width_max + LINE_GAP < y_max))
                {
                    line_y += y_width_max + LINE_GAP;
                    y_width_max = 0;

                    pthread_mutex_lock(&list_mutex);
                    font_set_start_point(&font_bitmap, start_x, line_y);
                    font_get_bitmap(dwcode, &font_bitmap);
                    font_draw_bitmap(&font_bitmap, g_disp_buff, BLACK);
                    font_set_start_point(&font_bitmap, font_bitmap.next_origin_x, line_y);
                    pthread_mutex_unlock(&list_mutex);
                }
                break;
        }
    }
    printf("current stop pos = %ld\n", ftell(fp));
    printf("finish one page\n");

    return NULL;
}

void page_ts_handle(FILE *FILE_stream, Input_Event *input_event, Page_Elcbook_Addr **page)
{
    uint32_t x = input_event->in_x;
    uint32_t y = input_event->in_y;
    
    if (*page)
    {
        if (input_event->in_pressure == 0)
        {
            /* 点击了左边 */
            if ((x > LEFT_X_MIN) && (x < LEFT_X_MAX))
            {
                if ((*page)->pLast == NULL) 
                {
                    printf("已到达第一面\n");
                }
                else
                {
                    (*page) = (*page)->pLast;
                    page_addr_to_real(FILE_stream, *page);
                    printf("page %d\n", (*page)->page_index);
                }
            }
            /* 点击了右边 */
            else if ((x > RIGHT_X_MIN) && (x < RIGHT_X_MAX))
            {
                if ((*page)->pNext == NULL) 
                {
                    g_thread_should_exit ? printf("已到达整本书最后一面\n") : printf("已到达当前最后一面\n");
                }
                else
                {
                    (*page) = (*page)->pNext;
                    page_addr_to_real(FILE_stream, *page);
                    printf("page %d\n", (*page)->page_index);
                }
            }
        }
    }
}

void page_net_handle(FILE *FILE_stream, Input_Event *input_event, Page_Elcbook_Addr **pdisp_buff)
{

}

/*
 * 开始显示第一面，并等待触摸事件
 * para: 子线程的FILE *
 */
void *page_threebody_start_show_page(void* arg)
{
    FILE *fp_arr_to_real = (FILE *)arg;
    Input_Event input_event;
    printf("start\n");
    pthread_mutex_lock(&list_mutex);
    Page_Elcbook_Addr *p_addr_Temp = page_addr_head;
    if (p_addr_Temp == NULL)
    {
        printf("asleep\n");
        pthread_cond_wait(&list_cond, &list_mutex);
        p_addr_Temp = page_addr_head;
        
        printf("page %d\n", p_addr_Temp->page_index);
    }
    pthread_mutex_unlock(&list_mutex);
    page_addr_to_real(fp_arr_to_real, p_addr_Temp);
    while (g_exit_flag == 0)
    {
        input_get_event(&input_event);
        if (input_event.in_type == TOUCH_SCREEN)
        {
            page_ts_handle(fp_arr_to_real, &input_event, &p_addr_Temp);
        }
        else if (input_event.in_type == INTERNET)
        {
            page_net_handle(fp_arr_to_real, &input_event, &p_addr_Temp);
        }
    }

    return NULL;
}

void sigint_handler(int signum) {
    g_exit_flag = 1;
    write(STDOUT_FILENO, "\n接收到SIGINT，准备退出\n", 24); // 用write替代printf，更安全

    int ret = pthread_cancel(show_page_tid);
    if (ret != 0) {
        write(STDOUT_FILENO, "子线程杀死失败！\n", 18);
        exit(EXIT_FAILURE);
    }
    write(STDOUT_FILENO, "子线程已被强制杀死\n", 20);
}

/*
 * parameter: need Disp_Buff *type para
 */
int page_threebody_func(void *parameter)
{
    uint8_t sizeof_character = 0;
    int32_t line = 0;
    int32_t c;
    uint32_t y_width_max = 0;
    uint32_t dwcode;
    FILE *fp_main = fopen(g_page_threebody_opr.page_parameter.fname, "rb");
    FILE *fp_addr_to_real = fopen(g_page_threebody_opr.page_parameter.fname, "rb");
    uint32_t start_x = g_page_threebody_opr.page_parameter.start_x;
    uint32_t start_y = g_page_threebody_opr.page_parameter.start_y;
    uint32_t line_y = start_y;
    g_disp_buff = (Disp_Buff *)parameter;
    uint32_t x_max = g_disp_buff->xres - start_x;
    uint32_t y_max = g_disp_buff->yres - start_y;
    g_screen_size = g_disp_buff->xres * g_disp_buff->yres * g_disp_buff->bpp / 8;
    printf("xres = %d, yres = %d\n", g_disp_buff->xres, g_disp_buff->yres);
    // 创建子线程, 接收触摸信息
    int ret;
    uint8_t finish_page_flag = 1;
    Page_Elcbook_Addr *page_addr = NULL;
    uint32_t page_index = 0;

    /* 设置信号处理属性 */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler; // 设置处理函数
    sigemptyset(&sa.sa_mask);       // 信号处理期间不屏蔽其他信号
    sa.sa_flags = 0;

    /* 注册退出函数 */
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction failed");
        exit(EXIT_FAILURE);
    }

    // 创建线程：参数依次是 线程ID、线程属性（NULL=默认）、线程函数、传给线程的参数（NULL=无）
    #if 1
    ret = pthread_create(&show_page_tid, NULL, page_threebody_start_show_page, fp_addr_to_real);
    if (ret != 0) {
        printf("创建子线程失败！错误码：%d\n", ret);
        return -1;
    }
    printf("主线程、子线程创建成功，线程ID = %lu\n", (unsigned long)show_page_tid);
    #endif

    # if 1
    pthread_mutex_lock(&list_mutex);
    font_set_start_point(&g_font_bitmap, start_x, start_y);
    pthread_mutex_unlock(&list_mutex);

    printf("start reading from %ld\n", ftell(fp_main));
    while (((c = fgetc(fp_main)) != EOF) && (g_exit_flag == 0))
    {
        if (finish_page_flag)
        {
            page_addr = (Page_Elcbook_Addr *)malloc(sizeof(Page_Elcbook_Addr));
            page_addr->start_pos = ftell(fp_main) - 1 - sizeof_character;
            finish_page_flag = 0;
        }
        #if 1
        switch (c)
        {
            case '\n':
                line++;
                line_y += y_width_max + LINE_GAP;
                y_width_max = 0;

                pthread_mutex_lock(&list_mutex);
                font_set_start_point(&g_font_bitmap, start_x, line_y);
                pthread_mutex_unlock(&list_mutex);

                break;
            #if 1
            default:
                dwcode = unencode_get_code(fp_main, c, &sizeof_character);

                pthread_mutex_lock(&list_mutex);
                font_get_bitmap(dwcode, &g_font_bitmap);
                font_compute_string_region(&dwcode, &g_font_region);
                pthread_mutex_unlock(&list_mutex);

                y_width_max = g_font_region.y_width > y_width_max? g_font_region.y_width : y_width_max;

                #if 1
                /* judge if change line or page */
                if ((g_font_bitmap.next_origin_x < x_max) && (line_y < y_max))
                {
                    pthread_mutex_lock(&list_mutex);
                    font_set_start_point(&g_font_bitmap, g_font_bitmap.next_origin_x, line_y);
                    pthread_mutex_unlock(&list_mutex);
                }
                /* 换行 */
                else if ((g_font_bitmap.next_origin_x >= x_max) && (line_y + y_width_max + LINE_GAP < y_max))
                {
                    line_y += y_width_max + LINE_GAP;
                    y_width_max = 0;
                    pthread_mutex_lock(&list_mutex);
                    font_set_start_point(&g_font_bitmap, start_x, line_y);
                    font_get_bitmap(dwcode, &g_font_bitmap);
                    font_set_start_point(&g_font_bitmap, g_font_bitmap.next_origin_x, line_y);
                    pthread_mutex_unlock(&list_mutex);
                }
                /* 完成一面 */
                else if (line_y + y_width_max + LINE_GAP >= y_max)
                {
                    /* 将当前页面存入链表 */
                    page_index++;
                    finish_page_flag = 1;
                    page_addr->end_pos = ftell(fp_main) - sizeof_character;
                    page_addr->page_index = page_index;
                    put_file_addr_linklist(page_addr);
                    line_y = start_y;

                    /* 下一面的第一个字符 */
                    pthread_mutex_lock(&list_mutex);
                    font_set_start_point(&g_font_bitmap, start_x, line_y);
                    font_get_bitmap(dwcode, &g_font_bitmap);
                    font_set_start_point(&g_font_bitmap, g_font_bitmap.next_origin_x, line_y);
                    pthread_mutex_unlock(&list_mutex);
                }
                #endif
                break;
            #endif
        }
        #endif
    }
    /* 存入最后一面 */
    page_addr->end_pos = ftell(fp_main);
    put_file_addr_linklist(page_addr);

    #endif
    pthread_join(show_page_tid, NULL);

    Page_Elcbook_Addr *pcurrent = page_addr_head;
    Page_Elcbook_Addr *pTemp = NULL;
    while (pcurrent)
    {
        pTemp = pcurrent->pNext;
        printf("free page %d\n", pcurrent->page_index);
        free(pcurrent);
        pcurrent = NULL;
        pcurrent = pTemp;
    }

    return 0;
}

static Page_Opr g_page_threebody_opr = {
    .name = "threebody",
    .run_func = page_threebody_func
};

void page_threebody_register(void)
{
    page_put_linklist(&g_page_threebody_opr);
}