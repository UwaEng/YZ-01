#include <stdio.h>
#include <stdint.h>
#include "my_parser.h"


char input_buf[64];
int resi;
float resf;
uint8_t i,j;
float PID_para[3];

const uint8_t PID_para_idx[][2]={5,6,7};
void parase_handler(CMD_t cidx,ID_t iidx,b32_para_t* para)
{
    if(is_para_in(iidx,(uint8_t*)float_para_ididx,5))
        printf("cmd:%d,id:%d,para:%f\r\n",cidx,iidx,para->flt);
    else
        printf("cmd:%d,id:%d,para:%d\r\n",cidx,iidx,para->i8);

    if(is_para_in(iidx,PID_para_idx,3)){
        switch (cidx)
        {
            case FETCH:
                printf("  PID val:%f",PID_para[iidx]);
                break;
            
            case SET:
                PID_para[iidx]=para->flt;
                break;

            default:
                break;
        }
    }
}
void parase_fault_handler(CMD_t fcidx,uint8_t errcode,uint8_t* flgs)
{
    printf("parase fault,cmd:%d,errcode:%d,flg seted to FAULT_FLG_RET.\r\n",fcidx,errcode);
    *flgs|=FAULT_FLG_RET;
}

void add_cap(void)
{
    uint8_t _;
    for(_=0;_<64;_++)
        if(input_buf[_]<0x20)break;
    input_buf[_]='\n';
}

int main(void){
    register_parse_cb(parase_handler);
    register_fault_cb(parase_fault_handler);

    while(1){
        Sleep(10);
        scanf("%s",input_buf);
        add_cap();
        //resi=buf2int(input_buf,&i);
        //resf=buf2flt(input_buf,&j);
        //printf("input:%s,\r\n  decode_integer:%d,decode_len:%d,\r\n  decode_float:%f,decode_f_len:%d\r\n\r\n",input_buf,resi,i,resf,j);
        parase_buf(input_buf);
        memset(input_buf,0,sizeof(input_buf));
        printf("\r\n");
    }
}

