#include "my_parser.h"

PARSE_CB global_cb;
PARSE_FAULT_CB global_fault_cb;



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

/*
    val: 要检测的值
    db： 指向包含val所有可能值的数组的指针
    size:val所有可能的值的数量(db大小)

    返回:0=值不包含于db中，1=值包含于db中
*/
uint8_t is_para_in(uint8_t val,uint8_t *db,uint32_t size)
{
    uint8_t *p;
    for(register uint32_t _=0;_<size;_++){
        if(*db++==val)return 1;
    }
    return 0;
}

/*
    cmd_char: 命令的ascii值

    返回:非FF=命令索引，FF=不存在
*/
uint8_t fetch_cmd_ind(char cmd_char)
{
    uint8_t idx;
    for(idx=0;idx<sizeof(valid_cmd);idx++)
        if(valid_cmd[idx]==cmd_char)return idx;
    return 0xFF;
}

/*
    id_buf: 目标的ascii字符串

    返回:非FF=索引，FF=不存在
*/
uint8_t fetch_id_ind(char *id_buf)
{
    uint8_t idx;
    for(idx=0;idx<sizeof(valid_id)/2;idx++)
        if(memcmp(valid_id[idx],id_buf,2)==0) return idx;
    return 0xFF;
}

 //0=ok 1=no useable data 2=invalid cmd,3=invalid id,4=stutctual error

/*
    id_buf: 指向整个数据包的指针

    若解析到合规数据且注册了处理函数，调用register_parse_cb注册的回调global_cb(CMD_t,ID_t,b32_para_t*)。
        其中，
        CMD_t:      命令索引
        ID_t:       目标id索引
        b32_para_t: 32位参数union
    若遇到错误且注册了错误处理函数，调用register_fault_cb注册的回调global_fault_cb(CMD_t,uint8_t,uint8_t*)。
        其中，
        CMD_t:      发生错误的命令索引
        uint8_t:    错误码。其中
                        1=数据包无可用数据
                        2=命令错误
                        3=目标id错误
                        4=数据结构错误
        uint8_t*:   指向标志位集的指针。可用的标志位：
                        FAULT_IGNORE:   忽略当前积累的所有错误标志位
                        FAULT_FLG_RET:  直接退出
                        FAULT_FLG_SKIP: 跳过当前操作继续执行
*/
void parase_buf(char *buf) 
{
    uint8_t _;
    uint8_t *cur_buf;
    uint8_t cmd_index,id_index,fault_ret_flg;
    cur_buf=buf;
    fault_ret_flg=0;
    //跳过无用字符
    for(_=0;_<64;_++){
        if(is_letter(*buf))break;
        buf++;
    }
    if(_==64)CALL_ARG3(global_fault_cb,0xFF,1,&fault_ret_flg);
    //获取命令
    cmd_index=fetch_cmd_ind(*cur_buf);
    if(cmd_index==0xFF)CALL_ARG3(global_fault_cb,0xFF,2,&fault_ret_flg);
    if(FLG_GET(FAULT_FLG_RET,fault_ret_flg))return;
    cur_buf++;

    uint8_t id;
    b32_para_t para;
    for(_=0;_<10;_++){  //最大10连操作
        id=0xFF;
        para.i32=0;
        switch (cmd_index)
        {
            case COPY:
                para.pnt=cur_buf;
                break;
            
            case FETCH:
                FETCH_ID;
                if(*cur_buf!='\n')CALL_ARG3(global_fault_cb,cmd_index,4,&fault_ret_flg);
                break;

            case SET:
                FETCH_ID;
                uint8_t num_len;
                num_len=0;
                
                if(is_para_in(id,(uint8_t*)float_para_ididx,sizeof(float_para_ididx))){ //该id对应的参数是float型
                    char fnum_buf[38];

                    //将存有数字的字符串部分提取到fnum_buf中
                    memset(fnum_buf,0,sizeof(fnum_buf));
                    for(_=0;_<38;_++)
                        if(in_range(cur_buf[_],'0','9') || cur_buf[_]=='.')
                            fnum_buf[_]=cur_buf[_];
                        else break;
                    //解析float
                    para.flt=atof(fnum_buf);
                    //将数据指针移到数字字符串后
                    cur_buf+=_;

                }else{ //该id对应的参数不是float型
                    char num_buf[10];
                    //将存有数字的字符串部分提取到缓冲区中
                    memset(num_buf,0,sizeof(num_buf));
                    for(_=0;_<10;_++)
                        if(in_range(cur_buf[_],'0','9'))
                            num_buf[_]=cur_buf[_];
                        else break;
                    cur_buf+=_;

                    switch (id){
                        case MM:
                            para.i8=atoi(num_buf);
                            break;

                        default:
                            para.i32=atoi(num_buf);
                            break;
                    }
                }
            
            case PING:  //无参数命令
                break;

            case ERROR:
                break;

            default:
                CALL_ARG3(global_fault_cb,cmd_index,2,&fault_ret_flg);
                break;
        }
        //当前指针不指向数据包尾
        if(*cur_buf!='\n'){
            if(*cur_buf==',')cur_buf++; //有下一个参数
            else CALL_ARG3(global_fault_cb,cmd_index,4,&fault_ret_flg); //格式错误
        }

        //根据错误状态退出/调用回调
        if(FLG_GET(FAULT_FLG_RET,fault_ret_flg))return;
        if(!FLG_GET(FAULT_FLG_SKIP,fault_ret_flg))
            CALL_ARG3(global_cb,cmd_index,id,&para);
        else FLG_CLR(FAULT_FLG_SKIP,fault_ret_flg);

        if(cmd_index==COPY)return;  //仅单操作指令
        if(*cur_buf=='\n')return;   //已达包尾
    }
}


