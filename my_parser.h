#ifndef __DECODE_H_
#define __DECODE_H_
#include <stdint.h>
#include <string.h>

#define in_range(x,dl,ul) ((x>=dl)&&(x<=ul))
#define FLG_GET(flg,var) (var&flg)
#define FLG_SET(flg,var) (var|=flg)
#define FLG_CLR(flg,var) (var&=(~flg))
#define FLG_TOG(flg,var) (var^=flg)
#define is_letter(x) (in_range(x,'a','z')&&in_range(x,'A','Z'))

#define CMD_PING 0
#define CMD_COPY 1
#define CMD_ERROR 2
#define CMD_FETCH 3
#define CMD_SET 4

#define ID_MM 0
#define ID_MV 1
#define ID_ML 2
#define ID_MR 3
#define ID_SD 4

typedef union{
    int32_t i32;
    float flt;
    int8_t i8;
    char* pnt;
}b32_para_t;

typedef void (*PARSE_CB)(uint8_t,uint8_t,b32_para_t*);
int buf2int(char *buf);
float buf2flt(char *buf);

#endif
