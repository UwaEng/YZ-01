#include <stdio.h>
#include <stdint.h>
#include "my_parser.h"


char input_buf[32];
int resi;
float resf;
uint8_t i,j;

int main(void){
    while(1){
        Sleep(10);
        scanf("%s",input_buf);
        resi=buf2int(input_buf,&i);
        resf=buf2flt(input_buf,&j);
        printf("input:%s,\r\n  decode_integer:%d,decode_len:%d,\r\n  decode_float:%f,decode_f_len:%d\r\n\r\n",input_buf,resi,i,resf,j);
    }
}

