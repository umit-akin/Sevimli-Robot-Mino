package com.mino.companion;
import java.net.URL;
import java.io.IOException;
final class TestUpdatePolicy {
    interface Run {void run()throws Exception;}
    static int count;
    static void reject(Run x)throws Exception{try{x.run();throw new AssertionError("Accepted invalid input");}catch(IOException ok){count++;}}
    static void accept(Run x)throws Exception{x.run();count++;}
    public static void main(String[] args)throws Exception{
        String good=UpdatePolicy.RELEASES+"/download/v0.9.3/Mino-Apk-Android-v0.9.3.apk";
        accept(()->UpdatePolicy.first(good));
        reject(()->UpdatePolicy.first(good.replace("github.com","github.com.evil")));
        reject(()->UpdatePolicy.first(good.replace("umit-akin","other")));
        reject(()->UpdatePolicy.first(good+"?query=true"));
        reject(()->UpdatePolicy.first(good.replace(".apk",".bin")));
        reject(()->UpdatePolicy.first(good.replace("v0.9.3","../../test")));
        URL source=UpdatePolicy.first(good);
        accept(()->UpdatePolicy.redirect(source,"https://release-assets.githubusercontent.com/x?token=opaque"));
        accept(()->UpdatePolicy.redirect(source,"https://objects.githubusercontent.com/x"));
        reject(()->UpdatePolicy.redirect(source,"https://release-assets.githubusercontent.com.evil/x"));
        reject(()->UpdatePolicy.redirect(source,"http://release-assets.githubusercontent.com/x"));
        reject(()->UpdatePolicy.redirect(source,"https://x@release-assets.githubusercontent.com/x"));
        reject(()->UpdatePolicy.redirect(source,"https://release-assets.githubusercontent.com:8080/x"));
        reject(()->UpdatePolicy.redirect(source,"https://github.com/unknown/repo/releases/download/v1.0.0/a.apk"));
        accept(()->UpdatePolicy.metadata(1024,""));
        accept(()->UpdatePolicy.metadata(1024,"sha256:"+"a".repeat(64)));
        reject(()->UpdatePolicy.metadata(0,""));
        reject(()->UpdatePolicy.metadata(UpdatePolicy.MAX_SIZE+1,""));
        reject(()->UpdatePolicy.metadata(1024,"sha256:bad"));
        accept(()->UpdatePolicy.releaseTag("v0.9.3"));
        reject(()->UpdatePolicy.releaseTag("v0.9.3/../x"));
        System.out.println("GECTI "+count+"/"+count+" update policy checks");
    }
}
