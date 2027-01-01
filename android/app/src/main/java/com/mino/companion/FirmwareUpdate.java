package com.mino.companion;
import android.app.*;
import android.os.*;
import android.view.WindowManager;
import java.io.*;
import java.net.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.*;
final class FirmwareUpdate {
    interface Listener{void event(String state,int progress,String message,FirmwarePolicy.Status info);}
    private final Activity a;private final BleLink ble;private final Listener out;private final Handler main=new Handler(Looper.getMainLooper());
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    // The final OTA command is irreversible; record its target durably before sending it.
    private android.content.SharedPreferences verification(){return a.getSharedPreferences("mino-ota-verification",Activity.MODE_PRIVATE);}
    int pendingVersion(){return verification().getInt("version",0);}
    String pendingRobot(){return verification().getString("robot","");}
    String pendingProfile(){return verification().getString("profile","");}
    private boolean recordPending(){return verification().edit().putInt("version",image.version).putString("robot",offeredRobot).putString("profile",targetProfile).commit();}
    boolean dismissVerification(){return !busy&&verification().edit().clear().commit();}
    boolean completeVerification(){return !busy&&robot!=null&&robot.version==pendingVersion()&&robot.phase.equals("I")&&robot.error.equals("-")&&robot.profile.equals(pendingProfile())&&ble.pairedId().equals(pendingRobot())&&dismissVerification();}
    private volatile boolean closed;private volatile int epoch;private boolean busy,flashing,awaitingApproval,decisionSent,installNotified,awaitingCommit,checking;private String offeredRobot="",targetProfile="";private FirmwarePolicy.Status robot;private FirmwarePolicy.Image image;
    FirmwareUpdate(Activity a,BleLink ble,Listener out){this.a=a;this.ble=ble;this.out=out;}
    boolean busy(){return busy;} boolean flashing(){return flashing;}
    void check(){
        if(busy||checking)return;checking=true;
        ble.otaRead((ok,s)->{checking=false;if(closed)return;try{if(!ok)throw new IOException("Robot OTA bilgisi alınamadı: şifreli Bluetooth ve ilk USB OTA kurulumu gerekli.");robot=FirmwarePolicy.status(s);out.event("info",-1,"",robot);}catch(Exception e){robot=null;out.event("unsupported",-1,e.getMessage(),null);}});
    }
    void offer(String link,long size,String digest){
        if(busy||checking||robot==null||pendingVersion()>0)return;
        final URL u;final FirmwarePolicy.Status target=robot;final String identity=ble.pairedId();try{u=FirmwarePolicy.first(link,target,size,digest);}catch(Exception e){out.event("error",-1,e.getMessage(),null);return;}
        new AlertDialog.Builder(a).setTitle("Robot güncellemesi").setMessage("GitHub'dan uyumlu robot güncellemesini indirip doğrulayalım mı? Henüz robota yüklenmeyecek.").setNegativeButton("Vazgeç",null).setPositiveButton("İndir",(d,w)->download(u,size,digest,target,identity)).show();
    }
    private void download(URL u,long size,String digest,FirmwarePolicy.Status target,String identity){
        if(busy||closed||!identity.equals(ble.pairedId()))return;busy=true;offeredRobot=identity;int e=++epoch;out.event("download",0,"Robot güncellemesi indiriliyor…",null);
        worker.execute(()->{try{
            ByteArrayOutputStream buf=new ByteArrayOutputStream((int)size);HttpURLConnection c=null;
            try{URL url=u;long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(180);
                for(int i=0;;i++){if(closed||e!=epoch||System.nanoTime()>deadline)throw new IOException("İndirme iptal edildi.");
                    c=(HttpURLConnection)url.openConnection();c.setInstanceFollowRedirects(false);c.setConnectTimeout(12000);c.setReadTimeout(15000);c.setUseCaches(false);c.setRequestProperty("User-Agent","Mino-OTA");int status=c.getResponseCode();
                    if(Arrays.asList(301,302,303,307,308).contains(status)){if(i>=5)throw new IOException("Yönlendirme sınırı.");url=FirmwarePolicy.redirect(url,c.getHeaderField("Location"));c.disconnect();c=null;continue;}if(status!=200)throw new IOException("GitHub HTTP "+status);break;}
                try(InputStream in=c.getInputStream()){byte[] b=new byte[16384];int n,last=-1;while((n=in.read(b))!=-1){if(closed||e!=epoch||System.nanoTime()>deadline||buf.size()+n>size)throw new IOException("Boyut veya süre sınırı.");buf.write(b,0,n);int p=(int)(buf.size()*100/size);if(p>=last+5){last=p;post(e,"download",p,"İndiriliyor");}}}
            }finally{if(c!=null)c.disconnect();}
            byte[] bytes=buf.toByteArray();if(bytes.length!=size)throw new IOException("Eksik dosya.");StringBuilder h=new StringBuilder("sha256:");for(byte x:MessageDigest.getInstance("SHA-256").digest(bytes))h.append(String.format(Locale.ROOT,"%02x",x&255));if(!digest.equals(h.toString()))throw new IOException("GitHub SHA-256 uyuşmuyor.");
            String tag=u.getPath().split("/")[5];FirmwarePolicy.Image parsed=FirmwarePolicy.parse(bytes,target,FirmwarePolicy.code(tag));
            main.post(()->{if(e!=epoch||closed)return;image=parsed;busy=false;out.event("ready",100,"Dosyanın SHA-256 değeri ve donanım uyumu denetlendi. İmzayı robot doğrulayacak. Kurulum için ayrıca onay ver.",null);});
        }catch(Exception x){main.post(()->{if(e==epoch&&!closed)fail(x.getMessage());});}});
    }
    private void post(int e,String s,int p,String m){main.post(()->{if(e==epoch&&!closed)out.event(s,p,m,null);});}
    void install(){
        if(busy||image==null||!ble.otaAvailable()){out.event("error",-1,"Güncellemeyi yeniden indir ve robota Bluetooth ile bağlan.",null);return;}
        new AlertDialog.Builder(a).setTitle("Robot yazılımını kur").setMessage("Robotu güvenli şekilde güçte tut. Güncelleme sırasında başı hareket ettirme. Robot ve uygulama Güncelleme Yükle diye soracak. Robotun başına 3 saniye içinde iki kez dokunabilir veya uygulamadaki EVET seçeneğini kullanabilirsin.").setNegativeButton("Vazgeç",null).setPositiveButton("Kur",(d,w)->start()).show();
    }
    private void start(){
        if(busy||image==null)return;if(pendingVersion()>0){out.event("error",-1,"Önce son robot kurulumunun sonucunu doğrula veya doğrulama kaydını kapat.",null);return;}if(!offeredRobot.equals(ble.pairedId())){fail("Eşleştirilen robot değişti. Dosyayı yeniden indir.");return;}
        busy=flashing=true;decisionSent=installNotified=awaitingCommit=false;out.event("preparing",0,"Güvenli bağlantı ve robot hazırlanıyor…",null);int e=++epoch;a.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        ble.otaRead((ok,s)->{if(!active(e))return;try{if(!ok)throw new IOException("Bluetooth kesildi.");FirmwarePolicy.Status st=FirmwarePolicy.status(s);if(st.version>=image.version||robot==null||!st.profile.equals(robot.profile)||st.capacity<image.size||!Arrays.asList("I","E").contains(st.phase))throw new IOException("Robot değişti veya meşgul.");targetProfile=st.profile;ble.otaWrite(image.begin,success->{if(!active(e))return;if(!success){fail("OTA başlatılamadı.");return;}awaitingApproval=false;waitState(e,0,0,SystemClock.elapsedRealtime()+50000);});}catch(Exception x){fail(x.getMessage());}});
    }
    private boolean active(int e){return !closed&&flashing&&e==epoch;}
    private void waitState(int e,int expected,int mode,long deadline){
        if(!active(e))return;
        if(SystemClock.elapsedRealtime()>deadline){fail("Robot yanıt zaman aşımı; aktarım tamamlanamadı.");return;}
        ble.otaRead((ok,s)->{if(!active(e))return;try{
            if(!ok)throw new IOException("Bluetooth kesildi.");FirmwarePolicy.Status st=FirmwarePolicy.status(s);
            if(st.phase.equals("D")&&mode==0){robot=st;image=null;busy=flashing=awaitingApproval=false;epoch++;a.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);out.event("declined",0,"Robot HAYIR seçti. Yeniden başlatılana kadar eski yazılım devam edecek.",st);return;}
            if(mode==0&&st.phase.equals("A")&&!awaitingApproval&&!decisionSent){awaitingApproval=true;out.event("physical",0,"Güncelleme Yükle — (1) HAYIR - (2) EVET. İkinci dokunuş 3 saniye içinde olmalı.",st);}
            if(mode==2&&st.phase.equals("V")&&!installNotified){installNotified=true;out.event("installing",100,"Lütfen bekleyiniz. Kurulum yapılıp sistem yeniden başlayacak.",st);}
            if(st.phase.equals("E")){if(awaitingCommit){verification().edit().clear().commit();awaitingCommit=false;busy=flashing=awaitingApproval=false;image=null;epoch++;a.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);out.event("rejected",-1,"Robot güncellemeyi reddetti: "+st.error,st);}else fail("Robot güncellemeyi reddetti: "+st.error);return;}
            if(mode==0&&st.phase.equals("R")&&st.offset==0){awaitingApproval=false;sendChunk(e,0);return;}
            if(mode==1&&st.phase.equals("R")&&st.offset==expected){out.event("flash",Math.min(99,expected*100/image.size),"Robot tarafından alınan veri…",null);sendChunk(e,expected);return;}
            if(mode==2&&st.phase.equals("C")&&st.offset==expected){verifyLater("reboot","Lütfen bekleyiniz. Robot yeniden başlatılıyor; yeni sürüm yeniden bağlanınca doğrulanacak.");return;}
            if(mode==1&&st.offset>expected)throw new IOException("Aktarım sırası bozuldu.");
            main.postDelayed(()->waitState(e,expected,mode,deadline),mode==0?250:25);
        }catch(Exception x){fail(x.getMessage());}});
    }
    private void sendChunk(int e,int offset){
        if(!active(e))return;if(offset==image.size){if(!recordPending()){fail("Kurulum hedefi güvenli şekilde kaydedilemedi; güncelleme durduruldu.");return;}awaitingCommit=true;out.event("committing",100,"Veri aktarıldı. İmza ve kurulum sonucu doğrulanıyor; gücü kesme.",targetStatus());ble.otaWrite(new byte[]{3},ok->{if(active(e)){if(ok)waitState(e,offset,2,SystemClock.elapsedRealtime()+12000);else fail("Son doğrulama gönderilemedi.");}});return;}
        byte[] packet=image.chunk(offset,ble.otaMtu());int next=offset+packet.length-5;
        
        ble.otaWrite(packet,ok->{if(active(e)){if(ok)waitState(e,next,1,SystemClock.elapsedRealtime()+10000);else fail("Aktarım kesildi.");}});
    }
    void decision(boolean yes){
        if(!flashing||!awaitingApproval||decisionSent)return;awaitingApproval=false;decisionSent=true;int e=epoch;
        ble.otaWrite(new byte[]{(byte)(yes?6:5)},ok->{if(active(e)&&!ok)fail("Onay robota ulaşmadı.");});
    }
    void cancel(){if(awaitingCommit){out.event("committing",100,"Kurulum sonucu bekleniyor; bu aşamada iptal edilemez.",targetStatus());return;}if(!busy&&image==null)return;epoch++;if(flashing)ble.otaWrite(new byte[]{4},ok->{});busy=flashing=awaitingApproval=false;image=null;a.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);out.event("error",-1,"Güncelleme iptal edildi.",null);}
    void disconnected(){if(flashing)fail("Robot bağlantısı kesildi; kurulumu doğrulamak için yeniden bağlan.");else robot=null;}
    private FirmwarePolicy.Status targetStatus(){return new FirmwarePolicy.Status(image.version,targetProfile,0,"C",image.size,"-");}
    private void verifyLater(String state,String message){FirmwarePolicy.Status target=targetStatus();awaitingCommit=busy=flashing=awaitingApproval=false;image=null;epoch++;a.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);out.event(state,100,message,target);}
    private void fail(String message){if(awaitingCommit){verifyLater("verify","Kurulum sonucu henüz bilinmiyor. Robot yeniden bağlandığında sürüm ve açılış denetimi doğrulanacak.");return;}if(flashing)ble.otaWrite(new byte[]{4},ok->{});epoch++;busy=flashing=awaitingApproval=false;image=null;a.getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);out.event("error",-1,message==null?"Güncelleme başarısız.":message,null);}
    void close(){if(!awaitingCommit)cancel();closed=true;worker.shutdownNow();}
}
