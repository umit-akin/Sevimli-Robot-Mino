package com.mino.companion;
import java.io.IOException;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
/** Network boundary for local robot commands and optional HTTPS services. No I/O. */
final class NetPolicy {
    static final int MAX_BODY = 16384, MAX_RESPONSE = 65536, MAX_BEARER = 4096;
    static boolean privateIP(String h) {
        String[] a = h.split("\\.", -1);
        if (a.length != 4) return false;
        int[] n = new int[4];
        for (int i = 0; i < 4; i++) {
            if (!a[i].matches("0|[1-9][0-9]{0,2}")) return false;
            n[i] = Integer.parseInt(a[i]); if (n[i] > 255) return false;
        }
        return n[0] == 10 || n[0] == 192 && n[1] == 168 || n[0] == 172 && n[1] >= 16 && n[1] <= 31;
    }
    static URL validate(String url,String method,String type,String body,String bearer,int timeout) throws IOException {
        if(url==null||url.length()>2048||url.chars().anyMatch(x->x<32||x==127))throw new IOException("Geçersiz adres");
        URL u=new URL(url);String scheme=u.getProtocol();
        boolean https="https".equals(scheme);
        if(!https&&!("http".equals(scheme)&&privateIP(u.getHost())))throw new IOException("HTTPS veya yerel IPv4 gerekli");
        if(u.getHost().isEmpty()||u.getUserInfo()!=null||u.getPort()==0||u.getPort()>65535)throw new IOException("Geçersiz adres veya port");
        String verb=method==null?"":method.toUpperCase(Locale.ROOT);
        if(!"GET".equals(verb)&&!"POST".equals(verb))throw new IOException("Geçersiz istek türü");
        if(timeout<500||timeout>30000)throw new IOException("Geçersiz zaman aşımı");
        if(body!=null&&(!"POST".equals(verb)||body.getBytes(StandardCharsets.UTF_8).length>MAX_BODY||
                !("application/json".equals(type)||"application/x-www-form-urlencoded".equals(type))))throw new IOException("Geçersiz istek içeriği");
        if(bearer==null)throw new IOException("Geçersiz anahtar");
        if(!bearer.isEmpty()&&(!https||bearer.length()>MAX_BEARER||!bearer.matches("[\\x21-\\x7E]+")))throw new IOException("Erişim anahtarı yalnız güvenli HTTPS ile gönderilir");
        return u;
    }
}
