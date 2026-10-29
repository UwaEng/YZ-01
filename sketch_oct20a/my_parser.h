#ifdef __cplusplus
extern "C" {
#endif

#ifndef __DECODE_H_
#define __DECODE_H_
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define in_range(x,dl,ul) ((x>=dl)&&(x<=ul))
#define FLG_GET(flg,var) (var&flg)
#define FLG_SET(flg,var) (var|=flg)
#define FLG_CLR(flg,var) (var&=(~flg))
#define FLG_TOG(flg,var) (var^=flg)
#define is_letter(x) (in_range(x,'a','z')||in_range(x,'A','Z'))
#define CALL_ARG3(func,arg0,arg1,arg2) if(func!=NULL)func(arg0,arg1,arg2)
#define FETCH_ID    do{ \
                    id=fetch_id_ind(cur_buf);   \
                    if(id==0xFF)CALL_ARG3(global_fault_cb,cmd_index,3,&fault_ret_flg);  \
                    cur_buf+=2; \
                    if(*cur_buf==':')cur_buf++;}while(0)

#define FAULT_IGNORE    0
#define FAULT_FLG_RET   0x01
#define FAULT_FLG_SKIP  0x02

typedef enum{
    MM=0,
    MV,
    ML,
    MR,
    SD,

    Pv,
    Iv,
    Dv,
}ID_t;

typedef enum{
    PING=0,
    COPY,
    ERROR,
    FETCH,
    SET,
}CMD_t;

typedef union{
    int32_t i32;
    float flt;
    int8_t i8;
    char* pnt;
}b32_para_t;

extern const uint8_t float_para_ididx[];

typedef void (*PARSE_CB)(CMD_t,ID_t,b32_para_t*);
typedef void (*PARSE_FAULT_CB)(CMD_t,uint8_t,uint8_t*);

uint8_t is_para_in(uint8_t val,uint8_t *db,uint32_t size);

void register_parse_cb(PARSE_CB cb);   //cmd,id,para
void register_fault_cb(PARSE_FAULT_CB cb);   //fault cmd,error code,return flags
void parase_buf(char *buf);

#endif


#ifdef __cplusplus
}
#endif
