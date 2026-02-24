#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <getopt.h>

#include <linux/input.h>

#include <sys/ioctl.h>

#include <tslib.h>
#include "input_manager.h"

static struct tsdev *g_tchscr = NULL;

static int tchscr_device_init(void)
{
    g_tchscr = ts_setup(NULL, 0);
	if (!g_tchscr)
	{
		printf("ts_setup err\n");
		return -1;
	}

    return 0;
}

static int tchscr_device_exit(void)
{
    ts_close(g_tchscr);

    return 0;
}

static int tchscr_get_input_event(Input_Event *pinput_event)
{
    struct ts_sample samp;
    int ret;
    ret = ts_read(g_tchscr, &samp, 1);

    if (ret != 1)
    {
        return -1;
    }

    pinput_event->in_type     = TOUCH_SCREEN;
    pinput_event->in_x        = samp.x;
    pinput_event->in_y        = samp.y;
    pinput_event->in_pressure = samp.pressure;
    pinput_event->tv          = samp.tv;

    return 0;
}

static Input_Opr g_tchscr_opr = {
    .name = "touchscreen",
    .device_init = tchscr_device_init,
    .device_exit = tchscr_device_exit,
    .get_input_event = tchscr_get_input_event
};

void tchscr_register(void)
{
    input_dev_linklist(&g_tchscr_opr);
} 
