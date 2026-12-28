package com.mino.companion;

import android.Manifest;
import android.app.Activity;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.Context;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.os.*;
import android.text.InputType;
import android.view.*;
import android.widget.*;
import org.json.JSONObject;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import java.util.concurrent.*;
import java.util.regex.*;

public class MainActivity extends Activity {
    private static final UUID SVC=UUID.fromString("ea2c2200-7816-437e-8bd8-e2f04c39c501");
    private static final UUID CMD=UUID.fromString("ea2c2201-7816-437e-8bd8-e2f04c39c501");
    private static final UUID CFG=UUID.fromString("ea2c2203-7816-437e-8bd8-e2f04c39c501");
    private static final UUID STATUS=UUID.fromString("ea2c2202-7816-437e-8bd8-e2f04c39c501");
    private static final Pattern STATE=Pattern.compile("F(\\d{3})B(\\d{3})E(\\d{3})S(\\d)G(\\d)W(\\d{3})");
    private static final int BG=0xff102227, CARD=0xff1b3439, ACC=0xff7be6d5, WHITE=0xffedf9f6, MUTED=0xffa0bdbb;
    private final Handler handler=new Handler(Looper.getMainLooper());
    private final ExecutorService worker=Executors.newFixedThreadPool(2);
    private LinearLayout root;
    private TextView connection,gameText,weatherText,aiText,settingsText,titleText;
    private EditText robotName,ssid,password;private SeekBar moodLevel,volumeLevel;private Switch playful,online;
    private int mtu=23;private final ArrayDeque<String> batches=new ArrayDeque<>();
    private ProgressBar food,energy,bond;
    private EditText pin,ip,latitude,longitude,endpoint,token,prompt;
    private RobotFace robot;
    private BluetoothAdapter adapter;
    private BluetoothLeScanner scanner;
    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic cmdChar,statusChar,cfgChar;
    private boolean scanning=false,bleBusy=false,useBle=true,httpBusy=false,closed=false;
    private boolean sleeping=false,approvedOnline=false;
    private int bleEpoch=0;
    private int result=0;
    private int dp(float x){return Math.round(x*getResources().getDisplayMetrics().density);}
    private GradientDrawable rounded(int col,float r){GradientDrawable d=new GradientDrawable();d.setColor(col);d.setCornerRadius(dp(r));return d;}
    private TextView text(String s,int size,int color){TextView t=new TextView(this);t.setText(s);t.setTextSize(size);t.setTextColor(color);return t;}
    private void section(String s){TextView t=text(s,19,WHITE);t.setTypeface(null,Typeface.BOLD);t.setPadding(0,dp(16),0,dp(8));root.addView(t);}
    private LinearLayout card(){
        LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);l.setPadding(dp(15),dp(15),dp(15),dp(15));l.setBackground(rounded(CARD,20));
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);p.bottomMargin=dp(12);root.addView(l,p);return l;
    }
    private EditText field(LinearLayout p,String hint,String value,int type){
        EditText e=new EditText(this);e.setSingleLine(true);e.setHint(hint);e.setText(value);e.setTextColor(WHITE);e.setHintTextColor(MUTED);e.setTextSize(15);e.setInputType(type);e.setPadding(dp(12),dp(8),dp(12),dp(8));e.setBackground(rounded(BG,12));LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,dp(48));lp.topMargin=dp(7);p.addView(e,lp);return e;
    }
    private Button button(LinearLayout l,String s,Runnable task){
        Button b=new Button(this);b.setText(s);b.setAllCaps(false);b.setTextColor(BG);b.setTextSize(14);b.setBackgroundTintList(android.content.res.ColorStateList.valueOf(ACC));b.setOnClickListener(v->task.run());
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,dp(48));p.topMargin=dp(5);l.addView(b,p);return b;
    }
    private void pair(LinearLayout l,String a,Runnable x,String b,Runnable y){
        LinearLayout row=new LinearLayout(this);row.setOrientation(LinearLayout.HORIZONTAL);l.addView(row);
        Button q=button(row,a,x),r=button(row,b,y);LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(0,dp(48),1);p.setMargins(0,dp(4),dp(3),0);q.setLayoutParams(p);LinearLayout.LayoutParams z=new LinearLayout.LayoutParams(0,dp(48),1);z.setMargins(dp(3),dp(4),0,0);r.setLayoutParams(z);
    }
    private ProgressBar meter(LinearLayout l,String label){
        l.addView(text(label,13,MUTED));ProgressBar p=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);p.setMax(100);p.setProgress(0);p.setProgressTintList(android.content.res.ColorStateList.valueOf(ACC));
        l.addView(p,new LinearLayout.LayoutParams(-1,dp(18)));return p;
    }
    @Override public void onCreate(Bundle b){
        super.onCreate(b);getWindow().setStatusBarColor(BG);
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setBackgroundColor(BG);
        root=new LinearLayout(this);root.setOrientation(LinearLayout.VERTICAL);root.setPadding(dp(18),dp(32),dp(18),dp(38));scroll.addView(root);setContentView(scroll);
        titleText=text("MINO",34,WHITE);titleText.setTypeface(null,Typeface.BOLD);root.addView(titleText);root.addView(text("Küçük dijital arkadaşın",15,MUTED));
        LinearLayout hero=card();robot=new RobotFace(this);hero.addView(robot,new LinearLayout.LayoutParams(-1,dp(164)));
        TextView hint=text("Ekrandaki yüzünü okşa veya dokun.",14,MUTED);hint.setGravity(Gravity.CENTER);hero.addView(hint);
        food=meter(hero,"Tokluk");bond=meter(hero,"Bağ");energy=meter(hero,"Enerji");
        connection=text("Bağlı değil",14,MUTED);hero.addView(connection);
        pair(hero,"Besle",()->send("feed"),"Sev",()->send("pet"));
        pair(hero,"Dans et",()->send("dance"),"Kalp",()->send("heart"));
        pair(hero,"Uyu",()->send("sleep"),"Uyan",()->send("wake"));
        pair(hero,"Dur",()->send("stop"),"Durumu yenile",()->send("status"));
        section("Tahmin oyunu");
        LinearLayout g=card();gameText=text("MINO 1–3 arasından bir sayı tutar.",15,WHITE);g.addView(gameText);button(g,"Yeni oyun",()->send("game"));
        LinearLayout choices=new LinearLayout(this);g.addView(choices);
        for(int i=1;i<=3;i++){final int n=i;Button c=button(choices,""+i,()->send("g"+n));LinearLayout.LayoutParams z=new LinearLayout.LayoutParams(0,dp(48),1);z.setMargins(dp(3),dp(4),dp(3),0);c.setLayoutParams(z);}
        section("Bağlantı");
        LinearLayout c=card();pin=field(c,"6 haneli kontrol PIN","",InputType.TYPE_CLASS_NUMBER|InputType.TYPE_NUMBER_VARIATION_PASSWORD);
        button(c,"Bluetooth LE ile bağlan",this::scan);
        pair(c,"Bağlantıyı kes",this::disconnect,"Wi-Fi erişim noktası aç",()->send("wifiap"));
        pair(c,"Ev Wi-Fi'sine bağlan",()->send("wifista"),"Robot Wi-Fi kapat",()->send("wifioff"));
        c.addView(text("Wi-Fi için önce telefonunu robotun ağına veya aynı yerel ağa bağla. Seri monitörde IP görünür.",13,MUTED));
        ip=field(c,"Robot IP adresi","192.168.4.1",InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI);
        button(c,"Yerel Wi-Fi ile bağlan",()->{useBle=false;send("status");});
        // Connection panel welcomes the user before pet controls.
        int oldIndex=root.indexOfChild(c);View connectionHeader=root.getChildAt(oldIndex-1);
        root.removeView(c);root.removeView(connectionHeader);root.addView(connectionHeader,2);root.addView(c,3);
        hero.removeView(connection);c.addView(connection,0);
        section("Robot ayarları · BLE");
        LinearLayout settings=card();
        settingsText=text("Bluetooth ile bağlan, ardından ayarları oku.",14,MUTED);settings.addView(settingsText);
        robotName=field(settings,"Robot adı (en çok 20 UTF-8 bayt)","MINO",InputType.TYPE_CLASS_TEXT);
        settings.addView(text("Duygu / bağ seviyesi",14,WHITE));moodLevel=new SeekBar(this);moodLevel.setMax(100);moodLevel.setProgress(25);settings.addView(moodLevel);
        settings.addView(text("Ses seviyesi",14,WHITE));volumeLevel=new SeekBar(this);volumeLevel.setMax(100);volumeLevel.setProgress(35);settings.addView(volumeLevel);
        playful=new Switch(this);playful.setText("Oyuncu kişilik");playful.setTextColor(WHITE);playful.setChecked(true);settings.addView(playful);
        online=new Switch(this);online.setText("Çevrim içi hava / AI izinli");online.setTextColor(WHITE);settings.addView(online);
        pair(settings,"Ayarları oku",this::readSettings,"Ayarları kaydet",this::saveSettings);
        settings.addView(text("Uyandırma: Hey + robot adı. Her örnekte komutu gönder, 1 sn bekle, kısa söyle. Önce unknown örnekleri.",13,MUTED));
        pair(settings,"Hey öğret (1 örnek)",()->{if(useBle){settingsText.setText("1 saniye bekle, sonra Hey "+robotName.getText()+" de.");send("teachhey");}}, "Unknown öğret",()->{if(useBle){settingsText.setText("1 saniye bekle, alakasız bir kelime söyle.");send("teachunknown");}});
        button(settings,"Öğretmeyi iptal et",()->send("cancelteach"));
        settings.addView(text("Wi-Fi ağı (ESP32-C3, 2.4 GHz)",14,WHITE));
        ssid=field(settings,"Wi-Fi ağ adı","",InputType.TYPE_CLASS_TEXT);
        password=field(settings,"Wi-Fi şifresi","",InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_PASSWORD);
        button(settings,"Şifreyi BLE ile kaydet ve bağlan",this::joinWifi);
        button(settings,"Wi-Fi ağını unut",()->{if(useBle)send("wififorget");else settingsText.setText("Önce Bluetooth bağlan.");});
        settings.addView(text("Şifre okunmaz ve loglanmaz. C3 NVS'de saklanır; flash şifreleme bu prototipte etkin değil.",12,MUTED));
        int settingsIndex=root.indexOfChild(settings);View settingsHeader=root.getChildAt(settingsIndex-1);
        root.removeView(settings);root.removeView(settingsHeader);root.addView(settingsHeader,4);root.addView(settings,5);
        section("Hava durumu");
        LinearLayout w=card();w.addView(text("İsteğe bağlı internet. Koordinatı kendin gir; konum izni gerekmez.",13,MUTED));
        latitude=field(w,"Enlem (ör. 38.42)","",InputType.TYPE_CLASS_NUMBER|InputType.TYPE_NUMBER_FLAG_DECIMAL|InputType.TYPE_NUMBER_FLAG_SIGNED);
        longitude=field(w,"Boylam (ör. 27.14)","",InputType.TYPE_CLASS_NUMBER|InputType.TYPE_NUMBER_FLAG_DECIMAL|InputType.TYPE_NUMBER_FLAG_SIGNED);
        weatherText=text("Henüz hava verisi yok.",14,WHITE);w.addView(weatherText);button(w,"Hava durumunu al ve MINO'ya göster",this::weather);
        w.addView(text("Veri: Open-Meteo • open-meteo.com",12,MUTED));
        section("İsteğe bağlı çevrim içi zekâ");
        LinearLayout a=card();a.addView(text("Yalnızca yazdığın mesaj ve seçtiğin sunucu kullanılır. Mikrofon sesi gönderilmez. Ücretsiz veya yerel model erişimini sen yapılandırırsın.",13,MUTED));
        endpoint=field(a,"HTTPS JSON köprüsü / yerel IP URL","",InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI);
        token=field(a,"İsteğe bağlı bearer token","",InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_PASSWORD);
        prompt=field(a,"MINO'ya bir şey sor","",InputType.TYPE_CLASS_TEXT);
        aiText=text("Bağlı model yok.",14,WHITE);a.addView(aiText);button(a,"Sor ve tepkisini gönder",this::askAI);
        android.content.SharedPreferences saved=getSharedPreferences("mino_online",MODE_PRIVATE);latitude.setText(saved.getString("lat",""));longitude.setText(saved.getString("lon",""));endpoint.setText(saved.getString("url",""));
        button(a,"İnternet ayarlarını telefonda kaydet",()->{saved.edit().putString("lat",latitude.getText().toString()).putString("lon",longitude.getText().toString()).putString("url",endpoint.getText().toString()).apply();aiText.setText("Koordinat ve URL kaydedildi; token saklanmadı.");});
        BluetoothManager m=(BluetoothManager)getSystemService(BLUETOOTH_SERVICE);adapter=m==null?null:m.getAdapter();
    }
    private final class RobotFace extends View{
        private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        RobotFace(Context c){super(c);setContentDescription("MINO yüzü; dokunarak sev");setClickable(true);}
        @Override protected void onDraw(Canvas c){
            float w=getWidth(),h=getHeight();p.setColor(0xff09191f);c.drawRoundRect(0,0,w,h,dp(24),dp(24),p);
            p.setColor(ACC);float ey=h*.23f,eh=sleeping?h*.08f:h*.39f,ew=w*.17f;
            c.drawRoundRect(w*.25f-ew/2,ey,w*.25f+ew/2,ey+eh,dp(17),dp(17),p);
            c.drawRoundRect(w*.75f-ew/2,ey,w*.75f+ew/2,ey+eh,dp(17),dp(17),p);
            if(!sleeping){p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(dp(3));p.setStrokeCap(Paint.Cap.ROUND);c.drawArc(w*.43f,h*.64f,w*.57f,h*.80f,15,150,false,p);p.setStyle(Paint.Style.FILL);}
        }
        @Override public boolean performClick(){super.performClick();send("pet");return true;}
        @Override public boolean onTouchEvent(android.view.MotionEvent e){if(e.getAction()==MotionEvent.ACTION_UP){performClick();return true;}return true;}
    }
    private void status(String s){
        Matcher m=STATE.matcher(s.trim());if(!m.matches()){connection.setText("Yanıt: "+s);return;}
        food.setProgress(Integer.parseInt(m.group(1)));bond.setProgress(Integer.parseInt(m.group(2)));energy.setProgress(Integer.parseInt(m.group(3)));sleeping="1".equals(m.group(4));result=Integer.parseInt(m.group(5));robot.invalidate();
        String r=result==3?"Bir sayı seç!":result==1?"Bildin!":result==2?"Bu kez olmadı.":"Yeni oyun başlat.";
        gameText.setText(r+"  •  Kazanılan: "+Integer.parseInt(m.group(6)));
        connection.setText((useBle?"Bluetooth LE":"Yerel Wi-Fi")+" · bağlı");
    }
    private boolean allowed(){return Build.VERSION.SDK_INT>=31?checkSelfPermission(Manifest.permission.BLUETOOTH_SCAN)==PackageManager.PERMISSION_GRANTED&&checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)==PackageManager.PERMISSION_GRANTED:checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION)==PackageManager.PERMISSION_GRANTED;}
    @SuppressWarnings("MissingPermission") private void scan(){
        if(adapter==null){connection.setText("Bu cihaz BLE desteklemiyor.");return;}
        if(!allowed()){requestPermissions(Build.VERSION.SDK_INT>=31?new String[]{Manifest.permission.BLUETOOTH_SCAN,Manifest.permission.BLUETOOTH_CONNECT}:new String[]{Manifest.permission.ACCESS_FINE_LOCATION},7);return;}
        if(!adapter.isEnabled()){connection.setText("Telefon Bluetooth'unu aç.");return;}
        disconnect();useBle=true;scanner=adapter.getBluetoothLeScanner();if(scanner==null){connection.setText("BLE tarayıcı yok.");return;}
        scanning=true;connection.setText("MINO aranıyor…");
        try{scanner.startScan(Collections.singletonList(new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SVC)).build()),new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(),scanCallback);}
        catch(Exception e){scanning=false;connection.setText("Tarama hatası: "+e.getMessage());}
        handler.postDelayed(()->{if(scanning){stopScan();connection.setText("MINO bulunamadı. BLE açık mı?");}},12000);
    }
    @Override public void onRequestPermissionsResult(int req,String[] p,int[] r){super.onRequestPermissionsResult(req,p,r);if(req==7&&allowed())scan();}
    private final ScanCallback scanCallback=new ScanCallback(){
        @Override public void onScanResult(int type,ScanResult r){runOnUiThread(()->{if(!scanning)return;stopScan();connection.setText("BLE bağlanıyor…");try{gatt=r.getDevice().connectGatt(MainActivity.this,false,callback,BluetoothDevice.TRANSPORT_LE);}catch(Exception e){connection.setText("Bağlantı hatası");}});}
        @Override public void onScanFailed(int e){runOnUiThread(()->{scanning=false;connection.setText("BLE tarama hatası "+e);});}
    };
    @SuppressWarnings("MissingPermission") private void stopScan(){if(scanning&&scanner!=null){try{scanner.stopScan(scanCallback);}catch(Exception ignored){}}scanning=false;}
    @SuppressWarnings("MissingPermission") private void disconnect(){
        stopScan();BluetoothGatt old=gatt;gatt=null;cmdChar=null;statusChar=null;cfgChar=null;bleBusy=false;approvedOnline=false;bleEpoch++;mtu=23;batches.clear();if(old!=null){try{old.disconnect();old.close();}catch(Exception ignored){}}
        if(!closed)connection.setText("Bağlı değil");
    }
    private final BluetoothGattCallback callback=new BluetoothGattCallback(){
        @Override public void onConnectionStateChange(BluetoothGatt g,int code,int st){runOnUiThread(()->{if(g!=gatt)return;if(code==BluetoothGatt.GATT_SUCCESS&&st==BluetoothProfile.STATE_CONNECTED){connection.setText("Servisler aranıyor…");try{g.discoverServices();}catch(Exception e){disconnect();}}else{disconnect();connection.setText("BLE bağlantısı kesildi ("+code+")");}});}
        @Override public void onServicesDiscovered(BluetoothGatt g,int st){runOnUiThread(()->{if(g!=gatt)return;BluetoothGattService svc=g.getService(SVC);if(st!=0||svc==null){connection.setText("MINO servisi bulunamadı");return;}cmdChar=svc.getCharacteristic(CMD);statusChar=svc.getCharacteristic(STATUS);cfgChar=svc.getCharacteristic(CFG);if(cmdChar==null||statusChar==null||cfgChar==null){connection.setText("GATT sürümü uyumsuz");return;}connection.setText("Eşleştirme istenirse kontrol PINini gir.");try{g.requestMtu(128);}catch(Exception ignored){}if(g.getDevice().getBondState()==BluetoothDevice.BOND_NONE){try{g.getDevice().createBond();}catch(Exception ignored){}}handler.postDelayed(()->readSettings(),3800);});}
        @Override public void onMtuChanged(BluetoothGatt g,int m,int st){runOnUiThread(()->{if(g==gatt&&st==0)mtu=m;});}
        @Override public void onCharacteristicWrite(BluetoothGatt g,BluetoothGattCharacteristic c,int st){runOnUiThread(()->{if(g!=gatt)return;bleEpoch++;bleBusy=false;if(st!=0){batches.clear();connection.setText("Yazma hatası "+st+"; eşleştirmeyi kontrol et.");return;}connection.setText("Komut gönderildi; durum doğrulanıyor…");if(!batches.isEmpty()){handler.postDelayed(()->send(batches.removeFirst()),250);}else{handler.postDelayed(()->readSettings(),1600);handler.postDelayed(()->readBle(),2400);}});}
        @Override public void onCharacteristicRead(BluetoothGatt g,BluetoothGattCharacteristic c,int st){byte[] value=c.getValue();runOnUiThread(()->finishRead(g,c.getUuid(),value,st));}
        @Override public void onCharacteristicRead(BluetoothGatt g,BluetoothGattCharacteristic c,byte[] value,int st){runOnUiThread(()->finishRead(g,c.getUuid(),value,st));}
    };
    private void finishRead(BluetoothGatt g,UUID id,byte[] value,int st){
        if(g!=gatt)return;bleEpoch++;bleBusy=false;
        if(st!=0||value==null){connection.setText("Okuma hatası "+st+"; eşleşmeyi doğrula.");return;}
        String v=new String(value,StandardCharsets.UTF_8);
        if(id.equals(CFG)){
            String[] a=v.split("\\|",-1);
            try{if(a.length!=9)throw new Exception();robotName.setText(a[0]);titleText.setText(a[0]);moodLevel.setProgress(Integer.parseInt(a[1]));volumeLevel.setProgress(Integer.parseInt(a[2]));playful.setChecked(a[3].equals("1"));approvedOnline=a[4].equals("1");online.setChecked(approvedOnline);if(privateIP(a[5]))ip.setText(a[5]);settingsText.setText("Robot: "+a[0]+" · Wi-Fi "+a[6]+" · IP "+a[5]+"\nHey "+a[0]+": "+a[7]+" örnek, unknown: "+a[8]);}catch(Exception e){settingsText.setText("Ayar yanıtı eksik. MTU ve eşleşmeyi kontrol et.");}
        }else status(v);
    }
    @SuppressWarnings("MissingPermission") private void readSettings(){if(gatt==null||cfgChar==null||bleBusy||!useBle)return;try{bleBusy=gatt.readCharacteristic(cfgChar);if(bleBusy)armBleTimeout();}catch(Exception e){bleBusy=false;settingsText.setText("BLE ayar okuma hatası");}}
    private void saveSettings(){
        if(!useBle||cmdChar==null||bleBusy){settingsText.setText("Önce BLE bağlan ve önceki işlemi bekle.");return;}
        String name=robotName.getText().toString().trim();if(name.isEmpty())name="MINO";if(name.getBytes(StandardCharsets.UTF_8).length>20||name.contains("|")||name.contains("\n")){settingsText.setText("Geçerli robot adı gir.");return;}
        send("config "+name+"|"+moodLevel.getProgress()+"|"+volumeLevel.getProgress()+"|"+(playful.isChecked()?"1":"0")+"|"+(online.isChecked()?"1":"0"));
    }
    private void joinWifi(){
        if(!useBle||cmdChar==null||bleBusy){settingsText.setText("Wi-Fi şifresi için eşleştirilmiş BLE kullan.");return;}
        String s=ssid.getText().toString(),p=password.getText().toString();int n=s.getBytes(StandardCharsets.UTF_8).length,k=p.getBytes(StandardCharsets.UTF_8).length;
        if(n<1||n>32||k>63||(k>0&&k<8)||s.contains("\n")||p.contains("\n")){settingsText.setText("SSID 1-32 bayt, şifre boş veya 8-63 bayt.");return;}
        String payload="join "+s+"\n"+p;if((pin.getText().toString()+"|"+payload).getBytes(StandardCharsets.UTF_8).length>mtu-3){settingsText.setText("BLE MTU yetersiz; tekrar bağlan.");return;}
        settingsText.setText("Bağlantı isteği gönderiliyor. 20 saniye içinde Ayarları oku.");send(payload);password.setText("");
    }
    @SuppressWarnings("MissingPermission") private void readBle(){if(gatt==null||statusChar==null||bleBusy||!useBle)return;try{bleBusy=gatt.readCharacteristic(statusChar);if(bleBusy)armBleTimeout();}catch(Exception e){bleBusy=false;connection.setText("BLE durum hatası");}}
    private void armBleTimeout(){
        final int epoch=++bleEpoch;
        handler.postDelayed(()->{if(!closed&&bleBusy&&epoch==bleEpoch){disconnect();connection.setText("BLE işlemi zaman aşımı; yeniden bağlan.");}},12000);
    }
    private void send(String cmd){
        if(closed)return;String code=pin.getText().toString().trim();if(!code.matches("\\d{6}")){connection.setText("6 haneli PIN gir.");return;}
        if(useBle){
            if(gatt==null||cmdChar==null){connection.setText("Önce Bluetooth ile bağlan.");return;}
            if("status".equals(cmd)){readBle();return;}if(bleBusy){connection.setText("Önceki komut işleniyor…");return;}
            byte[] data=(code+"|"+cmd).getBytes(StandardCharsets.UTF_8);if(data.length>Math.min(120,mtu-3)){batches.clear();connection.setText("BLE MTU yetersiz; yeniden bağlan.");return;}
            try{boolean ok;if(Build.VERSION.SDK_INT>=33)ok=gatt.writeCharacteristic(cmdChar,data,BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)==BluetoothStatusCodes.SUCCESS;else{cmdChar.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);cmdChar.setValue(data);ok=gatt.writeCharacteristic(cmdChar);}bleBusy=ok;if(!ok)connection.setText("Bluetooth yazma başlatılamadı");else armBleTimeout();}
            catch(Exception e){bleBusy=false;connection.setText("Bluetooth hatası");}
            return;
        }
        String addr=ip.getText().toString().trim();if(!privateIP(addr)){connection.setText("Geçerli yerel IPv4 gir.");return;}if(httpBusy)return;httpBusy=true;
        worker.execute(()->{try{
            String body="pin="+URLEncoder.encode(code,"UTF-8")+"&cmd="+URLEncoder.encode(cmd,"UTF-8");
            String response=request("http://"+addr+"/cmd","POST","application/x-www-form-urlencoded",body,"",5000);
            runOnUiThread(()->{httpBusy=false;status(response);if(!cmd.equals("status"))handler.postDelayed(()->send("status"),1400);});
        }catch(Exception e){runOnUiThread(()->{httpBusy=false;connection.setText("Wi-Fi: "+e.getMessage());});}});
    }
    private static boolean privateIP(String h){try{String[] a=h.split("\\.");if(a.length!=4)return false;int[] n=new int[4];for(int i=0;i<4;i++){if(!a[i].matches("\\d{1,3}"))return false;n[i]=Integer.parseInt(a[i]);if(n[i]>255)return false;}return n[0]==10||n[0]==192&&n[1]==168||n[0]==172&&n[1]>=16&&n[1]<=31;}catch(Exception e){return false;}}
    private static String request(String url,String method,String type,String body,String bearer,int timeout)throws Exception{
        URL u=new URL(url);if(!"https".equals(u.getProtocol())&&!("http".equals(u.getProtocol())&&privateIP(u.getHost())))throw new IOException("HTTPS veya yerel IPv4 gerekli");
        if(u.getUserInfo()!=null)throw new IOException("URL içinde kullanıcı bilgisi kullanma");
        HttpURLConnection c=(HttpURLConnection)u.openConnection();c.setConnectTimeout(timeout);c.setReadTimeout(timeout);c.setInstanceFollowRedirects(false);c.setRequestMethod(method);
        if(!bearer.isEmpty())c.setRequestProperty("Authorization","Bearer "+bearer);
        try{if(body!=null){c.setDoOutput(true);c.setRequestProperty("Content-Type",type);try(OutputStream o=c.getOutputStream()){o.write(body.getBytes(StandardCharsets.UTF_8));}}
            int code=c.getResponseCode();if(code<200||code>=300)throw new IOException("HTTP "+code);
            try(InputStream in=c.getInputStream();ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] buf=new byte[2048];int n;while((n=in.read(buf))!=-1){if(out.size()+n>65536)throw new IOException("Yanıt çok büyük");out.write(buf,0,n);}return out.toString("UTF-8");}
        }finally{c.disconnect();}
    }
    private void weather(){
        if(!useBle||gatt==null||!approvedOnline||!online.isChecked()){weatherText.setText("BLE ayarlarında çevrim içi modu aç ve kaydet.");return;}
        final double lat,lon;try{lat=Double.parseDouble(latitude.getText().toString().replace(',','.'));lon=Double.parseDouble(longitude.getText().toString().replace(',','.'));if(!Double.isFinite(lat)||!Double.isFinite(lon)||lat<-90||lat>90||lon<-180||lon>180)throw new Exception();}catch(Exception e){weatherText.setText("Geçerli enlem/boylam gir.");return;}
        final BluetoothGatt requestGatt=gatt;weatherText.setText("Open-Meteo alınıyor…");worker.execute(()->{try{
            String url=String.format(Locale.US,"https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,weather_code&timezone=auto",lat,lon);
            JSONObject obj=new JSONObject(request(url,"GET","",null,"",10000)).getJSONObject("current");
            double temp=obj.getDouble("temperature_2m");int c=obj.getInt("weather_code");int t=(int)Math.round(temp*10);
            runOnUiThread(()->{weatherText.setText(String.format(Locale.getDefault(),"%.1f °C · WMO %d",temp,c));if(!closed&&gatt==requestGatt&&useBle&&approvedOnline&&online.isChecked())send("wx "+t+" "+c);});
        }catch(Exception ex){runOnUiThread(()->weatherText.setText("Hava verisi alınamadı: "+ex.getMessage()));}});
    }
    private void askAI(){
        if(!useBle||gatt==null||!approvedOnline||!online.isChecked()){aiText.setText("BLE ayarlarında çevrim içi modu aç ve kaydet.");return;}
        String u=endpoint.getText().toString().trim(),q=prompt.getText().toString().trim(),key=token.getText().toString();
        if(u.isEmpty()||q.isEmpty()||q.length()>500){aiText.setText("Endpoint ve 1–500 karakterlik soru gir.");return;}
        final BluetoothGatt requestGatt=gatt;aiText.setText("İsteğin seçtiğin sunucuya gönderiliyor…");
        worker.execute(()->{try{
            JSONObject req=new JSONObject();req.put("message",q);
            JSONObject res=new JSONObject(request(u,"POST","application/json",req.toString(),key,20000));
            String reply=res.optString("reply","Yanıt yok");String action=res.optString("action","none");
            Set<String> allow=new HashSet<>(Arrays.asList("happy","sad","surprise","heart","wink","dance","sleep","wake"));
            runOnUiThread(()->{aiText.setText(reply.length()>1200?reply.substring(0,1200):reply);if(!closed&&gatt==requestGatt&&useBle&&approvedOnline&&online.isChecked()&&allow.contains(action))send("ai "+action);});
        }catch(Exception e){runOnUiThread(()->aiText.setText("AI hatası: "+e.getMessage()));}});
    }
    @Override protected void onDestroy(){closed=true;handler.removeCallbacksAndMessages(null);disconnect();worker.shutdownNow();super.onDestroy();}
}
