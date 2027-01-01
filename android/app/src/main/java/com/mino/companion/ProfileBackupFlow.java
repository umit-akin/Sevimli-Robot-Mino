package com.mino.companion;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.widget.EditText;
import android.widget.LinearLayout;
import java.io.*;
import java.util.Arrays;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** SAF picker with explicit export/import consent; passphrase never enters the web bridge or preferences. */
final class ProfileBackupFlow {
    private static final int CREATE=74, OPEN=75;
    interface Listener{void event(String state,String message,String wire);}
    private final Activity a;private final Listener listener;private final Handler main=new Handler(Looper.getMainLooper());
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private boolean busy,closed;
    private byte[] pendingExport;
    ProfileBackupFlow(Activity activity,Listener listener){a=activity;this.listener=listener;}
    boolean busy(){return busy;}
    void exportProfile(String wire){
        if(busy||closed)return;
        if(!ProfileBackup.transportValid(wire)){listener.event("error","Geçerli bir taşınabilir profil bulunamadı.",null);return;}
        busy=true;askPassword(true,password->{
            worker.execute(()->{try{byte[] bytes=ProfileBackup.encrypt(wire,password);main.post(()->{if(closed)return;pendingExport=bytes;picker(true);});}catch(Exception e){main.post(()->finish("error","Şifreli yedek oluşturulamadı.",null));}finally{Arrays.fill(password,'\0');}});
        });
    }
    void importProfile(){if(busy||closed)return;busy=true;picker(false);}
    private void picker(boolean export){
        try{Intent i=new Intent(export?Intent.ACTION_CREATE_DOCUMENT:Intent.ACTION_OPEN_DOCUMENT);i.addCategory(Intent.CATEGORY_OPENABLE);i.setType(export?"application/octet-stream":"*/*");if(export)i.putExtra(Intent.EXTRA_TITLE,"Mino-Profil.minobackup");a.startActivityForResult(i,export?CREATE:OPEN);}
        catch(Exception e){finish("error","Dosya seçici açılamadı.",null);}
    }
    boolean result(int req,int result,Intent data){
        if(req!=CREATE&&req!=OPEN)return false;
        if(!busy||closed)return true;
        if(result!=Activity.RESULT_OK||data==null||data.getData()==null){finish("cancel","Yedek işlemi iptal edildi.",null);return true;}
        Uri uri=data.getData();
        if(!"content".equals(uri.getScheme())){finish("error","Yalnız Android belge seçicisi kabul edilir.",null);return true;}
        if(req==CREATE){
            final byte[] bytes=pendingExport;pendingExport=null;
            worker.execute(()->{try(OutputStream out=a.getContentResolver().openOutputStream(uri,"wt")){if(out==null||bytes==null)throw new IOException();out.write(bytes);out.flush();}
                catch(Exception e){main.post(()->finish("error","Yedek dosyası yazılamadı. Eksik dosyayı sil.",null));return;}
                main.post(()->finish("saved","Şifreli taşınabilir profil yedeği kaydedildi.",null));});
        }else askPassword(false,password->{
            worker.execute(()->{try(InputStream in=a.getContentResolver().openInputStream(uri)){if(in==null)throw new IOException();String wire=ProfileBackup.decrypt(ProfileBackup.readBounded(in),password);main.post(()->finish("read","Yedek açıldı. Profili inceleyip açıkça onayla.",wire));}
                catch(Exception e){main.post(()->finish("error","Parola yanlış veya yedek bozuk/desteklenmiyor. Mevcut profil değişmedi.",null));}
                finally{Arrays.fill(password,'\0');}});
        });return true;
    }
    private interface PasswordReady{void accept(char[] password);}
    private void askPassword(boolean export,PasswordReady ready){
        EditText input=new EditText(a);input.setSingleLine(true);input.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_PASSWORD);
        input.setHint("En az 12 karakter");input.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(128)});
        EditText repeat=new EditText(a);repeat.setSingleLine(true);repeat.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_PASSWORD);repeat.setHint("Parolayı tekrar yaz");repeat.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(128)});
        LinearLayout fields=new LinearLayout(a);fields.setOrientation(LinearLayout.VERTICAL);int pad=(int)(20*a.getResources().getDisplayMetrics().density);fields.setPadding(pad,0,pad,0);fields.addView(input);if(export)fields.addView(repeat);
        AlertDialog dialog=new AlertDialog.Builder(a).setTitle(export?"Yedek parolası oluştur":"Yedek parolasını gir")
            .setMessage(export?"Profil adı ve kişilik verisi şifreli dosyaya kaydedilir. Parolayı unutursan yedeği geri açamazsın. Ağ/eşleştirme sırları ve ses modeli dahil değildir.":"Yalnız profil açılacak; mevcut kayıt henüz değiştirilmeyecek.")
            .setView(fields).setNegativeButton("Vazgeç",(d,w)->finish("cancel","Yedek işlemi iptal edildi.",null)).setPositiveButton(export?"Şifrele ve kaydet":"Yedeği aç",null).create();
        dialog.setOnCancelListener(d->finish("cancel","Yedek işlemi iptal edildi.",null));
        dialog.setOnDismissListener(d->{input.getText().clear();repeat.getText().clear();});dialog.show();
        dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{int n=input.length();if(n<12){input.setError("En az 12 karakter gerekli.");return;}if(export){boolean same=repeat.length()==n;for(int i=0;same&&i<n;i++)same=input.getText().charAt(i)==repeat.getText().charAt(i);if(!same){repeat.setError("Parolalar aynı değil.");return;}}char[] password=new char[n];input.getText().getChars(0,n,password,0);input.getText().clear();dialog.dismiss();ready.accept(password);});
    }
    private void finish(String state,String text,String wire){pendingExport=null;busy=false;if(!closed)listener.event(state,text,wire);}
    void close(){closed=true;pendingExport=null;worker.shutdownNow();}
}
