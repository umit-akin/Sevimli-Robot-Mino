package com.mino.companion;
import java.io.*;
import java.util.*;

final class TestProfileBackup {
    private static void require(boolean ok){if(!ok)throw new AssertionError();}
    interface Checked {void run()throws Exception;}
    private static void reject(Checked c)throws Exception{try{c.run();}catch(Exception e){return;}throw new AssertionError("bad backup accepted");}
    static String profile(int version){byte[] b=new byte[version==1?78:90];b[0]=(byte)version;b[1]='M';for(int i=50;i<58;i++)b[i]=60;return Base64.getUrlEncoder().withoutPadding().encodeToString(b);}
    public static void main(String[] args)throws Exception{
        char[] password="a sufficiently long backup password".toCharArray(), wrong="incorrect backup password".toCharArray();
        String v1=profile(1),v2=profile(2);
        for(String v:new String[]{v1,v2}){
            byte[] a=ProfileBackup.encrypt(v,password),b=ProfileBackup.encrypt(v,password);
            require(!Arrays.equals(a,b));require(a.length<=ProfileBackup.MAX_BYTES);
            require(Arrays.equals(a,ProfileBackup.readBounded(new ByteArrayInputStream(a))));
            require(ProfileBackup.decrypt(a,password).equals(v));
            reject(()->ProfileBackup.decrypt(a,wrong));
            byte[] corrupt=a.clone();corrupt[corrupt.length-1]^=1;reject(()->ProfileBackup.decrypt(corrupt,password));
            byte[] badVersion=a.clone();badVersion[0]='X';reject(()->ProfileBackup.decrypt(badVersion,password));
            reject(()->ProfileBackup.decrypt(Arrays.copyOf(a,a.length-1),password));
        }
        reject(()->ProfileBackup.encrypt("not a profile",password));
        reject(()->ProfileBackup.encrypt(v2,"short".toCharArray()));
        reject(()->ProfileBackup.readBounded(new ByteArrayInputStream(new byte[ProfileBackup.MAX_BYTES+1])));
        System.out.println("GECTI şifreli profil yedeği: AES-GCM/PBKDF2 v1/v2, rastgele salt/nonce, yanlış parola, başlık, bozulma ve boyut reddi");
    }
}
