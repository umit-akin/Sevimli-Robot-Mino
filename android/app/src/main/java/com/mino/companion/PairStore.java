package com.mino.companion;

import android.content.Context;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.util.Base64;
import java.nio.charset.StandardCharsets;
import java.security.KeyStore;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.Locale;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.Mac;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;
import javax.crypto.spec.SecretKeySpec;

/** One robot per app installation; credential never enters JS/localStorage or Bluetooth advertisements. */
final class PairStore {
    private static final String ALIAS="mino-owner-v1";
    private final Context ctx;
    PairStore(Context c){ctx=c;}
    static final class Owner {
        final String id,address,key;
        Owner(String i,String a,String k){id=i;address=a;key=k;}
    }
    private SecretKey encryptionKey() throws Exception{
        KeyStore ks=KeyStore.getInstance("AndroidKeyStore");ks.load(null);
        if(ks.containsAlias(ALIAS))return (SecretKey)ks.getKey(ALIAS,null);
        KeyGenerator kg=KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES,"AndroidKeyStore");
        kg.init(new KeyGenParameterSpec.Builder(ALIAS,KeyProperties.PURPOSE_ENCRYPT|KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE).build());
        return kg.generateKey();
    }
    boolean save(Owner o){
        try{
            Cipher c=Cipher.getInstance("AES/GCM/NoPadding");c.init(Cipher.ENCRYPT_MODE,encryptionKey());
            byte[] enc=c.doFinal((o.id+"|"+o.address+"|"+o.key).getBytes(StandardCharsets.US_ASCII));
            return ctx.getSharedPreferences("mino-owner",Context.MODE_PRIVATE).edit()
                .putString("iv",Base64.encodeToString(c.getIV(),Base64.NO_WRAP)).putString("owner",Base64.encodeToString(enc,Base64.NO_WRAP)).commit();
        }catch(Exception e){return false;}
    }
    Owner load(){
        try{
            android.content.SharedPreferences p=ctx.getSharedPreferences("mino-owner",Context.MODE_PRIVATE);
            String v=p.getString("owner","");if(v.isEmpty())return null;
            Cipher c=Cipher.getInstance("AES/GCM/NoPadding");c.init(Cipher.DECRYPT_MODE,encryptionKey(),new GCMParameterSpec(128,Base64.decode(p.getString("iv",""),Base64.NO_WRAP)));
            String[] a=new String(c.doFinal(Base64.decode(v,Base64.NO_WRAP)),StandardCharsets.US_ASCII).split("\\|",-1);
            if(a.length!=3||!a[0].matches("[0-9a-f]{12}")||!a[1].matches("(?i)([0-9a-f]{2}:){5}[0-9a-f]{2}")||!a[2].matches("[0-9a-f]{64}"))return null;
            return new Owner(a[0],a[1],a[2]);
        }catch(Exception e){return null;}
    }
    static String randomHex(int n){byte[] b=new byte[n];new SecureRandom().nextBytes(b);return hex(b);}
    static String hex(byte[] b){StringBuilder s=new StringBuilder(b.length*2);for(byte v:b)s.append(Character.forDigit((v>>4)&15,16)).append(Character.forDigit(v&15,16));return s.toString();}
    static String proof(String key,String role,String id,String server,String client)throws Exception{
        Mac m=Mac.getInstance("HmacSHA256");m.init(new SecretKeySpec(key.getBytes(StandardCharsets.US_ASCII),"HmacSHA256"));
        return hex(m.doFinal(("MINO1|"+role+"|"+id+"|"+server+"|"+client).getBytes(StandardCharsets.US_ASCII)));
    }
    static boolean equal(String a,String b){return a!=null&&b!=null&&MessageDigest.isEqual(a.getBytes(StandardCharsets.US_ASCII),b.getBytes(StandardCharsets.US_ASCII));}
}
