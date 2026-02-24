#ifndef __INPUT_MANAGER_H
#define __INPUT_MANAGER_H

#include <sys/time.h>

enum IN_TYPE{
    TOUCH_SCREEN,
    INTERNET
};

typedef struct Input_Event{
    int in_type;
    int in_x;
    int in_y;
    int in_pressure;
    char in_string[1024];
    struct timeval tv;
}Input_Event;

typedef struct Input_Opr{
    char *name;
    int (*device_init)(void);
    int (*device_exit)(void);
    int (*get_input_event)(Input_Event *pinput_event);
    struct Input_Opr *pNext;
}Input_Opr;

void tchscr_register(void);
void netinp_register(void);

void input_dev_register(void);
int input_dev_linklist(Input_Opr *pinput_opr);
int input_init_dev(void);
void *input_rev_thread_event(void *pinput_opr);
int input_get_event(Input_Event *input_event);

#endif /* __INPUT_MANAGER_H */
