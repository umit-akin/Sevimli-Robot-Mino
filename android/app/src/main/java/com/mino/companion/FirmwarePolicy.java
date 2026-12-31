package com.mino.companion;
import java.io.*;
import java.net.URL;
import java.nio.*;
import java.security.MessageDigest;
import java.util.*;
/** The OTA transport file is a signed manifest followed by an ESP32-C3 app image. */
final class FirmwarePolicy {
    static final int MAX_IMAGE=0x1e0000, MAX_FILE=MAX_IMAGE+160;
    static final class Status {
        final int version,capacity,offset; final String profile,phase,error;
        Status(int v,String p,int c,String h,int o,String e){version=v;profile=p;capacity=c;phase=h;offset=o;error=e;}
    }
    static Status status(String raw)throws IOException{
        try{
            String[] s=raw.split("\\|",-1);
            if(s.length!=7||!s[0].equals("M1")||!s[1].matches("[0-9]{1,9}")||!s[2].matches("[0-9a-f]{8}")||!s[3].matches("[0-9]{1,8}")||!s[4].matches("[IAREVCD]")||!s[5].matches("[0-9]{1,8}")||!s[6].matches("[-a-z]{1,12}"))throw new Exception();
            int v=Integer.parseInt(s[1]),c=Integer.parseInt(s[3]),o=Integer.parseInt(s[5]);if(c<0||c>0x400000||o<0||o>MAX_IMAGE)throw new Exception();
            return new Status(v,s[2],c,s[4],o,s[6]);
        }catch(Exception e){throw new IOException("Robot OTA bilgisi geçersiz.");}
    }
    static int code(String tag)throws IOException{
        if(tag==null||!tag.matches("[vV]?[0-9]{1,3}\\.[0-9]{1,3}\\.[0-9]{1,3}"))throw new IOException("Sürüm geçersiz.");
        String[] p=tag.replaceFirst("^[vV]","").split("\\.");return Integer.parseInt(p[0])*1000000+Integer.parseInt(p[1])*1000+Integer.parseInt(p[2]);
    }
    static URL first(String link,Status robot,long size,String digest)throws IOException{
        String prefix=UpdatePolicy.RELEASES+"/download/";
        if(link==null||!link.startsWith(prefix)||digest==null||!digest.matches("sha256:[0-9a-f]{64}")||size<65536||size>MAX_FILE||robot.capacity==0||robot.phase.equals("D"))throw new IOException("OTA dosyası veya SHA-256 eksik.");
        String[] p=link.substring(prefix.length()).split("/",-1);
        if(p.length!=2||code(p[0])<=robot.version||!p[1].equals("Mino-C3-"+p[0]+"-ota-"+robot.profile+".mino"))throw new IOException("Robot sürümü veya donanım profili uyuşmuyor.");
        return new URL(link);
    }
    static URL redirect(URL from,String location)throws IOException{
        if(location==null)throw new IOException("Yönlendirme yok.");URL u=new URL(from,location);
        if(!"https".equals(u.getProtocol())||u.getUserInfo()!=null||(u.getPort()!=-1&&u.getPort()!=443)||u.getRef()!=null)throw new IOException("Güvensiz yönlendirme.");
        if("github.com".equalsIgnoreCase(u.getHost())){if(!u.toExternalForm().equals(from.toExternalForm()))throw new IOException("Farklı GitHub dosyası.");return u;}
        if(!Arrays.asList("release-assets.githubusercontent.com","objects.githubusercontent.com","github-releases.githubusercontent.com").contains(u.getHost().toLowerCase(Locale.ROOT)))throw new IOException("Güvenilmeyen indirme sunucusu.");
        return u;
    }
    static final class Image {
        final int version,size,start;final byte[] begin,bytes;
        Image(int v,int s,int start,byte[] begin,byte[] bytes){version=v;size=s;this.start=start;this.begin=begin;this.bytes=bytes;}
        byte[] chunk(int offset,int mtu){int n=Math.min(size-offset,mtu-5);ByteBuffer b=ByteBuffer.allocate(n+5).order(ByteOrder.LITTLE_ENDIAN);b.put((byte)2).putInt(offset).put(bytes,start+offset,n);return b.array();}
    }
    static Image parse(byte[] bytes,Status robot,int target)throws Exception{
        if(bytes.length<54||bytes.length>MAX_FILE||!Arrays.equals(Arrays.copyOf(bytes,8),"MINOOTA1".getBytes(java.nio.charset.StandardCharsets.US_ASCII)))throw new IOException("OTA başlığı geçersiz.");
        ByteBuffer b=ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);b.position(8);int v=b.getInt(),p=b.getInt(),n=b.getInt();byte[] hash=new byte[32];b.get(hash);int sig=b.get()&255;int start=b.position()+sig;
        if(v!=target||v<=robot.version||!String.format(Locale.ROOT,"%08x",p).equals(robot.profile)||n<65536||n>MAX_IMAGE||n>robot.capacity||sig<8||sig>80||start>bytes.length||bytes.length-start!=n||bytes[start]!=(byte)0xe9)throw new IOException("OTA donanım, boyut veya sürüm uyuşmazlığı.");
        MessageDigest md=MessageDigest.getInstance("SHA-256");md.update(bytes,start,n);if(!MessageDigest.isEqual(hash,md.digest()))throw new IOException("Robot imaj sağlama toplamı uyuşmuyor.");
        byte[] begin=new byte[start-7];begin[0]=1;System.arraycopy(bytes,8,begin,1,start-8);return new Image(v,n,start,begin,bytes);
    }
}
