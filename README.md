# DeskBuddy 🤖 – ESP32 Masa Robotu

Bu projedeki robotumun adını **Zuzu** koydum.

Gözleri olan, ışık saçan, telefondan yönetilen 3D baskılı küçük bir masa arkadaşı.

*DeskBuddy (I named mine Zuzu) is a 3D-printed ESP32 desk robot with OLED eyes, an LED ring, a focus timer and a phone web interface (Turkish UI).*

![DeskBuddy](images/cover.jpg)

| ![Gözler](images/eyes.jpg) | ![Ekrana yazı](images/message.jpg) |
|---|---|
| ![Sayaç ayarı](images/timer-setup.jpg) | ![Zar](images/dice.jpg) |
| ![Uyku modu](images/sleep.jpg) | |

## Özellikler
- OLED ekranda hareketli gözler ve ruh halleri
- Saat (internetten) ve süresi ayarlanabilir çalışma sayacı
- 12 LED'li halka: sabit renk, parti, nefes, dönen, polis, ateş
- Telefondan web arayüzü: hazır sohbet cevapları, renk seçici, ekrana yazı gönderme
- Sesle komut: telefon klavyesinin mikrofonuyla söyle, Zuzu'nun cevabını telefon seslendirsin

> Sohbet yapay zekâ değildir; anahtar kelimelere hazır cevap verir. Robotta mikrofon ve hoparlör yoktur.

## Malzemeler
| Parça | Adet |
|---|---|
| ESP32 DevKit V1 (ESP-32S, 30 pin) | 1 |
| 0.96" I2C OLED (SSD1306) | 1 |
| WS2812 NeoPixel halka, 12 LED | 1 |
| 6×6×8 mm buton | 3 |
| TMB12A05 aktif buzzer | 1 |
| 830 noktalı breadboard | 1 |
| Jumper kablolar (F-M, M-M) | birkaç |
| USB kablo, PLA filament | 1 |
| Lehim (halkanın kabloları ve gerekiyorsa ESP32 pinleri için) | |

## Devre
![Devre şeması](docs/devre_semasi.png)

| Parça | Parça ucu | ESP32 |
|---|---|---|
| OLED | VCC / GND | 3V3 / GND |
| OLED | SDA / SCL | D21 / D22 |
| LED halka | DI | RX2 (GPIO16) |
| LED halka | 5V / GND | 3V3 / GND |
| Buzzer | + / − | D18 / GND |
| Buton 1, 2, 3 | bir bacak | D19, D23, D5 |
| Buton 1, 2, 3 | çapraz bacak | GND |

**Not:** Halka 3V3 ile ve düşük parlaklıkta (30/255) çalışıyor. Bu, WS2812'nin resmi besleme aralığının biraz altında; parlaklığı çok artırma.

## 3D baskı
- `kasa/zuzu_kasa.3mf`: taban, kapak ve buton pimleri (Bambu Lab A1 ile basıldı)
- `kasa/halka_orta_kapak.stl`: halkanın ortasındaki deliği kapatan 35 mm disk

## Kurulum
1. Arduino IDE'yi kur, **esp32 by Espressif Systems** kart paketini ekle.
2. Kütüphaneler: **Adafruit SSD1306**, **Adafruit GFX**, **Adafruit NeoPixel**.
3. `deskbuddy/deskbuddy.ino` dosyasını aç, `WIFI_AD` ve `WIFI_SIFRE` alanlarını doldur (2.4 GHz).
4. Kart olarak **DOIT ESP32 DEVKIT V1** seç ve yükle.
5. Açılışta ekranda çıkan adresi telefonda aç (ya da `http://zuzu.local`).

Wi-Fi'ye bağlanamazsa Zuzu kendi ağını açar: **Zuzu**, şifre `12345678`, adres `http://192.168.4.1`. Bu şifreyi koddan değiştirebilirsin.

## Butonlar
| Buton | Normalde | Sayaçta |
|---|---|---|
| 1 | Yüz değiştir | +1 dakika |
| 2 | Saat / yüz | −1 dakika |
| 3 (kısa) | Sayaç ayarı / başlat | Durdur |
| 3 (uzun) | – | Saati göster (sayaç devam eder) |

## Web arayüzü
<img src="images/web_arayuz.png" width="320" alt="Zuzu web arayüzü">

## Örnek komutlar
merhaba · nasılsın · şaka yap · yazı tura · zar at · saat · çalış · dur · parti · nefes · polis · kırmızı · mavi · uyu · uyan

## Lisans
MIT
