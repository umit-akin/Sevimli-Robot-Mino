package com.mino.companion;

import android.annotation.SuppressLint;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.*;
import android.os.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Robotla Bluetooth hatti. Karar vermez: baglar, eslestirir, sirayla yazar, gelen canli paketleri iletir. Oturum mantigi assets/mino.js icindedir. */
@SuppressLint("MissingPermission")
final class BleLink {
    interface Listener {
        void state(String s, String msg);
        void ready(int mtu);
        void packet(byte[] b);
        void written(int id, boolean ok, int code);
        void read(boolean ok, String text);
        void profile(int id, boolean ok, String text);
    }
    private static final UUID SVC = id("ea2c2200"), CMD = id("ea2c2201"), CFG = id("ea2c2203"), LIVE = id("ea2c2204"), PROFILE = id("ea2c2205"), AUTH = id("ea2c2206"), OTA_CMD=id("ea2c2208"), OTA_STATUS=id("ea2c2209"), CCCD = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    private static UUID id(String s) { return UUID.fromString(s + "-7816-437e-8bd8-e2f04c39c501"); }

    private final Context ctx;
    private final Listener out;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final ArrayDeque<Runnable> ops = new ArrayDeque<>();
    private final OpWatchdog watchdog = new OpWatchdog();
    private UUID reading; private int profileReadId = -1; private boolean leavingNow;   // Android ayni anda tek GATT islemine izin verir
    private BluetoothLeScanner scanner;
    private BluetoothDevice device;
    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic cmd, cfg, live, profile, auth, otaCmd, otaStatus;
    private final PairStore owners;
    private PairStore.Owner saved;
    private String target="", code="", serverNonce="", clientNonce="", key="", expected="";
    private boolean pairing, authWriting, authAnswer;
    private int authReads;
    private java.util.function.BiConsumer<Boolean,String> otaRead; private java.util.function.Consumer<Boolean> otaWrite;
    private boolean busy, discovering, isReady, receiver;
    private int mtu = 23, writing = -1, epoch;                     // epoch: eski zamanlayici yeni baglantiya karismasin
    private Runnable afterWrite;

    BleLink(Context c, Listener l) { ctx = c; out = l; owners=new PairStore(c); }
    boolean ready() { return isReady; }
    boolean pairingInProgress(){return pairing&&!isReady;}
    String pairedId(){PairStore.Owner o=owners.load();return o==null?"":o.id;}

    private BluetoothAdapter adapter() { BluetoothManager m = (BluetoothManager) ctx.getSystemService(Context.BLUETOOTH_SERVICE); return m == null ? null : m.getAdapter(); }
    private void later(long ms, Runnable r) { final int e = epoch; main.postDelayed(() -> { if (e == epoch) r.run(); }, ms); }

    void connect(String id,String otp) {
        close();
        pairing=otp!=null&&!otp.isEmpty();saved=owners.load();
        if(pairing){target=id==null?"":id.toLowerCase(Locale.ROOT);code=otp;if(!target.matches("[0-9a-f]{12}")||!code.matches("[0-9]{6}")){fail("Robot kimliği ve 6 haneli kod gerekli.");return;}}
        else{if(saved==null){fail("Önce başına 5 saniye basarak Mino’yu eşleştir.");return;}target=saved.id;}
        BluetoothAdapter a = adapter();
        if (a == null) { out.state("error", "Bu telefonda Bluetooth LE yok."); return; }
        if (!a.isEnabled()) { out.state("error", "Telefonun Bluetooth’unu aç."); return; }
        if (!receiver) {
            IntentFilter f = new IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED);
            if (Build.VERSION.SDK_INT >= 33) ctx.registerReceiver(bonds, f, Context.RECEIVER_EXPORTED); else ctx.registerReceiver(bonds, f);
            receiver = true;
        }
        if(!pairing){try{device=a.getRemoteDevice(saved.address);if(device.getBondState()!=BluetoothDevice.BOND_BONDED){fail("Android eşleştirmesi yok. Fiziksel olarak yeniden eşleştir.");return;}open();return;}catch(Exception e){fail("Kayıtlı Mino bulunamadı.");return;}}
        scanner = a.getBluetoothLeScanner();
        if (scanner == null) { out.state("error", "Bluetooth taraması başlatılamadı."); return; }
        out.state("scan", "");
        try {
            scanner.startScan(Collections.singletonList(new ScanFilter.Builder().setServiceUuid(new ParcelUuid(SVC)).build()),
                new ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), found);
        } catch (Exception e) { scanner = null; out.state("error", "Tarama hatası: " + e.getMessage()); return; }
        later(12000, () -> { if (scanner != null) { stopScan(); out.state("error", "Mino bulunamadı. Robot açık ve yakında mı?"); } });
    }
    private void stopScan() { BluetoothLeScanner s = scanner; scanner = null; if (s != null) try { s.stopScan(found); } catch (Exception ignored) { } }
    private final ScanCallback found = new ScanCallback() {
        @Override public void onScanResult(int type, ScanResult r) { main.post(() -> { if (scanner == null) return; String name=r.getScanRecord()==null?null:r.getScanRecord().getDeviceName();if(name==null||!name.equalsIgnoreCase("MINO-"+target))return;stopScan(); device = r.getDevice(); open(); }); }
        @Override public void onScanFailed(int e) { main.post(() -> { if (scanner == null) return; scanner = null; out.state("error", "Bluetooth taraması başarısız (" + e + ")."); }); }
    };

    private void open() {
        out.state("connect", "");
        try { gatt = device.connectGatt(ctx, false, events, BluetoothDevice.TRANSPORT_LE); } catch (Exception e) { gatt = null; }
        if (gatt == null) { out.state("closed", "Bağlantı başlatılamadı"); return; }
        later(20000, () -> { if (!isReady && device.getBondState() != BluetoothDevice.BOND_BONDING) fail("Bağlantı zaman aşımına uğradı"); });
        later(45000, () -> { if (!isReady) fail("Eşleştirme zaman aşımına uğradı"); });
    }
    /** Once eslesme, sonra servisler: eslesme surerken servis aramak bircok telefonda baglantiyi dusurur. */
    private void prepare() {
        if (gatt == null || discovering) return;
        int b = device.getBondState();
        if (b == BluetoothDevice.BOND_NONE) { if(!pairing){fail("Eşleştirme yenilenmeli.");return;}out.state("pair", ""); if (!device.createBond()) fail("Eşleştirme başlatılamadı"); return; }
        if (b == BluetoothDevice.BOND_BONDING) { out.state("pair", ""); return; }
        discovering = true; out.state("prepare", "");
        gatt.requestConnectionPriority(BluetoothGatt.CONNECTION_PRIORITY_HIGH);
        if (!gatt.requestMtu(247)) discover(); else later(1500, this::discover);   // yanit gelmezse de devam et
    }
    private boolean searched;
    private void discover() { if (gatt == null || searched) return; searched = true; if (!gatt.discoverServices()) fail("Servisler okunamadı"); }
    private final BroadcastReceiver bonds = new BroadcastReceiver() {
        @Override public void onReceive(Context c, Intent i) {
            BluetoothDevice d = i.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE);
            if (gatt == null || d == null || !d.equals(device)) return;
            int s = i.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, BluetoothDevice.BOND_NONE), was = i.getIntExtra(BluetoothDevice.EXTRA_PREVIOUS_BOND_STATE, BluetoothDevice.BOND_NONE);
            if (s == BluetoothDevice.BOND_BONDED) later(300, BleLink.this::prepare);
            else if (s == BluetoothDevice.BOND_NONE && was == BluetoothDevice.BOND_BONDING) { close(); out.state("error", "Eşleştirme olmadı. Telefon sorunca robotun güncel koduni gir."); }
        }
    };

    private final BluetoothGattCallback events = new BluetoothGattCallback() {
        private void on(BluetoothGatt g, Runnable r) { main.post(() -> { if (g == gatt) r.run(); }); }
        @Override public void onConnectionStateChange(BluetoothGatt g, int st, int now) {
            on(g, () -> { if (st == BluetoothGatt.GATT_SUCCESS && now == BluetoothProfile.STATE_CONNECTED) later(250, BleLink.this::prepare); else fail("Bağlantı kesildi (" + st + ")"); });
        }
        @Override public void onMtuChanged(BluetoothGatt g, int m, int st) { on(g, () -> { if (st == 0) mtu = m; discover(); }); }
        @Override public void onServicesDiscovered(BluetoothGatt g, int st) {
            on(g, () -> {
                BluetoothGattService s = g.getService(SVC);
                if (st != 0 || s == null) { fail("Mino servisi bulunamadı"); return; }
                cmd = s.getCharacteristic(CMD); cfg = s.getCharacteristic(CFG); live = s.getCharacteristic(LIVE); profile = s.getCharacteristic(PROFILE); auth=s.getCharacteristic(AUTH);otaCmd=s.getCharacteristic(OTA_CMD);otaStatus=s.getCharacteristic(OTA_STATUS);
                if(cmd==null||cfg==null||live==null||auth==null||mtu<115){fail("Güvenli eşleştirme için robotun v0.9.5 yazılımını ve Bluetooth MTU desteğini kontrol et.");return;}
                if(!g.readCharacteristic(auth))fail("Robot kimliği okunamadı");
            });
        }
        @Override public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int st) { on(g, () -> { if (!authAnswer || !CCCD.equals(d.getUuid()) || st != 0) { fail("Canlı yayın açılamadı (" + st + ")"); return; } isReady = true; pairing=false;code="";key="";expected="";out.ready(mtu); }); }
        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) { if (Build.VERSION.SDK_INT < 33) { byte[] v = c.getValue(); if (v != null && isReady && LIVE.equals(c.getUuid())) { byte[] k = v.clone(); on(g, () -> out.packet(k)); } } }
        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v) { if(LIVE.equals(c.getUuid())) { byte[] copy=v.clone();on(g, () -> {if(isReady)out.packet(copy);}); } }
        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int st) {
            on(g, () -> { if(AUTH.equals(c.getUuid())&&authWriting){authWriting=false;if(st!=0){fail("Güvenli yazma başarısız.");return;}authAnswer=true;authReads=0;later(300,BleLink.this::readAuth);return;} if(busy&&OTA_CMD.equals(c.getUuid())&&otaWrite!=null){var cb=otaWrite;otaWrite=null;done();cb.accept(st==0);return;} if(!busy||!CMD.equals(c.getUuid())||(writing<0&&afterWrite==null))return; int w = writing; writing = -1; Runnable r = afterWrite; afterWrite = null; if (r != null) {r.run();return;} else if (w >= 0) out.written(w, st == 0, st); done(); });
        }
        @Override public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, int st) { if (Build.VERSION.SDK_INT < 33) { byte[] v = c.getValue(); finishRead(g, c, v == null ? null : v.clone(), st); } }
        @Override public void onCharacteristicRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v, int st) { finishRead(g, c, v, st); }
        private void finishRead(BluetoothGatt g, BluetoothGattCharacteristic c, byte[] v, int st) { on(g, () -> {
            if(AUTH.equals(c.getUuid())&&!isReady){handleAuthRead(st,v);return;}
            if(!busy||reading==null||!reading.equals(c.getUuid()))return;
            boolean ok=st==0&&v!=null;String text=v==null?"":new String(v,StandardCharsets.UTF_8);
            if(OTA_STATUS.equals(reading)&&otaRead!=null){var cb=otaRead;otaRead=null;reading=null;done();cb.accept(ok,text);return;}
            if(PROFILE.equals(reading))out.profile(profileReadId,ok,text);else out.read(ok,text);
            reading=null;profileReadId=-1;done();
        }); }
    };

    private void readAuth(){if(gatt==null||auth==null||!gatt.readCharacteristic(auth))fail("Kimlik yanıtı alınamadı.");}
    private void handleAuthRead(int st,byte[] bytes){
        if(st!=0||bytes==null){fail("Şifreli robot doğrulaması başarısız.");return;}
        String val=new String(bytes,StandardCharsets.US_ASCII);
        try{
            if(authAnswer){
                if(val.equals("OK|"+expected)&&PairStore.equal(val.substring(3),expected)){
                    if(pairing&&!owners.save(new PairStore.Owner(target,device.getAddress(),key))){fail("Güvenli kayıt başarısız: yeniden eşleştir.");return;}
                    enableLive();return;
                }
                if(val.startsWith("M1|")&&++authReads<8){later(300,this::readAuth);return;}
                fail("Kod süresi dolmuş, robot kimliği farklı veya erişim iptal edilmiş. Yeniden eşleştir.");return;
            }
            String[] a=val.split("\\|",-1);
            if(a.length!=3||!a[0].equals("M1")||!a[1].equals(target)||!a[2].matches("[0-9a-f]{32}")){fail("Robot kimliği doğrulanamadı.");return;}
            if(!pairing&&(saved==null||!device.getAddress().equalsIgnoreCase(saved.address))){fail("Kayıtlı Mino değil.");return;}
            serverNonce=a[2];clientNonce=PairStore.randomHex(16);key=pairing?PairStore.randomHex(32):saved.key;
            expected=PairStore.proof(key,"robot",target,serverNonce,clientNonce);
            String request=pairing?"P|"+code+"|"+key+"|"+clientNonce:"A|"+clientNonce+"|"+PairStore.proof(key,"phone",target,serverNonce,clientNonce);
            byte[] data=request.getBytes(StandardCharsets.US_ASCII);authWriting=true;
            if(data.length>mtu-3||!putTo(auth,data)){authWriting=false;fail("Güvenli eşleştirme isteği gönderilemedi.");}
        }catch(Exception e){fail("Güvenli eşleştirme tamamlanamadı.");}
    }
    private void enableLive(){
        BluetoothGattDescriptor d=live.getDescriptor(CCCD);
        if(d==null||!gatt.setCharacteristicNotification(live,true)){fail("Canlı yayın açılamadı");return;}
        boolean ok;
        if(Build.VERSION.SDK_INT>=33)ok=gatt.writeDescriptor(d,BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)==BluetoothStatusCodes.SUCCESS;
        else{d.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);ok=gatt.writeDescriptor(d);}
        if(!ok)fail("Canlı yayın açılamadı");
    }
    private boolean putTo(BluetoothGattCharacteristic c,byte[] data){
        if(Build.VERSION.SDK_INT>=33)return gatt.writeCharacteristic(c,data,BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)==BluetoothStatusCodes.SUCCESS;
        c.setWriteType(BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT);c.setValue(data);return gatt.writeCharacteristic(c);
    }

    private boolean run(Runnable op) { if(ops.size()>=12||leavingNow)return false;ops.add(op);next();return true; }
    private void next() {
        if(busy||gatt==null||ops.isEmpty())return;
        busy=true;int token=watchdog.start();
        later(4500,()->{if(watchdog.current(token))fail("Bluetooth işlemi zaman aşımına uğradı");});
        try{ops.poll().run();}catch(Exception e){fail("Bluetooth işlemi başlatılamadı");}
    }
    private void done(){watchdog.finish();busy=false;next();}
    private boolean put(byte[] data) {
        return putTo(cmd,data);
    }
    int otaMtu(){return Math.min(244,mtu-3);}
    boolean otaAvailable(){return isReady&&otaCmd!=null&&otaStatus!=null&&otaMtu()>=126;}
    void otaRead(java.util.function.BiConsumer<Boolean,String> cb){
        if(!otaAvailable()||!run(()->{otaRead=cb;reading=OTA_STATUS;if(!gatt.readCharacteristic(otaStatus)){reading=null;otaRead=null;done();cb.accept(false,"");}}))cb.accept(false,"");
    }
    void otaWrite(byte[] data,java.util.function.Consumer<Boolean> cb){
        if(!otaAvailable()||data==null||data.length>otaMtu()||!run(()->{otaWrite=cb;if(!putTo(otaCmd,data)){otaWrite=null;done();cb.accept(false);}}))cb.accept(false);
    }
    void write(int id, String text) {
        byte[] data = text.getBytes(StandardCharsets.UTF_8);
        if (!isReady || data.length > Math.min(127, mtu - 3)) { out.written(id, false, -1); return; }   // robot komut siniri 127 bayt
        if(!run(() -> { writing = id; if (!put(data)) { writing = -1; out.written(id, false, -2); done(); } }))out.written(id,false,-3);
    }
    void read() {
        if(!isReady||!run(()->{reading=CFG;if(!gatt.readCharacteristic(cfg)){reading=null;out.read(false,"");done();}}))out.read(false,"");
    }
    void readProfile(int id) {
        if(!isReady||profile==null||!run(()->{reading=PROFILE;profileReadId=id;if(!gatt.readCharacteristic(profile)){reading=null;profileReadId=-1;out.profile(id,false,"");done();}}))out.profile(id,false,"");
    }
    /** Uygulamadan cikis: once robota "unlink" yazilir ki hemen beklemeye gecsin, sonra hat kapanir. Yanit gelmezse de 700 ms sonra kapanir. */
    void leave(String bye) {
        if (!isReady) { close(); return; }
        ops.clear(); leavingNow=true; main.removeCallbacks(leaving);main.postDelayed(leaving,700);
        ops.add(() -> { afterWrite=this::close; if(!put(bye.getBytes(StandardCharsets.UTF_8)))close(); });next();
    }
    private final Runnable leaving = this::close;
    private void fail(String why) { close(); out.state("closed", why); }
    void close() {
        epoch++;watchdog.finish();reading=null;profileReadId=-1;leavingNow=false;main.removeCallbacks(leaving); stopScan(); ops.clear(); busy = discovering = searched = isReady = false; writing = -1; afterWrite = null; mtu = 23; cmd = cfg = live = profile = auth = otaCmd = otaStatus = null;pairing=authWriting=authAnswer=false;target=code=key=expected=serverNonce=clientNonce="";saved=null;authReads=0;
        var readCb=otaRead;var writeCb=otaWrite;otaRead=null;otaWrite=null;if(readCb!=null)readCb.accept(false,"");if(writeCb!=null)writeCb.accept(false);
        BluetoothGatt g = gatt; gatt = null; if (g != null) try { g.disconnect(); g.close(); } catch (Exception ignored) { }
    }
    void destroy() { close(); if (receiver) try { ctx.unregisterReceiver(bonds); } catch (Exception ignored) { } receiver = false; }
}
