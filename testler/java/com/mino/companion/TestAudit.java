package com.mino.companion;
import java.io.IOException;
public class TestAudit {
    static int accepted=0,rejected=0;
    static void yes(String u,String method,String type,String body,String token,int time)throws Exception{NetPolicy.validate(u,method,type,body,token,time);accepted++;}
    static void no(String u,String method,String type,String body,String token,int time)throws Exception{try{NetPolicy.validate(u,method,type,body,token,time);}catch(IOException e){rejected++;return;}throw new AssertionError("Accepted "+u);}
    public static void main(String[] args)throws Exception{
        for(String u:new String[]{"http://10.0.0.1","http://192.168.4.1:65535","http://172.16.0.1","http://172.31.255.255","https://example.org"})yes(u,"GET",null,null,"",2000);
        yes("https://example.org","POST","application/json","{}","token-42",10000);
        yes("http://192.168.4.1/cmd","POST","application/x-www-form-urlencoded","pin=000000","",2500);
        for(String u:new String[]{"http://example.org","http://8.8.8.8","http://127.0.0.1","http://172.15.1.1","http://172.32.0.1","http://192.168.01.1","http://192.168.4.1:99999","http://192.168.4.1:0","http://user@192.168.4.1","file:///secret","https://example.org\r\n","https://user@host"})no(u,"GET",null,null,"",500);
        no("http://10.0.0.1","GET",null,null,"token",500);
        no("https://example.org","GET",null,null,"a\r\nb",500);
        no("https://example.org","GET",null,null,"a b",500);
        no("https://example.org","DELETE",null,null,"",500);
        no("https://example.org","GET",null,"body","",500);
        no("https://example.org","POST","text/plain","x","",500);
        no("https://example.org","POST","application/json",new String(new char[16385]),"",500);
        no("https://example.org","GET",null,null,"",499);
        no("https://example.org","GET",null,null,"",30001);
        OpWatchdog w=new OpWatchdog();for(int j=0;j<10000;j++){int a=w.start();if(!w.current(a))throw new AssertionError();w.finish();if(w.current(a))throw new AssertionError();int b=w.start();if(w.current(a)||!w.current(b))throw new AssertionError();w.finish();}
        System.out.println("GECTI Java ag siniri: "+accepted+" kabul, "+rejected+" red; GATT watchdog 10000 iptal/yeni islem dongusu");
    }
}
