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
    if(FLG_GET(0x01,flgs))pint=-pint;
    float fint,fdec;
    fdec=pdec;
    fint=pint;
    for(uint8_t _=0;_<38;_++){
        if(fdec<1)break;
        fdec/=10;
    }
    *bytes_to_skip=buf-buf_base;
    if(FLG_GET(0x01,flgs))fdec=-fdec;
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
const char valid_id[][2]={"mm","mv","ml","mr","sd","Pv","Iv","Dv"};
const uint8_t float_para_ididx[]={1,4,5,6,7};

uint8_t is_para_in(uint8_t val,uint8_t *db,uint32_t size)
{
    uint8_t *p;
    for(register uint32_t _=0;_<size;_++){
        if(*db++==val)return 1;
    }
    return 0;
}

uint8_t fetch_cmd_ind(char cmd_char)
{
    uint8_t idx;
    for(idx=0;idx<sizeof(valid_cmd);idx++)
        if(valid_cmd[idx]==cmd_char)return idx;
    return 0xFF;
}
uint8_t fetch_id_ind(char *id_buf)
{
    uint8_t idx;
    for(idx=0;idx<sizeof(valid_id)/2;idx++)
        if(memcmp(valid_id[idx],id_buf,2)==0) return idx;
    return 0xFF;
}

 //0=ok 1=no useable data 2=invalid cmd,3=invalid id,4=stutctual error
void parase_buf(char *buf) 
{
    uint8_t _;
    uint8_t *cur_buf;
    uint8_t cmd_index,id_index,fault_ret_flg;
    cur_buf=buf;
    fault_ret_flg=0;
    //skip invalid datas
    for(_=0;_<64;_++){
        if(is_letter(*buf))break;
        buf++;
    }
    //get cmd
    if(_==64)CALL_ARG3(global_fault_cb,0xFF,1,&fault_ret_flg);
    cmd_index=fetch_cmd_ind(*cur_buf);
    if(cmd_index==0xFF)CALL_ARG3(global_fault_cb,0xFF,2,&fault_ret_flg);
    if(FLG_GET(FAULT_FLG_RET,fault_ret_flg))return;
    cur_buf++;

    uint8_t id;
    b32_para_t para;
    for(_=0;_<10;_++){
        id=0xFF;
        para.i32=0;
        switch (cmd_index)
        {
            case COPY:
                para.pnt=cur_buf;
                break;
            
            case FETCH:
                id=fetch_id_ind(cur_buf);
                if(id==0xFF)CALL_ARG3(global_fault_cb,cmd_index,3,&fault_ret_flg);
                cur_buf+=2;
                if(*cur_buf==':')cur_buf++;
                if(*cur_buf!='\n')CALL_ARG3(global_fault_cb,cmd_index,4,&fault_ret_flg);
                break;

            case SET:
                id=fetch_id_ind(cur_buf);
                if(id==0xFF)CALL_ARG3(global_fault_cb,cmd_index,3,&fault_ret_flg);
                cur_buf+=2;
                if(*cur_buf==':')cur_buf++;
                uint8_t num_len;
                num_len=0;
                
                if(is_para_in(id,(uint8_t*)float_para_ididx,sizeof(float_para_ididx))){
                    para.flt=buf2flt(cur_buf,&num_len);
                    cur_buf+=num_len;
                }else{
                    switch (id){
                        case MM:
                            para.i8=buf2int(cur_buf,&num_len);
                            cur_buf+=num_len;
                            break;

                        default:
                            para.i32=buf2int(cur_buf,&num_len);
                            cur_buf+=num_len;
                            break;
                    }
                }
                //switch (id)
                //{
                //    case MM:
                //        para.i8=buf2int(cur_buf,&num_len);
                //        cur_buf+=num_len;
                //        break;
                //
                //    case MV:
                //        para.flt=buf2flt(cur_buf,&num_len);
                //        cur_buf+=num_len;
                //        break;
                //        
                //    case ML:
                //        para.i32=buf2int(cur_buf,&num_len);
                //        cur_buf+=num_len;
                //        break;
                //        
                //    case MR:
                //        para.i32=buf2int(cur_buf,&num_len);
                //        cur_buf+=num_len;
                //        break;
                //        
                //    case SD:
                //        para.flt=buf2flt(cur_buf,&num_len);
                //        cur_buf+=num_len;
                //        break;
                //    
                //    default:
                //        CALL_ARG3(global_fault_cb,cmd_index,3,&fault_ret_flg);
                //        break;
                //}
                //break;
            
            case PING:
                break;

            case ERROR:
                break;

            default:
                CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                break;
        }
        if(*cur_buf!='\n'){
            if(*cur_buf==',')cur_buf++;
            else CALL_ARG3(global_fault_cb,cmd_index,4,&fault_ret_flg);
        }
        if(FLG_GET(FAULT_FLG_RET,fault_ret_flg))return;
        if(!FLG_GET(FAULT_FLG_SKIP,fault_ret_flg))
            CALL_ARG3(global_cb,cmd_index,id,&para);
        else FLG_CLR(FAULT_FLG_SKIP,fault_ret_flg);
        if(cmd_index==COPY)return;
        if(*cur_buf=='\n')return;
    }
}


