#pragma once
#include <Arduino.h>
#include <driver/i2s_std.h>
#include "config.h"
#include "dsp.h"
#include "tune.h"
#include "voice_assets.h"

// C3'te tek I2S birimi var: dinleme (RX) ve konusma (TX) sirayla calisir.
class Audio {
  i2s_chan_handle_t channel=nullptr;
  enum Mode{OFF,RX,TX} mode=OFF;
  int32_t frames[Config::BLOCK*2];
  const uint8_t* clip=nullptr;
  uint32_t length=0,pos=0,retryAt=0;
  uint16_t tail=0;
  int volume=35;
  Tune::Synth synth;bool melody=false;
  Dsp::DcBlock dc;
  int32_t span[2]={0,0};              // son bloktaki tepe-tepe, sol/sag yuva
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
    ch.auto_clear=m==TX;  // veri yetismezse eski blok yerine sessizlik gider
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
    if(m==RX)dc.reset();
    return true;
  }
 public:
  bool begin(){return open(RX);}
  bool listening()const{return mode==RX;}
  bool refreshRx(){return open(RX);}
  bool playing()const{return mode==TX;}
  bool speaking()const{return mode==TX&&!melody;}
  void setVolume(int v){volume=constrain(v,0,100);}
  int32_t slotSpan(int slot)const{return span[slot&1];}
  // Mikrofon bir kez acilamazsa eskiden yeniden baslatana kadar sagir kaliyordu.
  void retryRx(uint32_t now){
    if(mode!=OFF||!Config::ENABLE_MIC||(int32_t)(now-retryAt)<0)return;
    retryAt=now+Config::MIC_RETRY_MS;
    if(open(RX))Serial.println("I2S RX yeniden acildi");
  }
  void play(int id){
    if(!Config::ENABLE_AMP||volume==0)return;
    if(id<0||id>=17)return;
    if(!open(TX)){Serial.println("I2S TX hatasi");open(RX);return;}
    clip=voiceClips[id].data;length=voiceClips[id].len;pos=0;tail=0;melody=false;
    if(!clip||!length){clip=nullptr;length=1600;} // kayit yoksa kisa bip
  }
  // Melodi; ms verilirse o sure dolana kadar tekrarlar (dans muzigi).
  void tune(const Tune::Song& s,uint32_t ms=0){
    if(!Config::ENABLE_AMP||volume==0)return;
    if(!open(TX)){Serial.println("I2S TX hatasi");open(RX);return;}
    synth.start(s,ms);melody=true;clip=nullptr;length=pos=0;tail=0;
  }
  void cancel(){if(playing())open(RX);}
  void off(){stop();}                 // kapanis: ne dinler ne calar; refreshRx ile geri acilir
  int read(int16_t* dst){
    if(mode!=RX)return 0;
    size_t got=0;
    esp_err_t e=i2s_channel_read(channel,frames,sizeof(frames),&got,25);
    if(e!=ESP_OK&&e!=ESP_ERR_TIMEOUT)return 0;
    const int n=got/(sizeof(int32_t)*2);
    int32_t lo[2]={INT32_MAX,INT32_MAX},hi[2]={INT32_MIN,INT32_MIN};
    for(int i=0;i<n;i++){
      for(int s=0;s<2;s++){const int32_t v=frames[i*2+s]>>8;lo[s]=min(lo[s],v);hi[s]=max(hi[s],v);}
      // 24 bitin tamami kullanilir; kazanc uygulanmadan once bit atilmaz.
      dst[i]=Dsp::toPcm16(dc.step(frames[i*2+Config::MIC_LEFT]>>8),Config::MIC_GAIN);
    }
    if(n)for(int s=0;s<2;s++)span[s]=hi[s]-lo[s];
    return n;
  }
  // Sik cagir; ses calarken dongu bloklanmaz.
  void tick(){
    if(mode!=TX)return;
    uint32_t next=pos;
    for(int i=0;i<Config::BLOCK;i++){
      int32_t s=0;
      if(melody)s=synth.next()*volume/100;
      else if(next<length){
        if(clip)s=(int32_t(pgm_read_byte(clip+next))-128)*256;
        else { // yumusak baslayip biten bip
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
      Serial.println("I2S TX yazma hatasi; ses durduruldu");open(RX);return;
    }
    pos=next;
    if((melody?synth.done():pos>=length)&&++tail>=8){ // DMA kuyrugunu bosaltacak kadar sessiz blok
      if(!open(RX))Serial.println("I2S RX yeniden acilamadi");
    }
  }
};
