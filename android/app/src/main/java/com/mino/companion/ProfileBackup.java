package com.mino.companion;

import javax.crypto.Cipher;
import javax.crypto.SecretKeyFactory;
import javax.crypto.spec.GCMParameterSpec;
import javax.crypto.spec.PBEKeySpec;
import javax.crypto.spec.SecretKeySpec;
import java.nio.charset.StandardCharsets;
import java.security.SecureRandom;
import java.io.*;
import java.util.Arrays;
import java.util.Base64;

/** Versioned portable profile only. No Bluetooth pairing, Wi-Fi, service keys or voice models.
 * The authenticated encrypted file can be opened only with its user-supplied passphrase.
 * Profile semantics are additionally checked by the existing WebView profile decoder. */
final class ProfileBackup {
    private static final byte[] MAGIC="MINOPRF1".getBytes(StandardCharsets.US_ASCII);
    private static final int SALT=16, NONCE=12, TAG=16, PREFIX=MAGIC.length+SALT+NONCE;
    private static final int ITERATIONS=210000;
    static final int MAX_BYTES=PREFIX+120+TAG;
    static boolean transportValid(String wire){
        if(wire==null||!wire.matches("(?:[A-Za-z0-9_-]{104}|[A-Za-z0-9_-]{120})"))return false;
        try{byte[] b=Base64.getUrlDecoder().decode(wire);return (b.length==78&&b[0]==1)||(b.length==90&&b[0]==2);}catch(IllegalArgumentException e){return false;}
    }
    private static Cipher cipher(int mode,char[] password,byte[] salt,byte[] nonce)throws Exception{
        if(password==null||password.length<12||password.length>128)throw new IOException("Yedek parolası 12–128 karakter olmalı.");
        PBEKeySpec spec=new PBEKeySpec(password,salt,ITERATIONS,256);byte[] key=null;
        try{key=SecretKeyFactory.getInstance("PBKDF2WithHmacSHA256").generateSecret(spec).getEncoded();
            Cipher c=Cipher.getInstance("AES/GCM/NoPadding");c.init(mode,new SecretKeySpec(key,"AES"),new GCMParameterSpec(TAG*8,nonce));c.updateAAD(MAGIC);return c;
        }finally{spec.clearPassword();if(key!=null)Arrays.fill(key,(byte)0);}
    }
    static byte[] encrypt(String wire,char[] password)throws Exception{
        if(!transportValid(wire))throw new IOException("Geçersiz taşınabilir profil.");
        byte[] salt=new byte[SALT],nonce=new byte[NONCE];SecureRandom rng=new SecureRandom();rng.nextBytes(salt);rng.nextBytes(nonce);
        byte[] plain=wire.getBytes(StandardCharsets.US_ASCII);
        try{byte[] encrypted=cipher(Cipher.ENCRYPT_MODE,password,salt,nonce).doFinal(plain);ByteArrayOutputStream out=new ByteArrayOutputStream(MAX_BYTES);out.write(MAGIC);out.write(salt);out.write(nonce);out.write(encrypted);return out.toByteArray();}
        finally{Arrays.fill(plain,(byte)0);}
    }
    static String decrypt(byte[] data,char[] password)throws Exception{
        if(data==null||(data.length!=PREFIX+104+TAG&&data.length!=MAX_BYTES)||!Arrays.equals(MAGIC,Arrays.copyOf(data,MAGIC.length)))throw new IOException("Yedek biçimi veya sürümü desteklenmiyor.");
        byte[] salt=Arrays.copyOfRange(data,MAGIC.length,MAGIC.length+SALT),nonce=Arrays.copyOfRange(data,MAGIC.length+SALT,PREFIX);
        byte[] plain=cipher(Cipher.DECRYPT_MODE,password,salt,nonce).doFinal(data,PREFIX,data.length-PREFIX);
        try{String wire=new String(plain,StandardCharsets.US_ASCII);if(!transportValid(wire))throw new IOException("Profil sürümü geçersiz.");return wire;}
        finally{Arrays.fill(plain,(byte)0);}
    }
    static byte[] readBounded(InputStream input)throws IOException{
        ByteArrayOutputStream out=new ByteArrayOutputStream(MAX_BYTES);byte[] b=new byte[MAX_BYTES+1];int n;
        while((n=input.read(b))!=-1){if(out.size()+n>MAX_BYTES||n==0)throw new IOException("Yedek boyutu geçersiz.");out.write(b,0,n);}
        return out.toByteArray();
    }
}
