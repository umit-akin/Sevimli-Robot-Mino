package com.mino.companion;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Insets;
import android.net.Uri;
import android.os.*;
import android.speech.tts.TextToSpeech;
import android.speech.tts.Voice;
import android.view.*;
import android.webkit.*;
import org.json.*;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.concurrent.*;

/** Ekran assets/ icindeki sayfadir; burasi yalniz Bluetooth, ag, kayit ve yasam dongusu koprusudur. Sayfa disaridan hicbir sey yukleyemez. */
public class MainActivity extends Activity implements BleLink.Listener {
    private static final String PAGE = "file:///android_asset/index.html";
    private final Handler main = new Handler(Looper.getMainLooper());
    private final ExecutorService net = new ThreadPoolExecutor(3,3,0L,TimeUnit.MILLISECONDS,new ArrayBlockingQueue<Runnable>(12));
    private WebView web;
    private BleLink ble;
    private UpdateDownload updates;
    private FirmwareUpdate firmware;
    private ProfileBackupFlow backup;
    private TextToSpeech tts;
    private boolean ttsReady;
    private String pendingStory="";
    private boolean loaded, askedAgain, wantBluetooth, stoppedForFirmware;
    private String pendingId="", pendingCode="";
    private JSONArray packets = new JSONArray();
    private JSONObject insets;

    @SuppressLint({"SetJavaScriptEnabled", "AddJavascriptInterface"})
    @Override public void onCreate(Bundle b) {
        super.onCreate(b);
        ble = new BleLink(this, this);
        updates = new UpdateDownload(this,(id,state,percent,message)->{JSONObject o=msg("update");put(o,"id",id);put(o,"s",state);if(percent>=0)put(o,"percent",percent);put(o,"msg",message);tell(o);});
        firmware=new FirmwareUpdate(this,ble,(state,percent,message,info)->{JSONObject o=msg("firmware");put(o,"s",state);put(o,"msg",message);if(percent>=0)put(o,"percent",percent);if(info!=null){put(o,"version",info.version);put(o,"profile",info.profile);put(o,"capacity",info.capacity);put(o,"phase",info.phase);put(o,"error",info.error);put(o,"robotId",ble.pairedId());}tell(o);if(stoppedForFirmware&&!firmware.flashing()){stoppedForFirmware=false;pauseCompanion();}});
        backup=new ProfileBackupFlow(this,(state,message,wire)->{JSONObject o=msg("backup");put(o,"s",state);put(o,"msg",message);if(wire!=null)put(o,"wire",wire);tell(o);});
        web = new WebView(this);
        WebSettings s = web.getSettings();
        s.setJavaScriptEnabled(true); s.setAllowFileAccess(false); s.setAllowContentAccess(false); s.setBlockNetworkLoads(true); s.setTextZoom(100);
        if ((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) WebView.setWebContentsDebuggingEnabled(true);   // yalniz deneme yapisi: telefon_testi.js
        web.setBackgroundColor(0xff102227); web.setOverScrollMode(View.OVER_SCROLL_NEVER);
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; }   // sayfa baska yere gitmez
            @Override public boolean onRenderProcessGone(WebView v, RenderProcessGoneDetail d) { recreate(); return true; }
        });
        web.addJavascriptInterface(new Bridge(), "MinoNative");
        // Android 15 sayfayi durum cubugunun altina kadar uzatir; bosluklari sayfaya bildir.
        web.setOnApplyWindowInsetsListener((v, i) -> {
            int top, bottom;
            if (Build.VERSION.SDK_INT >= 30) { Insets x = i.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime()); top = x.top; bottom = x.bottom; }
            else { top = i.getSystemWindowInsetTop(); bottom = i.getSystemWindowInsetBottom(); }
            float d = getResources().getDisplayMetrics().density;
            insets = msg("insets"); put(insets, "top", Build.VERSION.SDK_INT >= 35 ? Math.round(top / d) : 0); put(insets, "bottom", Build.VERSION.SDK_INT >= 35 ? Math.round(bottom / d) : 0);
            tell(insets); return i;
        });
        setContentView(web); web.loadUrl(PAGE);
    }

    // --- Sayfadan gelen istekler ---
    private final class Bridge {
        @JavascriptInterface public void post(String json) { if(json==null||json.length()>40000)return;main.post(() -> { try { handle(new JSONObject(json)); } catch (JSONException ignored) { } }); }
        @JavascriptInterface public String pairedId(){return ble.pairedId();}
        @JavascriptInterface public String version() { try{return getPackageManager().getPackageInfo(getPackageName(),0).versionName;}catch(PackageManager.NameNotFoundException e){return "";} }
        @JavascriptInterface public String load() {
            String data=getSharedPreferences("mino",MODE_PRIVATE).getString("data","{}");
            try{JSONObject o=new JSONObject(data);put(o,"pendingFirmware",firmware.pendingVersion()>0?String.valueOf(firmware.pendingVersion()):"");put(o,"pendingFirmwareRobot",firmware.pendingRobot());put(o,"pendingFirmwareProfile",firmware.pendingProfile());return o.toString();}
            catch(JSONException e){JSONObject o=new JSONObject();put(o,"pendingFirmware",firmware.pendingVersion()>0?String.valueOf(firmware.pendingVersion()):"");put(o,"pendingFirmwareRobot",firmware.pendingRobot());put(o,"pendingFirmwareProfile",firmware.pendingProfile());return o.toString();}
        }
    }
    private void handle(JSONObject m) throws JSONException {
        switch (m.optString("op")) {
            case "hello": loaded = true; if (insets != null) tell(insets); break;
            case "connect": if(firmware.flashing())break;pendingId=m.optString("robotId");pendingCode=m.optString("code");wantBluetooth=true;if(allowed())startBluetooth();break;
            case "write": if(firmware.flashing()){written(m.optInt("id"),false,-8);break;} ble.write(m.optInt("id"), m.optString("text")); break;
            case "read": if(!firmware.flashing())ble.read(); break;
            case "profile": if(!firmware.flashing())ble.readProfile(m.optInt("id",-1));break;
            case "session": break; // eski HTTP kumanda kapali
            case "drop": if(firmware.flashing())break;firmware.cancel();wantBluetooth=false;ble.close();break;
            case "close": if(firmware.flashing())break;firmware.cancel();wantBluetooth=false;goodbye();break;
            case "http": request(m); break;
            case "firmwareCheck": firmware.check();break;
            case "firmwareDownload": if(!backup.busy())firmware.offer(m.optString("url"),m.optLong("size"),m.optString("digest"));break;
            case "firmwareInstall": if(!backup.busy())firmware.install();break;
            case "firmwareDecision": firmware.decision(m.optBoolean("yes"));break;
            case "firmwareCancel": firmware.cancel();break;
            case "firmwareVerificationComplete": {
                JSONObject result=msg("firmware");put(result,"s",firmware.completeVerification()?"verified":"verificationFailed");tell(result);break;
            }
            case "firmwareDismiss": if(!firmware.busy())new android.app.AlertDialog.Builder(this).setTitle("Doğrulama kaydı").setMessage("Son kurulumun sonucu doğrulanmamış olabilir. Kaydı kapatmak robotun yazılımını değiştirmez. Yeni kuruluma ancak durumu kontrol ettikten sonra başla.").setNegativeButton("Vazgeç",null).setPositiveButton("Kaydı kapat",(d,w)->{JSONObject o=msg("firmware");if(firmware.dismissVerification())put(o,"s","dismissed");else{put(o,"s","error");put(o,"msg","Doğrulama kaydı kapatılamadı.");}tell(o);}).show();break;
            case "backupExport": if(!firmware.busy())backup.exportProfile(m.optString("wire"));break;
            case "backupImport": if(!firmware.busy())backup.importProfile();break;
            case "updateDownload": if(firmware.busy()||backup.busy())break;updates.start(m.optInt("id"),m.optString("url"),m.optLong("size"),m.optString("digest"));break;
            case "updateInstall": updates.install(m.optInt("id"));break;
            case "updateRelease": updates.openRelease(m.optString("tag"));break;
            case "readStory": readStory(m.optString("text"));break;
            case "stopStory": stopStory();break;
            case "save": String data=m.optString("data","{}");if(data.length()<=32768)getSharedPreferences("mino",MODE_PRIVATE).edit().putString("data",data).apply();break;
            case "awake": if(firmware.flashing())break; if (m.optBoolean("on")) getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); break;
            case "buzz": web.performHapticFeedback(m.optInt("ms") > 30 ? HapticFeedbackConstants.LONG_PRESS : HapticFeedbackConstants.VIRTUAL_KEY); break;
            default: break;
        }
    }
    private static JSONObject msg(String t) { JSONObject o = new JSONObject(); put(o, "t", t); return o; }
    private static void put(JSONObject o, String k, Object v) { try { o.put(k, v); } catch (JSONException ignored) { } }
    private void tell(JSONObject o) { if (!loaded || web == null) return; web.evaluateJavascript("window.fromNative&&fromNative(" + o.toString().replace("\u2028", "").replace("\u2029", "") + ")", null); }

    // --- Local installed Turkish voice only; no network TTS call, no message history ---
    private void speechStatus(boolean ok,String text) {
        JSONObject o=msg("speech");put(o,"ok",ok);put(o,"msg",text);tell(o);
    }
    private void readStory(String text) {
        if(text==null||text.trim().isEmpty()||text.length()>1200){speechStatus(false,"Masal okunamadı.");return;}
        pendingStory=text;
        if(ttsReady){speakPendingStory();return;}
        if(tts!=null)return;
        tts=new TextToSpeech(this,status->main.post(()->{
            if(tts==null)return;
            ttsReady=status==TextToSpeech.SUCCESS;
            if(!ttsReady){speechStatus(false,"Telefonun yerel Türkçe ses motoru hazır değil.");tts.shutdown();tts=null;pendingStory="";return;}
            speakPendingStory();
        }));
    }
    private void speakPendingStory() {
        String text=pendingStory;pendingStory="";
        if(text.isEmpty()||tts==null||!ttsReady)return;
        try {
            Voice selected=null;
            java.util.Set<Voice> voices=tts.getVoices();
            if(voices!=null)for(Voice v:voices){
                if(v.getLocale()!=null&&"tr".equals(v.getLocale().getLanguage())&&!v.isNetworkConnectionRequired()&&
                   (v.getFeatures()==null||!v.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED))&&
                   (selected==null||v.getQuality()>selected.getQuality()))selected=v;
            }
            if(selected==null||tts.setVoice(selected)!=TextToSpeech.SUCCESS){speechStatus(false,"Çevrimdışı Türkçe ses bulunamadı. Telefonun ses ayarlarından yerel Türkçe sesi yükle.");return;}
            if(tts.speak(text,TextToSpeech.QUEUE_FLUSH,null,"mino-story")!=TextToSpeech.SUCCESS){speechStatus(false,"Masal seslendirilemedi.");return;}
            speechStatus(true,"Masal telefondaki çevrimdışı Türkçe ses ile okunuyor.");
        }catch(Exception e){speechStatus(false,"Yerel ses kullanılamadı.");}
    }
    private void stopStory(){pendingStory="";if(tts!=null)tts.stop();}

    // --- Bluetooth'tan gelenler ---
    @Override public void state(String s, String text) { if("closed".equals(s)||"error".equals(s))firmware.disconnected(); JSONObject o = msg("ble"); put(o, "s", s); put(o, "msg", text); tell(o); }
    @Override public void ready(int mtu) { JSONObject o = msg("ble"); put(o, "s", "ready"); put(o, "mtu", mtu); tell(o); }
    @Override public void written(int id, boolean ok, int code) { JSONObject o = msg("ack"); put(o, "id", id); put(o, "ok", ok); put(o, "code", code); tell(o); }
    @Override public void read(boolean ok, String text) { JSONObject o = msg("read"); put(o, "ok", ok); put(o, "text", text); tell(o); }
    @Override public void profile(int id, boolean ok, String text) { JSONObject o = msg("profile");put(o,"id",id);put(o, "ok", ok); put(o, "text", text); tell(o); }
    @Override public void packet(byte[] b) {                     // art arda gelen paketler tek seferde iletilir
        StringBuilder h = new StringBuilder(b.length * 2); for (byte x : b) h.append(Character.forDigit(x >> 4 & 15, 16)).append(Character.forDigit(x & 15, 16));
        packets.put(h.toString()); if (packets.length() == 1) main.postDelayed(this::flush, 12);
    }
    private void flush() { JSONObject o = msg("n"); put(o, "d", packets); packets = new JSONArray(); tell(o); }

    // --- Izinler ---
    private String[] needed() { return Build.VERSION.SDK_INT >= 31 ? new String[]{Manifest.permission.BLUETOOTH_SCAN, Manifest.permission.BLUETOOTH_CONNECT} : new String[]{Manifest.permission.ACCESS_FINE_LOCATION}; }
    private boolean granted() { for (String p : needed()) if (checkSelfPermission(p) != PackageManager.PERMISSION_GRANTED) return false; return true; }
    private boolean allowed() { if (granted()) return true; requestPermissions(needed(), 7); return false; }
    @Override public void onRequestPermissionsResult(int req, String[] p, int[] r) {
        super.onRequestPermissionsResult(req, p, r);
        if(req!=7||!wantBluetooth)return;
        if (granted()) startBluetooth();
        else state("error", Build.VERSION.SDK_INT >= 31 ? "Bluetooth için “Yakındaki cihazlar” iznini ver." : "Bu Android sürümünde Bluetooth taraması konum izni ister; konumun okunmaz.");
    }

    // --- Yasam dongusu: uygulamadan cikinca Mino beklemeye gecer, donunce yeniden baglanir ---
    private void startBluetooth(){String id=pendingId,code=pendingCode;pendingId=pendingCode="";ble.connect(id,code);}
    private void goodbye(){pendingId=pendingCode="";ble.leave("unlink");}
    @Override protected void onStop() {
        // Android's own BLE passkey dialog may temporarily cover the Activity.
        if(ble.pairingInProgress()||(wantBluetooth&&!granted())){super.onStop();return;}
        if(firmware!=null&&firmware.flashing()){stoppedForFirmware=true;stopStory();super.onStop();return;}pauseCompanion();super.onStop();
    }
    private void pauseCompanion(){stopStory();wantBluetooth=false;JSONObject o=msg("life");put(o,"s","stop");tell(o);goodbye();askedAgain=true;}
    @Override protected void onStart() { super.onStart();stoppedForFirmware=false; if (askedAgain) { askedAgain = false; JSONObject o = msg("life"); put(o, "s", "start"); tell(o); } }
    @Override protected void onActivityResult(int req,int result,Intent data){super.onActivityResult(req,result,data);if(backup!=null)backup.result(req,result,data);}
    @Override protected void onDestroy() {
        loaded = false; stopStory(); if(tts!=null){tts.shutdown();tts=null;}ttsReady=false; if(updates!=null)updates.close();if(firmware!=null)firmware.close();if(backup!=null)backup.close(); main.postDelayed(() -> { ble.destroy(); net.shutdown(); }, 900);          // veda paketine zaman tani
        WebView w = web; web = null; if (w != null) { w.removeJavascriptInterface("MinoNative"); w.destroy(); } super.onDestroy();
    }

    // --- Ag: yalniz HTTPS veya yerel IPv4 ---
    private void request(JSONObject m) {
        final int id = m.optInt("id");
        try{net.execute(() -> {
            JSONObject o = msg("http"); put(o, "id", id);
            try { Object[] r = http(m.optString("url"), m.optString("method", "GET"), m.optString("type"), m.has("body") ? m.optString("body") : null, m.optString("bearer"), m.optInt("timeout",5000)); put(o, "code", r[0]); put(o, "body", r[1]); }
            catch (Exception e) { put(o, "code", 0); put(o, "err", String.valueOf(e.getMessage())); }
            main.post(() -> tell(o));
        });}catch(RejectedExecutionException e){JSONObject o=msg("http");put(o,"id",id);put(o,"code",0);put(o,"err","Ağ istekleri yoğun");tell(o);}
    }
    static boolean privateIP(String h) {return NetPolicy.privateIP(h);}
    private static Object[] http(String url, String method, String type, String body, String bearer, int timeout) throws Exception {
        URL u=NetPolicy.validate(url,method,type,body,bearer,timeout);
        long deadline=System.nanoTime()+TimeUnit.MILLISECONDS.toNanos(timeout);
        HttpURLConnection c=(HttpURLConnection)u.openConnection();
        try{
            c.setConnectTimeout(timeout);c.setReadTimeout(timeout);c.setInstanceFollowRedirects(false);c.setUseCaches(false);c.setRequestMethod(method.toUpperCase(Locale.ROOT));
            boolean githubUpdate="https://api.github.com/repos/umit-akin/Sevimli-Robot-Mino/releases?per_page=10".equals(url);
            if(githubUpdate){
                c.setRequestProperty("User-Agent","Mino-Android-Updater");c.setRequestProperty("Accept","application/vnd.github+json");
            }
            if(!bearer.isEmpty())c.setRequestProperty("Authorization","Bearer "+bearer);
            if(body!=null){byte[] d=body.getBytes(StandardCharsets.UTF_8);c.setDoOutput(true);c.setRequestProperty("Content-Type",type);c.setFixedLengthStreamingMode(d.length);try(OutputStream o=c.getOutputStream()){o.write(d);}}
            int code=c.getResponseCode();InputStream in=code>=400?c.getErrorStream():c.getInputStream();ByteArrayOutputStream out=new ByteArrayOutputStream();
            if(in!=null)try(InputStream stream=in){byte[] buf=new byte[4096];int n;while((n=stream.read(buf))!=-1){if(System.nanoTime()>deadline)throw new IOException("Ağ zaman aşımı");if(out.size()+n>(githubUpdate?512*1024:NetPolicy.MAX_RESPONSE))throw new IOException("Yanıt çok büyük");out.write(buf,0,n);}}
            return new Object[]{code,out.toString("UTF-8")};
        }finally{c.disconnect();}
    }
}
