package com.mino.companion;
import java.nio.*;
import java.security.*;
import java.util.*;
import java.net.*;
final class TestFirmwarePolicy {
    static void require(boolean b){if(!b)throw new AssertionError();}
    interface Checked{void run() throws Exception;}
    static void reject(Checked c)throws Exception{try{c.run();}catch(Exception e){return;}throw new AssertionError("invalid accepted");}
    public static void main(String[] args)throws Exception{
        FirmwarePolicy.Status s=FirmwarePolicy.status("M1|9006|1234abcd|1966080|I|0|-");
        int target=9007;
        String url=UpdatePolicy.RELEASES+"/download/v0.9.7/Mino-C3-v0.9.7-ota-1234abcd.mino",digest="sha256:"+"a".repeat(64);
        require(FirmwarePolicy.code("v0.9.7")==target);
        require(FirmwarePolicy.first(url,s,65600,digest).toString().equals(url));
        reject(()->FirmwarePolicy.first(url,s,65600,"bad"));reject(()->FirmwarePolicy.first(url.replace("1234abcd","aaaaaaaa"),s,65600,digest));
        reject(()->FirmwarePolicy.first(url.replace("0.9.7","0.9.6"),s,65600,digest));
        reject(()->FirmwarePolicy.first(url,FirmwarePolicy.status("M1|9006|1234abcd|1966080|D|0|declined"),65600,digest));
        reject(()->FirmwarePolicy.redirect(new URL(url),"http://release-assets.githubusercontent.com/foo"));
        reject(()->FirmwarePolicy.redirect(new URL(url),"https://example.com/foo"));
        require(FirmwarePolicy.redirect(new URL(url),"https://release-assets.githubusercontent.com/foo").getHost().equals("release-assets.githubusercontent.com"));
        byte[] image=new byte[65536];image[0]=(byte)0xe9;byte[] hash=MessageDigest.getInstance("SHA-256").digest(image);
        ByteBuffer f=ByteBuffer.allocate(53+8+image.length).order(ByteOrder.LITTLE_ENDIAN);
        f.put("MINOOTA1".getBytes(java.nio.charset.StandardCharsets.US_ASCII)).putInt(target).putInt(0x1234abcd).putInt(image.length).put(hash).put((byte)8).put(new byte[8]).put(image);
        byte[] bytes=f.array();FirmwarePolicy.Image i=FirmwarePolicy.parse(bytes,s,target);
        require(i.begin[0]==1&&i.begin.length==54&&i.size==65536);
        byte[] chunk=i.chunk(0,244);require(chunk.length==244&&chunk[0]==2&&chunk[5]==(byte)0xe9);
        byte[] corrupt=bytes.clone();corrupt[corrupt.length-1]^=1;reject(()->FirmwarePolicy.parse(corrupt,s,target));
        reject(()->FirmwarePolicy.parse(bytes,s,target+1));reject(()->FirmwarePolicy.parse(Arrays.copyOf(bytes,100),s,target));
        reject(()->FirmwarePolicy.status("M1|a|1234abcd|1966080|I|0|-"));
        System.out.println("GECTI OTA Java: status, GitHub URL, redirect, hardware/version/denial, file integrity, frame");
    }
}
