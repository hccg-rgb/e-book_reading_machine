#include <stddef.h>
#include <string.h>

#include "page_manager.h"

static Page_Opr *g_ppage_opr_first = NULL;
static Page_Opr *g_page_selected = NULL;

void page_register(void)
{
    /* page register func */
    // main_page_register();
    page_threebody_register();
}

void page_put_linklist(Page_Opr *ppage_opr)
{
    ppage_opr->pNext = g_ppage_opr_first;
    g_ppage_opr_first = ppage_opr;
}

Page_Opr *page_select(char *name)
{
    Page_Opr *pTemp = g_ppage_opr_first;

    while (pTemp)
    {
        if (strcmp(name, pTemp->name) == 0)
        {
            g_page_selected = pTemp;

            return pTemp;
        }
        pTemp = pTemp->pNext;
    }

    return NULL;
}

void page_set_para(Page_Parameter *page_parameter)
{
    g_page_selected->page_parameter.fname = page_parameter->fname;
    g_page_selected->page_parameter.start_x = page_parameter->start_x;
    g_page_selected->page_parameter.start_y = page_parameter->start_y;
}
