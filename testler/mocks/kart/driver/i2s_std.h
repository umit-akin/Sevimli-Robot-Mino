#pragma once
// Tek I2S birimi taklidi. Okuma, sanal zamani blok kadar ilerletir ve istenen tonu uretir; yazma ses olup olmadigini sayar.
#include "../Arduino.h"
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_TIMEOUT 0x107
struct Channel{bool rx;};
typedef Channel* i2s_chan_handle_t;
typedef int gpio_num_t;
#define I2S_NUM_0 0
#define I2S_ROLE_MASTER 0
#define I2S_GPIO_UNUSED -1
#define I2S_DATA_BIT_WIDTH_32BIT 32
#define I2S_SLOT_MODE_STEREO 2
struct i2s_chan_config_t{int id,role,dma_desc_num,dma_frame_num;bool auto_clear;};
struct i2s_std_config_t{int clk_cfg,slot_cfg;struct{int mclk,bclk,ws,dout,din;}gpio_cfg;};
#define I2S_CHANNEL_DEFAULT_CONFIG(i,r) {i,r,6,240,false}
#define I2S_STD_CLK_DEFAULT_CONFIG(x) (x)
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(a,b) (a)
inline esp_err_t i2s_new_channel(i2s_chan_config_t*,i2s_chan_handle_t* t,i2s_chan_handle_t* r){
  if(board.rx||board.tx){board.out+="HATA: iki I2S kanali\n";return 1;}
  if(t){*t=new Channel{false};board.tx=true;}if(r){*r=new Channel{true};board.rx=true;}return ESP_OK;
}
inline esp_err_t i2s_channel_init_std_mode(i2s_chan_handle_t,i2s_std_config_t*){return ESP_OK;}
inline esp_err_t i2s_channel_enable(i2s_chan_handle_t){return ESP_OK;}
inline esp_err_t i2s_channel_disable(i2s_chan_handle_t){return ESP_OK;}
inline esp_err_t i2s_del_channel(i2s_chan_handle_t c){if(c->rx)board.rx=false;else board.tx=false;delete c;return ESP_OK;}
inline esp_err_t i2s_channel_read(i2s_chan_handle_t,void* d,size_t n,size_t* got,int){
  int32_t* p=static_cast<int32_t*>(d);const int f=int(n/8);const bool on=board.heard>0&&board.now>=board.heardFrom&&board.now<board.heardTo;
  for(int i=0;i<f;i++){
    double v=double(int(esp_random()%60)-30);                 // hafif oda gurultusu
    if(on){board.phase+=6.283185307*board.heard/16000;v+=1500*sin(board.phase)+500*sin(board.phase*2.01);}
    p[i*2]=p[i*2+1]=int32_t(v*64+20000)*256;                  // 24 bit, sabit kaymayla
  }
  board.now+=uint32_t(f/16);*got=n;return ESP_OK;
}
inline esp_err_t i2s_channel_write(i2s_chan_handle_t,const void* d,size_t n,size_t* w,int){
  const int32_t* p=static_cast<const int32_t*>(d);const int f=int(n/8);for(int i=0;i<f;i++)if(abs(p[i*2]>>16)>300)board.loud++;
  board.txFrames+=f;board.now+=uint32_t(f/16);*w=n;return ESP_OK;
}