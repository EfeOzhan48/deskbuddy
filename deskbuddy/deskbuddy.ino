// DeskBuddy (robotun adi: Zuzu) - ESP32 masa robotu
// Kurulum ve devre semasi: README.md
// Kart: "DOIT ESP32 DEVKIT V1"
// Kutuphaneler: Adafruit SSD1306, Adafruit GFX, Adafruit NeoPixel
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>

// ====== BURAYI DOLDUR (2.4 GHz Wi-Fi) ======
const char* WIFI_AD    = "WIFI_ADIN";
const char* WIFI_SIFRE = "WIFI_SIFREN";
// ===========================================
const int PIN_RING=16, PIN_BUZ=18, BTN1=19, BTN2=23, BTN3=5;

Adafruit_SSD1306 oled(128,64,&Wire,-1);
Adafruit_NeoPixel ring(12,PIN_RING,NEO_GRB+NEO_KHZ800);
WebServer web(80);

enum Mod {YUZ, SAAT, SAYAC, AYAR};
bool sayacAktif=false;        // sayac arka planda da calisir
int sureDk=25;              // sayac suresi (dakika)
Mod mod=YUZ;
int duygu=0;                 // 0 normal, 1 mutlu, 2 uzgun, 3 uyku
uint32_t renk=0x0030FF, sayacBitis=0, sonCizim=0, mesajBitis=0;
enum Isik {SABIT, PARTI, NEFES, DONEN, POLIS, ATES};
Isik isikModu=SABIT;
String mesaj;               // ekranda gosterilen cevap
bool isik=true;

void bip(int n,int ms=60){ for(int i=0;i<n;i++){digitalWrite(PIN_BUZ,HIGH);delay(ms);digitalWrite(PIN_BUZ,LOW);delay(70);} }

void yazi(String a,int boy,int y){
  oled.setTextSize(boy); oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(max(0,(128-(int)a.length()*6*boy)/2),y); oled.print(a);
}

void halkaCiz();

uint32_t mesajBas=0;
int satirla(String kalan,String satir[]){
  int n=0;
  while(kalan.length() && n<16){
    int u=kalan.length();
    if(u>10){ u=kalan.lastIndexOf(' ',10); if(u<1) u=10; }
    String parca=kalan.substring(0,u); parca.trim(); satir[n++]=parca;
    kalan=kalan.substring(u); kalan.trim();
  }
  return max(n,1);
}
// Cevabi ekranda goster; uzunsa sayfalar halinde
void goster(const String& m,uint32_t enAz){
  String satir[16]; mesaj=m; mesajBas=millis();
  uint32_t sure=((satirla(m,satir)+3)/4)*2000UL;
  mesajBitis=mesajBas+max(enAz,sure);
}

void yuzCiz(){
  bool kirp=(millis()%4000)<150;
  int kay=((millis()/3000)%3-1)*6;
  int zip=0;
  if(isikModu==PARTI){ kay=((millis()/250)%2)?8:-8; zip=((millis()/150)%2)?4:0; }
  for(int x : {38,90}){
    int cx=x+kay;
    if(duygu==3||kirp) oled.fillRect(cx-14,30,28,4,1);
    else{
      oled.fillRoundRect(cx-13,12-zip,26,34,8,1);
      if(duygu==1) oled.fillCircle(cx,52,22,0);
      if(duygu==2) oled.fillTriangle(cx-16,10,cx+16,10,x<64?cx-16:cx+16,28,0);
    }
  }
  if(duygu==1) yazi("^_^",1,54);
  if(duygu==3) yazi("z z z",1,8);
}

void ciz(){
  oled.clearDisplay();
  if((int32_t)(mesajBitis-millis())>0){          // cevabi satirlara bolerek yaz
    String satir[16]; int n=satirla(mesaj,satir);       // buyuk yazi: satirda 10 harf
    int sayfa=((millis()-mesajBas)/2000)%((n+3)/4), ilk=sayfa*4;
    int adet=min(4,n-ilk);
    for(int i=0;i<adet;i++) yazi(satir[ilk+i],2,(64-adet*16)/2+i*16);
  }
  else if(mod==YUZ) yuzCiz();
  else if(mod==SAAT){
    struct tm t;
    if(getLocalTime(&t,10)){ char s[9],d[11]; strftime(s,9,"%H:%M:%S",&t); strftime(d,11,"%d.%m.%Y",&t); yazi(s,2,18); yazi(d,1,46); }
    else yazi("Saat yok",2,24);
  } else if(mod==AYAR){
    yazi("SURE AYARLA",1,4); yazi(String(sureDk)+" dk",3,22); yazi("1:+  2:-  3:basla",1,54);
  } else {
    long k=max(0L,(long)(sayacBitis-millis())/1000);
    char s[8]; snprintf(s,8,"%02ld:%02ld",k/60,k%60);
    yazi("CALISMA",1,6); yazi(s,3,26);
  }
  oled.display();
  halkaCiz();
}

void halkaCiz(){
  ring.clear();
  if(isik){
    uint32_t t=millis();
    uint8_t R=renk>>16, G=renk>>8, B=renk;
    for(int i=0;i<12;i++){
      uint32_t c=renk;
      if(duygu==3){ if(i) continue; }
      else if(isikModu==PARTI) c=ring.ColorHSV(i*5461+t*40);
      else if(isikModu==NEFES){ int p=t%3000; int v=(p<1500?p:3000-p)*255/1500; v=max(v,20); c=ring.Color(R*v/255,G*v/255,B*v/255); }
      else if(isikModu==DONEN){ int d=(i-(int)(t/80%12)+12)%12; if(d<7) continue; int v=(d-6)*51; c=ring.Color(R*v/255,G*v/255,B*v/255); }
      else if(isikModu==POLIS) c=((i<6)==((t/250)%2==0))?0xFF0000:0x0000FF;
      else if(isikModu==ATES) c=ring.Color(255,random(30,120),0);
      ring.setPixelColor(i,c);
    }
  }
  ring.show();
}

// Turkce harfleri kucuk ekran icin sadelestirir
String sade(String m){
  const char* tr[]={"ç","ğ","ı","ö","ş","ü","Ç","Ğ","İ","Ö","Ş","Ü"};
  const char* en[]={"c","g","i","o","s","u","C","G","I","O","S","U"};
  for(int i=0;i<12;i++) m.replace(tr[i],en[i]);
  return m;
}

void isikSec(Isik m){ isikModu=m; isik=true; if(duygu==3) duygu=0; bip(1); }
void renkSec(uint32_t c){ renk=c; isikModu=SABIT; isik=true; if(duygu==3) duygu=0; bip(1); }

// Sohbet: cumlede anahtar kelime geciyorsa cevap dondurur
String sohbet(const String& k){
  auto var=[&](const char* s){ return k.indexOf(s)>=0; };
  if(var("merhaba")||var("selam")){duygu=1;return "Merhaba! Ben Zuzu.";}
  if(var("nasilsin")||var("naber")||var("ne haber")){duygu=1;return "Çok iyiyim! Sen nasılsın?";}
  if(var("adin")||var("kimsin")) return "Benim adım Zuzu, masa robotunum.";
  if(var("ne yapiyorsun")||var("napiyorsun")) return "Seni izliyorum ve ışıklarımı parlatıyorum.";
  if(var("seni seviyorum")){duygu=1;return "Ben de seni seviyorum!";}
  if(var("tesekkur")||var("sagol")||var("aferin")){duygu=1;return "Rica ederim!";}
  if(var("yoruldum")||var("sikildim")) return "Küçük bir mola ver. İstersen parti açalım!";
  if(var("iyiyim")||var("harika")){duygu=1;return "Buna çok sevindim!";}
  if(var("kotuyum")||var("uzgunum")||var("moralim")){duygu=2;return "Üzüldüm. Yanındayım, bir bardak su iç ve biraz nefes al.";}
  if(var("saka")||var("fikra")){
    const char* f[]={"Robot neden tatile çıkmış? Pili bitmiş!","Kablolar neden kavga etmez? Hemen bağ kurarlar.","Bilgisayar neden üşümüş? Penceresi açık kalmış."};
    duygu=1; return f[random(3)];
  }
  if(var("yazi tura")) return random(2)?"Yazı!":"Tura!";
  if(var("zar at")) return "Zar: "+String((int)random(1,7));
  if(var("kac yasindasin")) return "Daha yeni doğdum, bugün kuruldum!";
  if(var("gorusuruz")||var("bay bay")||var("hosca kal")) return "Görüşürüz!";
  return "";
}

String komut(String k){
  k.trim();
  auto var=[&](const char* s){ return k.indexOf(s)>=0; };
  if(mod!=SAYAC) mod=YUZ;
  String c=sohbet(k);
  if(c.length()) bip(2,40);
  else if(var("saat")){
    mod=SAAT; bip(1); c="Saati ekrana getirdim.";
    struct tm t;
    if(getLocalTime(&t,10)){ char s[6]; strftime(s,6,"%H:%M",&t); c="Saat "+String(s); }
    return c;
  }
  else if(var("parti")||var("dans")){
    if(isikModu==PARTI){ isikSec(SABIT); duygu=0; c="Parti bitti."; }
    else { isikSec(PARTI); duygu=1; c="Parti başladı!"; }
  }
  else if(var("nefes")){isikSec(NEFES);c="Nefes modu.";}
  else if(var("donen")){isikSec(DONEN);c="Dönen ışık.";}
  else if(var("polis")){isikSec(POLIS);c="Polis modu!";}
  else if(var("ates")){isikSec(ATES);c="Ateş modu.";}
  else if(var("normal")||var("sabit")){isikSec(SABIT);duygu=0;c="Normal mod.";}
  else if(var("uyan")||var("gunaydin")){duygu=0;isik=true;bip(2);c="Günaydın!";}
  else if(var("uyu")||var("iyi geceler")){duygu=3;isikModu=SABIT;c="İyi geceler.";}
  else if(var("mutlu")){duygu=1;bip(3,30);c="Mutluyum!";}
  else if(var("uzgun")){duygu=2;bip(1,300);c="Üzgün surat.";}
  else if(var("kirmizi")){renkSec(0xFF0000);c="Kırmızı.";}
  else if(var("mavi")){renkSec(0x0030FF);c="Mavi.";}
  else if(var("yesil")){renkSec(0x00FF00);c="Yeşil.";}
  else if(var("mor")){renkSec(0x9000FF);c="Mor.";}
  else if(var("sari")){renkSec(0xFFB000);c="Sarı.";}
  else if(var("pembe")){renkSec(0xFF2080);c="Pembe.";}
  else if(var("beyaz")){renkSec(0xFFFFFF);c="Beyaz.";}
  else if(var("isik")){isik=!isik;bip(1);c=isik?"Işık açık.":"Işık kapalı.";}
  else if(var("calis")||var("pomodoro")){mod=SAYAC;sayacAktif=true;sayacBitis=millis()+sureDk*60000UL;bip(2);return String(sureDk)+" dakika başladı.";}
  else if(var("dur")||var("iptal")){sayacAktif=false;mod=YUZ;duygu=0;isikModu=SABIT;bip(1);c="Durdurdum.";}
  else {bip(2,20);c="Bunu henüz bilmiyorum. Nasılsın, şaka yap ya da parti diyebilirsin.";}
  goster(sade(c),mod==SAYAC?2000:3000);
  return c;
}

const char SAYFA[] PROGMEM = R"HTML(<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zuzu</title>
<style>
body{font-family:system-ui,sans-serif;background:#0f1225;color:#eef;max-width:440px;margin:auto;padding:16px}
h1{text-align:center;margin:8px;font-size:40px;color:#7fe3ff}
#c{background:#1c2142;border-radius:18px;padding:14px;min-height:24px;text-align:center}
.g{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
button{font-size:16px;padding:14px 4px;border:0;border-radius:14px;background:#272e5c;color:#fff}
button:active{background:#4a57b0}
h3{font-size:13px;opacity:.6;margin:18px 4px 8px}
.s{display:flex;gap:8px;margin-top:10px}input{flex:1;min-width:0;font-size:17px;padding:14px;border:0;border-radius:14px;background:#1c2142;color:#fff}
.s button{padding:14px 18px;background:#3d6bff}
.s select{width:44%}input[type=color]{width:100%;height:52px;flex:none;padding:4px}
</style>
<h1>Zuzu</h1><div id="c">Merhaba! Benimle konuş.</div>
<div class="s"><input id="k" placeholder="Yaz ya da klavyeden mikrofonla söyle"><button onclick="g(k.value)">Gönder</button></div>
<h3>SOHBET</h3><div class="g" id="a"></div><h3>IŞIK MODU</h3><div class="g" id="m"></div><h3>RENK</h3><div class="g" id="r"></div><div class="s"><input type="color" id="p" value="#0030ff" title="Renk seç"></div>
<h3>SAYAÇ SÜRESİ (dakika)</h3><div class="s"><input id="d" type="number" min="1" max="180" value="25"><button onclick="sure()">Başlat</button></div>
<h3>EKRANA YAZI GÖNDER</h3><div class="s"><input id="y" maxlength="60" placeholder="Zuzu ekranda göstersin"><button onclick="yazGonder()">Yaz</button></div>
<h3>ARAÇLAR</h3><div class="g" id="t"></div>
<script>
function ekle(y,l){for(const n of l){const x=document.createElement('button');x.textContent=n;x.onclick=()=>g(n);y.append(x)}}
ekle(a,['Merhaba','Nasılsın','Şaka yap','Adın ne','Yazı tura','Zar at']);
ekle(m,['Parti','Nefes','Dönen','Polis','Ateş','Normal']);
ekle(r,['Kırmızı','Mavi','Yeşil','Mor','Sarı','Pembe','Beyaz','Işık']);
ekle(t,['Saat','Çalış','Dur','Mutlu','Uyu','Uyan']);
function g(s){if(!s)return;
const q=s.toLocaleLowerCase('tr').replace(/[çğıöşü]/g,h=>'cgiosu'['çğıöşü'.indexOf(h)]);
const h={kirmizi:'#ff0000',mavi:'#0030ff',yesil:'#00ff00',mor:'#9000ff',sari:'#ffb000',pembe:'#ff2080',beyaz:'#ffffff'}[q];if(h)p.value=h;
fetch('/k?m='+encodeURIComponent(q)).then(x=>x.text()).then(y=>{c.textContent=y;k.value='';
if(window.speechSynthesis){speechSynthesis.cancel();const u=new SpeechSynthesisUtterance(y);u.lang='tr-TR';u.pitch=1.4;speechSynthesis.speak(u)}
}).catch(()=>c.textContent='Zuzu\'ya ulaşılamadı.')}
function iste(u){fetch(u).then(x=>x.text()).then(z=>c.textContent=z).catch(()=>c.textContent='Zuzu\'ya ulaşılamadı.')}
let zaman;p.oninput=p.onchange=()=>{clearTimeout(zaman);zaman=setTimeout(()=>iste('/renk?h='+p.value.slice(1)),150)};
function sure(){iste('/sure?d='+encodeURIComponent(d.value))}
function yazGonder(){if(y.value)iste('/yaz?m='+encodeURIComponent(y.value))}
k.onkeydown=e=>{if(e.key=='Enter')g(k.value)}
</script>)HTML";

String adres;
void setup(){
  Serial.begin(115200);
  pinMode(PIN_BUZ,OUTPUT);
  pinMode(BTN1,INPUT_PULLUP); pinMode(BTN2,INPUT_PULLUP); pinMode(BTN3,INPUT_PULLUP);
  Wire.begin(21,22);
  if(!oled.begin(SSD1306_SWITCHCAPVCC,0x3C)) Serial.println("OLED bulunamadi");
  ring.begin(); ring.setBrightness(30);
  oled.clearDisplay(); yazi("Baglaniyor",1,28); oled.display();
  WiFi.begin(WIFI_AD,WIFI_SIFRE);
  for(int i=0;i<30 && WiFi.status()!=WL_CONNECTED;i++) delay(500);
  if(WiFi.status()==WL_CONNECTED){
    adres=WiFi.localIP().toString();
    configTime(3*3600,0,"pool.ntp.org");
    MDNS.begin("zuzu");
  } else {
    WiFi.softAP("Zuzu","12345678");
    adres=WiFi.softAPIP().toString();
  }
  Serial.println(adres);
  web.on("/",[](){ web.send_P(200,"text/html; charset=utf-8",SAYFA); });
  web.on("/k",[](){ web.send(200,"text/plain; charset=utf-8",komut(web.arg("m"))); });
  web.on("/renk",[](){
    renkSec(strtoul(web.arg("h").c_str(),NULL,16));
    web.send(200,"text/plain; charset=utf-8","Rengi değiştirdim.");
  });
  web.on("/sure",[](){
    sureDk=constrain((int)web.arg("d").toInt(),1,180);
    web.send(200,"text/plain; charset=utf-8",komut("calis"));
  });
  web.on("/yaz",[](){
    goster(sade(web.arg("m")),8000); bip(2,40);
    web.send(200,"text/plain; charset=utf-8","Ekrana yazdım.");
  });
  web.begin();
  oled.clearDisplay(); yazi("Adres:",1,16); yazi(adres,1,34); oled.display(); delay(4000);
  bip(2);
}

// Basinca bir kez; tekrar=true ise basili tutunca devam eder
bool basildi(int i,int pin,bool tekrar){
  static bool eski[3]={false,false,false};
  static uint32_t son[3];
  bool simdi=digitalRead(pin)==LOW;
  bool sonuc=false;
  if(simdi && !eski[i] && millis()-son[i]>50){ sonuc=true; son[i]=millis()+400; }
  else if(simdi && tekrar && (int32_t)(millis()-son[i])>150){ sonuc=true; son[i]=millis(); }
  eski[i]=simdi;
  return sonuc;
}

// Sayac calisirken sureyi 1 dakika artir / azalt
void sayacDegistir(int dk){
  long kalan=(long)(sayacBitis-millis());
  if(kalan+dk*60000L>0 && kalan+dk*60000L<=180*60000L) sayacBitis+=dk*60000L;
}

void loop(){
  web.handleClient();
  if(digitalRead(BTN1)==LOW||digitalRead(BTN2)==LOW||digitalRead(BTN3)==LOW) mesajBitis=millis(); // butona basinca yaziyi kapat
  bool zaman=(mod==AYAR||mod==SAYAC);
  if(basildi(0,BTN1,zaman)){
    if(mod==AYAR) sureDk=min(180,sureDk+1);
    else if(mod==SAYAC) sayacDegistir(1);
    else { duygu=(duygu+1)%4; mod=YUZ; }
    bip(1,20);
  }
  if(basildi(1,BTN2,zaman)){
    if(mod==AYAR) sureDk=max(1,sureDk-1);
    else if(mod==SAYAC) sayacDegistir(-1);
    else mod=(mod==SAAT)?YUZ:SAAT;
    bip(1,20);
  }
  // Buton 3: kisa basis / uzun basis (0.7 sn)
  static bool eski3=false, uzunOldu=false;
  static uint32_t basma=0;
  bool b3=digitalRead(BTN3)==LOW;
  if(b3 && !eski3){ basma=millis(); uzunOldu=false; }
  if(b3 && !uzunOldu && millis()-basma>700){
    uzunOldu=true;
    if(mod==SAYAC){ mod=SAAT; bip(1); }      // sayac devam eder, saati goster
  }
  if(!b3 && eski3 && !uzunOldu && millis()-basma>30){
    if(mod==AYAR) komut("calis");
    else if(mod==SAYAC) komut("dur");
    else if(sayacAktif){ mod=SAYAC; bip(1); } // sayaca geri don
    else { mod=AYAR; bip(1); }
  }
  eski3=b3;
  if(sayacAktif && (int32_t)(millis()-sayacBitis)>=0){
    sayacAktif=false; bip(5,150); mod=YUZ; duygu=1;
  }
  if(millis()-sonCizim>60){ sonCizim=millis(); ciz(); }
}
