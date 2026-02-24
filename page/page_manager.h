#ifndef __PAGE_MANAGER_H__
#define __PAGE_MANAGER_H__

#define LINE_GAP 10

#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>

typedef struct Page_Parameter{
    uint32_t start_x;
    uint32_t start_y;
    char *fname;
} Page_Parameter;

typedef struct Page_Elcbook_Addr{
    off_t start_pos;
    off_t end_pos;
    uint32_t page_index;
    struct Page_Elcbook_Addr *pNext;
    struct Page_Elcbook_Addr *pLast;
} Page_Elcbook_Addr;

typedef struct Page_Elcbook{
    unsigned char *content_base;
    struct Page_Elcbook *pNext;
    struct Page_Elcbook *pLast;
} Page_Elcbook;

typedef struct Page_Opr{
    char *name;
    Page_Parameter page_parameter;
    int (*run_func)(void *parameter);
    struct Page_Opr *pNext;
} Page_Opr;

void main_page_register(void);
void page_threebody_register(void);

void page_register(void);
void page_put_linklist(Page_Opr *ppage_opr);
Page_Opr *page_select(char *name);
void page_set_para(Page_Parameter *page_parameter);

#endif /* __PAGE_MANAGER_H__ */
