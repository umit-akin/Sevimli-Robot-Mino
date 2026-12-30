package com.mino.companion;

import android.app.Activity;
import android.content.ClipData;
import android.content.Intent;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;
import java.io.*;
import java.net.*;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.*;

final class UpdateDownload {
    interface Listener {void event(int id,String state,int percent,String message);}
    private final Activity activity;
    private final Listener listener;
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private boolean busy=false;private int readyId=-1;private volatile boolean closed;
    UpdateDownload(Activity a,Listener l){activity=a;listener=l;}
    private void send(int id,String state,int percent,String message){
        activity.runOnUiThread(()->{if(!closed)listener.event(id,state,percent,message);});
    }
    private File verified(){return new File(activity.getCacheDir(),UpdateProvider.APK);}
    void start(int id,String link,long size,String digest){
        if(busy){send(id,"error",-1,"Başka bir APK indiriliyor.");return;}
        final URL url;
        try{url=UpdatePolicy.first(link);UpdatePolicy.metadata(size,digest);}catch(Exception e){send(id,"error",-1,e.getMessage());return;}
        busy=true;readyId=-1;verified().delete();
        worker.execute(()->{
            File tmp=null;
            try{
                tmp=File.createTempFile("mino-partial-", ".apk", activity.getCacheDir());
                download(url,size,digest,tmp,id);
                validateApk(tmp,url);
                if(closed||!tmp.renameTo(verified()))throw new IOException("APK kaydedilemedi.");
                activity.runOnUiThread(()->{if(!closed){busy=false;readyId=id;listener.event(id,"ready",100,"");}});
            }catch(Exception e){if(tmp!=null)tmp.delete();
                activity.runOnUiThread(()->{if(!closed){busy=false;listener.event(id,"error",-1,"İndirme veya doğrulama başarısız: "+(e instanceof IOException?e.getMessage():"APK doğrulanamadı."));}});
            }
        });
    }
    private void download(URL url,long expected,String digest,File tmp,int id)throws Exception{
        HttpURLConnection c=null;long deadline=System.nanoTime()+TimeUnit.SECONDS.toNanos(175);
        try{
            for(int redirects=0;;redirects++){
                if(closed||System.nanoTime()>deadline)throw new IOException("Zaman aşımı.");
                c=(HttpURLConnection)url.openConnection();c.setInstanceFollowRedirects(false);c.setUseCaches(false);c.setConnectTimeout(12000);c.setReadTimeout(15000);c.setRequestProperty("User-Agent","Mino-Android-Updater");c.setRequestProperty("Accept","application/octet-stream");
                int code=c.getResponseCode();
                if(code==301||code==302||code==303||code==307||code==308){
                    if(redirects>=5)throw new IOException("Çok fazla yönlendirme.");
                    url=UpdatePolicy.redirect(url,c.getHeaderField("Location"));c.disconnect();c=null;continue;
                }
                if(code!=200)throw new IOException("GitHub indirme yanıtı: "+code);
                break;
            }
            long len=c.getContentLengthLong();if(len>0&&len!=expected)throw new IOException("APK boyutu uyuşmuyor.");
            MessageDigest hash=MessageDigest.getInstance("SHA-256");long count=0;int last=-1;
            try(InputStream in=c.getInputStream();OutputStream out=new FileOutputStream(tmp)){
                byte[] buf=new byte[16384];int n;
                while((n=in.read(buf))!=-1){
                    if(closed||System.nanoTime()>deadline)throw new IOException("Zaman aşımı.");
                    count+=n;if(count>expected||count>UpdatePolicy.MAX_SIZE)throw new IOException("APK boyutu sınırı aşıldı.");
                    hash.update(buf,0,n);out.write(buf,0,n);int percent=(int)(count*100/expected);
                    if(percent>=last+2){last=percent;send(id,"progress",percent,"");}
                }
            }
            if(count!=expected)throw new IOException("Eksik APK.");
            StringBuilder sum=new StringBuilder("sha256:");for(byte b:hash.digest())sum.append(String.format(Locale.ROOT,"%02x",b&255));
            if(!digest.isEmpty()&&!digest.equals(sum.toString()))throw new IOException("SHA-256 eşleşmedi.");
        }finally{if(c!=null)c.disconnect();}
    }
    @SuppressWarnings("deprecation")
    private void validateApk(File file,URL source)throws Exception{
        PackageManager pm=activity.getPackageManager();String name=activity.getPackageName();
        PackageInfo old=pm.getPackageInfo(name,PackageManager.GET_SIGNATURES);
        PackageInfo next=pm.getPackageArchiveInfo(file.getAbsolutePath(),PackageManager.GET_SIGNATURES);
        if(next==null||!name.equals(next.packageName))throw new IOException("APK Mino uygulamasına ait değil.");
        String tag=source.getPath().split("/")[5].replaceFirst("^[vV]","");
        if(!tag.equals(next.versionName))throw new IOException("APK sürümü GitHub etiketiyle uyuşmuyor.");
        if(version(next)<=version(old))throw new IOException("APK sürüm kodu yeni değil.");
        if(old.signatures==null||next.signatures==null||old.signatures.length==0||!new HashSet<Signature>(Arrays.asList(old.signatures)).equals(new HashSet<Signature>(Arrays.asList(next.signatures))))throw new IOException("APK imzası mevcut Mino ile eşleşmiyor.");
    }
    @SuppressWarnings("deprecation")
    private static long version(PackageInfo p){return Build.VERSION.SDK_INT>=28?p.getLongVersionCode():p.versionCode;}
    void install(int id){
        if(busy||readyId!=id||!verified().isFile()){send(id,"error",-1,"Önce güncellemeyi yeniden indir.");return;}
        try{
            if(!activity.getPackageManager().canRequestPackageInstalls()){
                activity.startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+activity.getPackageName())));
                send(id,"permission",-1,"");return;
            }
            Intent i=new Intent(Intent.ACTION_VIEW).setDataAndType(UpdateProvider.URI,"application/vnd.android.package-archive");
            i.setClipData(ClipData.newRawUri("Mino APK",UpdateProvider.URI));i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
            activity.startActivity(i);send(id,"install",-1,"");
        }catch(Exception e){send(id,"error",-1,"Android kurulum ekranı açılamadı.");}
    }
    void openRelease(String tag){try{activity.startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(UpdatePolicy.releaseTag(tag))));}catch(Exception ignored){}}
    void close(){closed=true;worker.shutdownNow();}
}
