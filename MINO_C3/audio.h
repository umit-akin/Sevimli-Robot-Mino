#pragma once
#include <Arduino.h>
#include <driver/i2s_std.h>
#include "config.h"
#include "voice_assets.h"

class Audio {
  i2s_chan_handle_t channel=nullptr;
  enum Mode{OFF,RX,TX} mode=OFF;
  int32_t frames[Config::BLOCK*2];
  const uint8_t* clip=nullptr;
  uint32_t length=0, pos=0;
  uint16_t tail=0;
  int volume=35;
  bool enabled=false;
  void stop(){
    if(channel){i2s_channel_disable(channel);i2s_del_channel(channel);channel=nullptr;}
    mode=OFF;
    pinMode(Config::AMP,OUTPUT);digitalWrite(Config::AMP,LOW);
  }
  bool open(Mode m){
    stop();
    if((m==RX&&!Config::ENABLE_MIC)||(m==TX&&!Config::ENABLE_AMP))return false;
    i2s_chan_config_t ch=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    ch.dma_desc_num=6; ch.dma_frame_num=Config::BLOCK;
    ch.auto_clear=m==TX;  // An underrun sends silence instead of replaying an old DMA block.
    if(i2s_new_channel(&ch,m==TX?&channel:nullptr,m==RX?&channel:nullptr)!=ESP_OK){channel=nullptr;return false;}
    i2s_std_config_t st={};
    st.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(Config::SAMPLE_RATE);
    st.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO);
    st.gpio_cfg.mclk=I2S_GPIO_UNUSED;
    st.gpio_cfg.bclk=(gpio_num_t)Config::BCLK;
    st.gpio_cfg.ws=(gpio_num_t)Config::WS;
    st.gpio_cfg.din=m==RX?(gpio_num_t)Config::MIC:I2S_GPIO_UNUSED;
    st.gpio_cfg.dout=m==TX?(gpio_num_t)Config::AMP:I2S_GPIO_UNUSED;
    if(i2s_channel_init_std_mode(channel,&st)!=ESP_OK||i2s_channel_enable(channel)!=ESP_OK){stop();return false;}
    mode=m;
    return true;
  }
 public:
  bool begin(){enabled=open(RX);return enabled;}
  bool listening()const{return mode==RX;}
  bool refreshRx(){return open(RX);}
  bool playing()const{return mode==TX;}
  void setVolume(int v){volume=constrain(v,0,100);}
  void play(int id){
    if(!Config::ENABLE_AMP||volume==0)return;
    if(id<0||id>=17)return;
    if(!open(TX)){Serial.println("I2S TX error");open(RX);return;}
    clip=voiceClips[id].data;length=voiceClips[id].len;pos=0;tail=0;
    if(!clip||!length){clip=nullptr;length=1600;} // short non-musical electronic chirp
  }
  void cancel(){if(playing())open(RX);}
  // Call as often as possible; no blocking audio playback.
  int read(int16_t* dst){
    if(mode!=RX)return 0;
    size_t got=0;
    esp_err_t e=i2s_channel_read(channel,frames,sizeof(frames),&got,25);
    if(e!=ESP_OK&&e!=ESP_ERR_TIMEOUT)return 0;
    int n=got/(sizeof(int32_t)*2);
    for(int i=0;i<n;i++){
      int32_t a=(frames[i*2+Config::MIC_LEFT]>>16)*Config::MIC_GAIN;
      dst[i]=(int16_t)constrain(a,-32768,32767);
    }
    return n;
  }
  void tick(){
    if(mode!=TX)return;
    uint32_t next=pos;
    for(int i=0;i<Config::BLOCK;i++){
      int32_t s=0;
      if(next<length){
        if(clip)s=(int32_t(pgm_read_byte(clip+next))-128)*256;
        else { // soft click-free test chirp, not a spoken response
          const int env=min((int)next,min((int)(length-1-next),160));
          s=((next%20)<10?1:-1)*env*24;
        }
        s=s*volume/100;next++;
      }
      frames[i*2]=frames[i*2+1]=s*65536;
    }
    size_t written=0;
    esp_err_t e=i2s_channel_write(channel,frames,sizeof(frames),&written,25);
    if(e!=ESP_OK||written!=sizeof(frames)){
      Serial.println("I2S TX write error; playback stopped");open(RX);return;
    }
    pos=next;
    if(pos>=length&&++tail>=8){ // sufficient zero blocks to flush the DMA queue
      if(!open(RX))Serial.println("I2S RX restart failed");
    }
  }
};
