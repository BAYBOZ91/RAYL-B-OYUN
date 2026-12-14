================================================================================
         CENG111 ALGORITMALAR VE PROGRAMLAMA - DONEM PROJESI
================================================================================

1. EKIP UYELERI (AD, SOYAD VE OGRENCI NUMARALARI)
--------------------------------------------------------------------------------
- Berat  [SOYADINIZI YAZIN]  -  26253049
- Egemen [SOYADINIZI YAZIN]  -  25253023

2. SECILEN PROJE ALTERNATIFI
--------------------------------------------------------------------------------
Alternatif 1: Zindan Macerasi ve Hazine Avi (Hamle Tabanli / Turn-Based)

3. DERLEME VE CALISTIRMA TALIMATLARI
--------------------------------------------------------------------------------
Ortam: Windows | MinGW-w64 GCC | raylib 5.5 | Yol: C:\raylib

Yontem 1 (Komut Satiri / GCC ile):
  gcc main.c -o oyun.exe -I C:/raylib/raylib/src -L C:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm -Wall -std=c99
  .\oyun.exe

Yontem 2 (Makefile / VS Code ile):
  Proje klasorunu VS Code ile acip F5 tusuna basin (veya terminalde):
  mingw32-make RAYLIB_PATH=C:/raylib/raylib PROJECT_NAME=oyun OBJS=main.c
  .\oyun.exe

Not: bolum1.txt, bolum2.txt ve bolum3.txt dosyalari oyun.exe ile ayni klasorde
bulunmalidir.

4. ZORUNLU ISARETCI (POINTER) KULLANIMI
--------------------------------------------------------------------------------
- Dosya     : main.c
- Fonksiyon : void KarakteriHareketEttir(Maceraci *oyuncu, int harita[SATIR][SUTUN], int hedefSatir, int hedefSutun)
- Amac      : Oyuncu yapisini (Maceraci) fonksiyona kopya olarak degil bellek
              adresiyle (&oyuncu) gecirerek konum (oyuncu->satir, oyuncu->sutun),
              kalan hamle (oyuncu->kalanHamle), can (oyuncu->can), anahtar ve
              envanter degerlerini dogrudan guncellemek.
- Ek kullanim: haritaYukle() ve bolumBaslat() fonksiyonlarinda da Maceraci *o
              isaretcisi kullanilarak bolum baslangic konumu ve istatistikleri
              guncellenmektedir.

5. KULLANILAN .TXT DOSYA FORMATLARI
--------------------------------------------------------------------------------
A) Harita Dosyalari (bolum1.txt, bolum2.txt, bolum3.txt):
   Her biri 10 satir x 15 sutun boyutunda tam sayi matrisidir (aralarda bosluk).
   Hucre kodlari:
     0 : Bos zemin (yurulenebilir)
     1 : Duvar / engel (gecilemez, hamle harcamaz)
     2 : Dusman tasi / tuzak (2 vurusta kirilir; 1. vurus 1 hamle, 2. vurus 1 hamle + 1 can)
     3 : Altin / hazine (katalog[5] dizisinden sirayla envantere eklenir)
     4 : Mavi Anahtar (o bolumde 2 Altin ile birlesince Sari Anahtar'a donusur)
     5 : Oyuncu baslangic konumu
     6 : Hamle Tasi (+9 ekstra hamle hakki verir; bolum baslangic hamlesi 10'dur)
     9 : Kilitli cikis kapisi (Sari Anahtar olusmadan acilmaz)

B) Kalici Kayit Dosyasi (maceraci_rapor.txt):
   Oyun bittiginde veya tum bolumler tamamlandiginda otomatik olarak olusturulur/
   guncellenir ("a" modu). Her oyun kaydi 2 satirdan olusur:
     Satir 1: [KAZANDI/BITTI] Bolum:X/3 | Hamle:Y | Skor:Z Altin
     Satir 2:   Sirali Altinlar: Altin (Sandik)(350), Altin (Kulce)(250), ...
   Oyun kapatilip yeniden acildiginda bu dosya okunarak Baslik Ekraninda gosterilir.

6. OYUN KONTROLLERI VE BUBBLE SORT GORSELLESTIRMESI
--------------------------------------------------------------------------------
- W / A / S / D veya Yon Tuslari : Kare kare hareket
- ENTER                          : Oyuna basla / Tekrar oyna
- M                              : Oyun bitti ekranindan Ana Menuye don
- I                              : Oyun icinde Envanter ve Bubble Sort panelini ac/kapa
- 0 / 1 / 2                      : Envanter ve Bitis ekraninda siralama degistir:
                                   [0] Ham (Sirasiz)
                                   [1] Altin Degerine gore (Buyukten Kucuge - Bubble Sort)
                                   [2] Agirliga gore (Kucukten Buyuge - Bubble Sort)

7. EKIP GOREV PAYLASIMI
--------------------------------------------------------------------------------
- Berat (26253049):
  * Harita dosyalari (bolum1.txt, bolum2.txt, bolum3.txt) tasarimi ve haritaYukle()
  * Dosyaya yazma / kalicilik modulu (raporKaydet, raporlariOku - maceraci_rapor.txt)
  * Kabarcik Siralama (bubbleSort) ve hazineTablosuCiz() paneli
- Egemen (25253023):
  * Veri yapilari (Hazine, Maceraci), hareket ve carpismalar (KarakteriHareketEttir)
  * 3 oyun durumu (BASLIK, OYNANIYOR, BITTI), yeniden dogma ve Sari Anahtar mekanigi
  * raylib 2B sahne, renk paleti, arayuz (haritaCiz, arayuzCiz, filigranCiz)

Not: Her iki ekip uyesi de kodun tamamini birlikte incelemis ve test etmistir.

8. KULLANILAN GORSEL KAYNAKLARI
--------------------------------------------------------------------------------
Projede harici gorsel dosyasi veya hazir asset paketi kullanilmamistir.
Tum harita kareleri, karakter, nesneler ve arayuz panelleri dogrudan raylib 5.5
kutuphanesinin yerlesik 2B cizim fonksiyonlari (DrawRectangle, DrawCircle,
DrawLine, DrawText) ile ozgun renk paleti kullanilarak kod uzerinden cizilmistir.
================================================================================
