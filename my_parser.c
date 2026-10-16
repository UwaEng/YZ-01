#include "my_parser.h"

PARSE_CB global_cb;
PARSE_FAULT_CB global_fault_cb;

int buf2int(char *buf,uint8_t *bytes_to_skip)
{
    uint8_t flgs;
    char *buf_base;
    int res;
    buf_base=buf;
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
    *bytes_to_skip=buf-buf_base;
    return res;
}

float buf2flt(char *buf,uint8_t *bytes_to_skip)
{
    uint8_t flgs;
    char *buf_base;
    int pint,pdec;
    buf_base=buf;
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
    if(FLG_GET(0x01,flgs)){
        pdec=-pdec;
        pint=-pint;
    }
    float fint,fdec;
    fdec=pdec;
    fint=pint;
    for(uint8_t _=0;_<38;_++){
        if(fdec<1)break;
        fdec/=10;
    }
    *bytes_to_skip=buf-buf_base;
    return fint+fdec;
}

void register_parse_cb(PARSE_CB cb)   //cmd,id,para
{
    if(cb!=NULL)global_cb=cb;
}

void register_fault_cb(PARSE_FAULT_CB cb)   //fault cmd,error code
{
    if(cb!=NULL)global_fault_cb=cb;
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
void parase_buf(char *buf) 
{
    uint8_t _;
    uint8_t cmd_index,id_index,fault_ret_flg;
    fault_ret_flg=0;
    //skip invalid datas
    for(_=0;_<64;_++){
        if(is_letter(*buf))break;
        buf++;
    }
    //get cmd
    if(_==64)CALL_ARG3(global_fault_cb,0xFF,1,&fault_ret_flg);
    cmd_index=fetch_cmd_ind(*buf);
    if(cmd_index==0xFF)CALL_ARG3(global_fault_cb,0xFF,2,&fault_ret_flg);
    if(FLG_GET(FAULT_FLG_RET,fault_ret_flg))return;
    buf++;
    uint8_t *cur_buf;
    cur_buf=buf;

    uint8_t cmd,id;
    b32_para_t para;
    for(_=0;_<10;_++){
        if(*cur_buf=='\n')return;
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
                if(id==0xFF)CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                cur_buf+=2;
                if(*cur_buf==':')cur_buf++;
                if(*cur_buf!='\n')CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                break;

            case CMD_SET:
                id=fetch_id_ind(*cur_buf);
                if(id==0xFF)CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                cur_buf+=2;
                if(*cur_buf==':')cur_buf++;
                uint8_t num_len;
                num_len=0;
                switch (id)
                {
                    case ID_MM:
                        para.i8=buf2int(cur_buf,&num_len);
                        cur_buf+=num_len;
                        break;

                    case ID_MV:
                        para.flt=buf2flt(cur_buf,&num_len);
                        cur_buf+=num_len;
                        break;
                        
                    case ID_ML:
                        para.i8=buf2int(cur_buf,&num_len);
                        cur_buf+=num_len;
                        break;
                        
                    case ID_MR:
                        para.i8=buf2int(cur_buf,&num_len);
                        cur_buf+=num_len;
                        break;
                        
                    case ID_SD:
                        para.flt=buf2flt(cur_buf,&num_len);
                        cur_buf+=num_len;
                        break;
                    
                    default:
                        CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                        break;
                }
                break;


            default:
                CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                break;
        }
        if(FLG_GET(FAULT_FLG_RET,fault_ret_flg))return;
        if(!FLG_GET(FAULT_FLG_SKIP,fault_ret_flg))
            CALL_ARG3(global_cb,cmd,id,&para);
        else FLG_CLR(FAULT_FLG_SKIP,fault_ret_flg);
        if(cmd_index==CMD_COPY)return 0;
    }
}


