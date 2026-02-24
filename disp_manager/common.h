#ifndef __COMMON_H__
#define __COMMON_H__

#define WHITE 0xffffff
#define BLACK 0x000000
#define BROWN 0x514438
#define YELLOW 0x00ff00

typedef struct Region_Buff{
    int xleftup;
    int yleftup;
    int x_width;
    int y_width;
}Disp_Region_Buff, *Pdisp_Region_Buff;

#endif /* __COMMON_H__ */
