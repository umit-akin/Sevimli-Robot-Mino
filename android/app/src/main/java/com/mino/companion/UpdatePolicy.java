package com.mino.companion;

import java.net.URL;
import java.io.IOException;

/** Only published APKs from Mino's exact GitHub repository may start a download. */
final class UpdatePolicy {
    static final String RELEASES = "https://github.com/umit-akin/Sevimli-Robot-Mino/releases";
    static final long MAX_SIZE = 100L * 1024 * 1024;
    static final String TAG = "[vV]?(0|[1-9][0-9]{0,5})\\.(0|[1-9][0-9]{0,5})\\.(0|[1-9][0-9]{0,5})";
    static URL first(String value) throws IOException {
        String prefix = RELEASES + "/download/";
        if(value==null||!value.startsWith(prefix)||!value.substring(prefix.length()).matches(TAG+"/[A-Za-z0-9][A-Za-z0-9._-]{0,180}\\.[aA][pP][kK]"))
            throw new IOException("Geçersiz GitHub APK adresi.");
        return new URL(value);
    }
    static URL redirect(URL from, String location) throws IOException {
        if(location==null)throw new IOException("Geçersiz indirme yönlendirmesi.");
        URL u=new URL(from,location);
        if(!"https".equals(u.getProtocol())||u.getUserInfo()!=null||(u.getPort()!=-1&&u.getPort()!=443)||u.getRef()!=null)throw new IOException("Güvensiz yönlendirme reddedildi.");
        String host=u.getHost();
        if("github.com".equalsIgnoreCase(host))return first(u.toExternalForm());
        if(!("release-assets.githubusercontent.com".equalsIgnoreCase(host)||"objects.githubusercontent.com".equalsIgnoreCase(host)||"github-releases.githubusercontent.com".equalsIgnoreCase(host)))
            throw new IOException("Bilinmeyen GitHub indirme sunucusu.");
        return u;
    }
    static void metadata(long size,String digest) throws IOException {
        if(size<=0||size>MAX_SIZE||digest==null||!(digest.isEmpty()||digest.matches("sha256:[0-9a-f]{64}")))throw new IOException("APK boyutu veya sağlama toplamı geçersiz.");
    }
    static String releaseTag(String tag) throws IOException {
        if(tag==null||!tag.matches(TAG))throw new IOException("Sürüm etiketi geçersiz.");
        return RELEASES+"/tag/"+tag;
    }
}
