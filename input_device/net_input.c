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
#include <sys/socket.h>
#include <tslib.h>
#include "input_manager.h"         /* See NOTES */
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/time.h>

#define SERVER_PORT 8888
#define BACKLOG     10

static int g_iSocketServer;

static int netinp_device_init(void)
{
	struct sockaddr_in tSocketServerAddr;
	int iRet;
	
	g_iSocketServer = socket(AF_INET, SOCK_DGRAM, 0);
	if (-1 == g_iSocketServer)
	{
		printf("socket error!\n");
		return -1;
	}

	tSocketServerAddr.sin_family      = AF_INET;
	tSocketServerAddr.sin_port        = htons(SERVER_PORT);  /* host to net, short */
 	tSocketServerAddr.sin_addr.s_addr = INADDR_ANY;
	memset(tSocketServerAddr.sin_zero, 0, 8);
	
	iRet = bind(g_iSocketServer, (const struct sockaddr *)&tSocketServerAddr, sizeof(struct sockaddr));
	if (-1 == iRet)
	{
		printf("bind error!\n");
        printf("bind error! errno=%d, reason: %s\n", errno, strerror(errno));
		return -1;
	}

    return 0;
}

static int netinp_device_exit(void)
{
    close(g_iSocketServer);

    return 0;
}

static int netinp_get_input_event(Input_Event *pinput_event)
{
	struct sockaddr_in tSocketClientAddr;
    char aRecvBuf[1000];
	int iRecvLen;

    socklen_t iAddrLen = sizeof(struct sockaddr);
    iRecvLen = recvfrom(g_iSocketServer, aRecvBuf, 999, 0, (struct sockaddr *)&tSocketClientAddr, &iAddrLen);
    if (iRecvLen > 0)
    {
        aRecvBuf[iRecvLen] = '\0';
        //printf("Get Msg From %s : %s\n", inet_ntoa(tSocketClientAddr.sin_addr), pinput_event->in_string);

        pinput_event->in_type = INTERNET;
        gettimeofday(&pinput_event->tv, NULL);
        strncpy(pinput_event->in_string, aRecvBuf, 1000);
        pinput_event->in_string[999] = '\0';

        return 0;
    }
    else
    {
        return -1;
    }
}

static Input_Opr g_net_inp_opr = {
    .name = "net_input",
    .device_init = netinp_device_init,
    .device_exit = netinp_device_exit,
    .get_input_event = netinp_get_input_event
};

void netinp_register(void)
{
    input_dev_linklist(&g_net_inp_opr);
} 
