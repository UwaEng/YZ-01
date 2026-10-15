#include "my_parser.h"

PARSE_CB global_cb;

int buf2int(char *buf)
{
    uint8_t flgs;
    int res;
    flgs=0;
    if(*buf=='-'){
        FLG_SET(0x01,flgs);
        buf++;
    }
    res=0;
    for(uint8_t _=0;_<10;_++){
        if(!in_range(*buf,'0','9')){
            if(*buf<0x20 || FLG_GET(0x02,flgs))break;
            buf++;
            continue;
        }
        FLG_SET(0x02,flgs);
        res*=10;
        res+=*buf-'0';
        buf++;
    }
    if(FLG_GET(0x01,flgs))res=-res;
    return res;
}

float buf2flt(char *buf)
{
    uint8_t flgs;
    int pint,pdec;
    flgs=0;
    if(*buf=='-'){
        FLG_SET(0x01,flgs);
        buf++;
    }
    pint=0;
    pdec=0;
    for(uint8_t _=0;_<38;_++){
        if(*buf=='.'){
            FLG_SET(0x02,flgs);
            buf++;
            continue;
        }else if(!in_range(*buf,'0','9')){
            if(*buf<0x20 || FLG_GET(0x04,flgs))break;
            buf++;
            continue;
        }
        FLG_SET(0x04,flgs);
        if(FLG_GET(0x02,flgs)){
            pdec*=10;
            pdec+=*buf-'0';
            buf++;
        }else{
            pint*=10;
            pint+=*buf-'0';
            buf++;
        }
    }
    float fint,fdec;
    fdec=pdec;
    fint=pint;
    for(uint8_t _=0;_<38;_++){
        if(fdec<1)break;
        fdec/=10;
    }
    if(FLG_GET(0x01,flgs)){
        pdec=-pdec;
        pint=-pint;
    }
    return fint+fdec;
}

void register_parse_cb(PARSE_CB cb)   //cmd,id,para
{
    if(cb!=NULL)global_cb=cb;
}

const char valid_cmd[]={'P','C','E','F','S'};
const char valid_id[][2]={"mm","mv","ml","mr","sd"};

uint8_t fetch_cmd_ind(char cmd_char)
{
    for(uint8_t _=0;_<sizeof(valid_id);_++)  if(valid_cmd[_]==cmd_char)return _;
    return 0xFF;
}
uint8_t fetch_id_ind(char *id_buf)
{
    for(uint8_t _=0;_<sizeof(valid_id)/2;_++)
        if(memcmp(valid_id[_],id_buf,2)==0) return _;
    return 0xFF;
}

 //0=ok 1=no useable data 2=invalid data
uint8_t parase_buf(char *buf) 
{
    uint8_t _;
    uint8_t cmd_index,id_index;
    //skip invalid datas
    for(_=0;_<64;_++){
        if(is_letter(*buf))break;
        buf++;
    }
    //get cmd
    if(_==64)return 1;
    cmd_index=fetch_cmd_ind(*buf);
    if(cmd_index==0xFF)return 2;
    buf++;
    uint8_t *cur_buf;
    cur_buf=buf;

    uint8_t cmd,id;
    b32_para_t para;
    for(_=0;_<10;_++){
        if(*cur_buf=='\n')return 0;
        cmd=cmd_index;
        id=0xFF;
        para.i32=0;
        switch (cmd_index)
        {
            case CMD_COPY:
                para.pnt=cur_buf;
                break;
            
            case CMD_FETCH:
                id=fetch_id_ind(*cur_buf);
                if(id==0xFF)return 2;
                cur_buf+=2;
                if(*cur_buf==':')cur_buf++;
                break;

            case CMD_SET:
                id=fetch_id_ind(*cur_buf);
                if(id==0xFF)return 2;
                break;


            default:
                return 2;
        }
        global_cb(cmd,id,&para);
        if(cmd_index==CMD_COPY)return 0;
    }
}


