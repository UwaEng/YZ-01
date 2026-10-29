#include <Arduino.h>
#include <avr/io.h>
#include <avr/cpufunc.h>
#include "my_parser.h"

#define FLG_RX_COMPLETE 0x01

#define PID_Kp_ind 0
#define PID_Ki_ind 1
#define PID_Kd_ind 2

const uint8_t pid_para_id[]={5,6,7};

uint8_t input_cmd_buf[64];
uint8_t cmd_buf_pos;
uint8_t flag;

float PID_para[3];


//id:1=no useable data 2=invalid cmd,3=invalid id,4=stutctual error,5=buf overflow
void cmd_fault_hdlr(CMD_t cmd,uint8_t id,uint8_t *flag)
{
  if(id==0)return;
  Serial.print("F\r\n");
  *flag=FAULT_FLG_RET;
}
void cmd_hdlr(CMD_t cmd,ID_t did,b32_para_t* para)
{
  Serial.print("P\r\n");
  if((cmd==SET)&&in_range(did,5,7))PID_para[did-5]=para->flt;
}


void setup() {
  cmd_buf_pos=0;
  register_parse_cb(cmd_hdlr);
  register_fault_cb(cmd_fault_hdlr);
  memset(input_cmd_buf,0,sizeof(input_cmd_buf));
  Serial.begin(9600);
  Serial.print("OK. text cmd now.\r\n");
  PID_para[0]=0;
  PID_para[1]=0;
  PID_para[2]=0;
}

void loop() {
  if(FLG_GET(FLG_RX_COMPLETE,flag)){
    Serial.print("Rx finish\r\n");
    parase_buf(input_cmd_buf);
    FLG_CLR(FLG_RX_COMPLETE,flag);
  }
}

void serialEvent(){
  if(Serial.available()){
    
    // new transmition
    if(cmd_buf_pos==0){
      memset(input_cmd_buf,0,sizeof(input_cmd_buf));
      FLG_CLR(FLG_RX_COMPLETE,flag);
    }

    //fill buffer
    while(Serial.available()){
      if(cmd_buf_pos<64){
        input_cmd_buf[cmd_buf_pos]=Serial.read();

        //transmition finish
        if(input_cmd_buf[cmd_buf_pos]=='\n'){
          FLG_SET(FLG_RX_COMPLETE,flag);
          cmd_buf_pos=0;

          //clear serial buffer
          while(Serial.available())Serial.read();
          break;
        }
        cmd_buf_pos++;
      
      //cmd too long
      }else{
        cmd_fault_hdlr(0,5,(uint8_t*)0);
        FLG_CLR(FLG_RX_COMPLETE,flag);
        memset(input_cmd_buf,0,sizeof(input_cmd_buf));
      }
    }
  }
}

