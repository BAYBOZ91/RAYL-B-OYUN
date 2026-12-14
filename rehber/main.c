// ============================================================================
// CENG111 Donem Projesi - Alternatif 1: Zindan Macerasi ve Hazine Avi
// Ekip : Berat (26253049) & Egemen (25253023)
// NOT  : Optimize edilmis, saf raylib sekilli ve // aciklamali sunum surumu
// ============================================================================

#include "raylib.h"   // Pencere, klavye ve 2B sekil/yazi cizimi icin
#include <stdio.h>    // Dosya okuma/yazma (fopen, fscanf, fgets, fprintf, fclose)
#include <stdbool.h>  // bool (true / false) veri tipi icin
#include <string.h>   // Yazi kopyalama (strcpy) ve satir sonu temizleme (strcspn)

// --- SABITLER (Canli kod degisikliginde sayilari buradan tek seferde degistir) ---
#define EKRAN_W       1000   // Pencere genisligi (piksel)
#define EKRAN_H       620    // Pencere yuksekligi (piksel)
#define SATIR         10     // Harita satir sayisi (foyde zorunlu: 10x15)
#define SUTUN         15     // Harita sutun sayisi
#define KARE          48     // Ekrandaki her karenin boyutu (48x48 piksel)
#define HARITA_X      40     // Haritanin soldan baslama konumu
#define HARITA_Y      90     // Haritanin yukaridan baslama konumu

#define TOPLAM_BOLUM  3      // bolum1.txt, bolum2.txt, bolum3.txt
#define ILK_HAMLE     10     // Her bolum basindaki hamle hakki
#define HAMLE_BONUSU  9      // Hamle tasinin (6) verdigi ekstra hamle
#define ILK_CAN       2      // Her denemedeki can sayisi
#define BOLUM_HAKKI   1      // Her bolumde kac kez yanip baslangicta yeniden dogabilecegi
#define DUSMAN_CANI   2      // Dusman tasini (2) kirmak icin gereken vurus sayisi
#define TUZAK_HASARI  1      // Dusman kirilirken giden can miktari
#define GEREKLI_ALTIN 2      // Mavi Anahtar'in Sari Anahtar olmasi icin gereken altin
#define MAX_ENVANTER  10     // Envanter dizisinin kapasitesi
#define MAX_RAPOR     6      // Acilis ekraninda gosterilecek son rapor satir sayisi

// --- OYUN DURUMLARI (Foyde zorunlu en az 3 durum) ---
#define BASLIK 0             // Ana menu + gecmis kayitlar
#define OYNANIYOR 1          // Zindan oynanisi
#define BITTI 2              // Oyun bitti / Kazandin ekrani

// --- HARITA HUCRE KODLARI (.txt dosyalarindaki sayilarin anlami) ---
#define BOS 0                // Yurulenebilir zemin
#define DUVAR 1              // Gecilemez duvar (hamle harcamaz)
#define TUZAK 2              // 2 vurusluk dusman tasi
#define HAZINE 3             // Toplanabilir altin
#define ANAHTAR 4            // Mavi Anahtar
#define BASLANGIC 5          // Oyuncu baslangic karesi
#define HAMLE_TASI 6         // +9 hamle veren tas
#define KAPI 9               // Cikis kapisi (Sari Anahtar ile acilir)

// --- ZORUNLU VERI YAPILARI (struct) ---
typedef struct {
    int id;
    char isim[20];
    int agirlik;
    int altinDegeri;
    bool toplandiMi;
} Hazine;

typedef struct {
    int satir, sutun;                 // Haritadaki Y ve X indisi
    int kalanHamle, can, anahtarSayisi;
    Hazine envanter[MAX_ENVANTER];    // Toplanan altinlar dizisi
    int envanterSayaci;               // Envanterde kac altin var
} Maceraci;

// Haritada 3 (Altin) alindiginda sirayla buradan envantere eklenir
Hazine katalog[5] = {
    { 1, "Altin (Kucuk)",  2, 100, false },
    { 2, "Altin (Kulce)",  5, 250, false },
    { 3, "Altin (Sikke)",  1, 150, false },
    { 4, "Altin (Sandik)", 6, 350, false },
    { 5, "Altin (Saf)",    3, 200, false }
};

// --- OYUN DURUM DEGISKENLERI ---
int dusmanCan[SATIR][SUTUN];    // Her karedeki dusmanin kalan canini (2 -> 1 -> 0) tutar
int durum = BASLIK, bolum = 1, bolumAltin = 0, dogumHakki = BOLUM_HAKKI, bolumBasiEnv = 0;
int siraMod = 0;                // 0: Ham (sirasiz), 1: Altin (Buyuk->Kucuk), 2: Agirlik (Kucuk->Buyuk)
bool bolumBitti = false, kazandi = false, envanterAcik = false;
char mesaj[100] = "Mavi Anahtar + 2 Altin = Sari Anahtar! Kapiyi o acar.";
char raporlar[MAX_RAPOR][120];  // maceraci_rapor.txt dosyasindan okunan son kayitlar
int raporSayisi = 0;

// Mavi Anahtar ve o bolumde en az 2 Altin varsa Sari Anahtar olusmustur
bool sariAnahtarVar(Maceraci o) {
    return (o.anahtarSayisi > 0 && bolumAltin >= GEREKLI_ALTIN);
}

// Envanterdeki tum altinlarin toplam degerini hesaplar
int skorHesapla(Maceraci o) {
    int toplam = 0;
    for (int i = 0; i < o.envanterSayaci; i++) toplam += o.envanter[i].altinDegeri;
    return toplam;
}

// --- KABARCIK SIRALAMA (BUBBLE SORT) ---
// mod == 1 -> Altin degerine gore BUYUKTEN KUCUGE
// mod == 2 -> Agirliga gore KUCUKTEN BUYUGE siralar
void bubbleSort(Hazine d[], int n, int mod) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            bool degistir = (mod == 1 && d[j].altinDegeri < d[j + 1].altinDegeri) ||
                            (mod == 2 && d[j].agirlik > d[j + 1].agirlik);
            if (degistir) {
                Hazine gecici = d[j]; // Iki elemanin yerini degistirmek icin gecici degisken
                d[j] = d[j + 1];
                d[j + 1] = gecici;
            }
        }
    }
}

// --- DOSYA ISLEMLERI (maceraci_rapor.txt OKUMA VE YAZMA) ---
// Acilis ekraninda gostermek icin dosyadaki son 6 satiri okur (kalicilik)
void raporlariOku(void) {
    raporSayisi = 0;
    FILE *f = fopen("maceraci_rapor.txt", "r");
    if (!f) return;
    char s[120];
    while (fgets(s, sizeof(s), f)) {
        s[strcspn(s, "\r\n")] = '\0'; // Satir sonu karakterini temizle
        if (raporSayisi < MAX_RAPOR) strcpy(raporlar[raporSayisi++], s);
        else {
            // Dizi doluysa 1 yukari kaydir, en yeni satiri sona yaz
            for (int i = 0; i < MAX_RAPOR - 1; i++) strcpy(raporlar[i], raporlar[i + 1]);
            strcpy(raporlar[MAX_RAPOR - 1], s);
        }
    }
    fclose(f);
}

// Oyun bitince sirali altinlari, kalan hamleyi ve skoru dosyaya ekler ("a" = append)
void raporKaydet(Maceraci o, bool kazandiMi) {
    FILE *f = fopen("maceraci_rapor.txt", "a");
    if (!f) return;
    Hazine sirali[MAX_ENVANTER];
    for (int i = 0; i < o.envanterSayaci; i++) sirali[i] = o.envanter[i];
    bubbleSort(sirali, o.envanterSayaci, 1); // Altina gore buyukten kucuge sirala

    fprintf(f, "[%s] Bolum:%d/%d | Hamle:%d | Skor:%d Altin\n  Sirali Altinlar: ",
            kazandiMi ? "KAZANDI" : "BITTI", bolum, TOPLAM_BOLUM, o.kalanHamle, skorHesapla(o));
    if (o.envanterSayaci == 0) fprintf(f, "Yok");
    for (int i = 0; i < o.envanterSayaci; i++)
        fprintf(f, "%s(%d)%s", sirali[i].isim, sirali[i].altinDegeri, i < o.envanterSayaci - 1 ? ", " : "");
    fprintf(f, "\n");
    fclose(f);
    raporlariOku(); // Yeni kaydi hemen acilis listesine yansit
}

// --- HARITA OKUMA (bolum1.txt, bolum2.txt, bolum3.txt) ---
bool haritaYukle(int no, int harita[SATIR][SUTUN], Maceraci *o) {
    char ad[30];
    snprintf(ad, sizeof(ad), "bolum%d.txt", no);
    FILE *f = fopen(ad, "r");
    if (!f) return false;
    for (int i = 0; i < SATIR; i++) {
        for (int j = 0; j < SUTUN; j++) {
            fscanf(f, "%d", &harita[i][j]);
            dusmanCan[i][j] = (harita[i][j] == TUZAK) ? DUSMAN_CANI : 0; // Tuzaklara 2 can ver
            if (harita[i][j] == BASLANGIC) {
                o->satir = i; o->sutun = j; harita[i][j] = BOS; // Oyuncuyu 5'e koy, altini bosalt
            }
        }
    }
    fclose(f);
    return true;
}

// Yeni bolum baslatir veya oyuncu yaninca ayni bolumun baslangicinda yeniden dogurur
bool bolumBaslat(int no, int harita[SATIR][SUTUN], Maceraci *o, bool yenidenDogma) {
    bolum = no;
    bolumAltin = 0;
    bolumBitti = false;
    o->kalanHamle = ILK_HAMLE;
    o->can = ILK_CAN;
    o->anahtarSayisi = 0;
    if (yenidenDogma) {
        dogumHakki--;
        o->envanterSayaci = bolumBasiEnv; // Onceki bolum altinlarini koru, bu bolumu sifirla
        snprintf(mesaj, sizeof(mesaj), "Yandin! Baslangicta yeniden dogdun. (Kalan Hak: %d)", dogumHakki);
    } else {
        dogumHakki = BOLUM_HAKKI;
        bolumBasiEnv = o->envanterSayaci; // Yeni bolum basindaki altin sayisini hatirla
        snprintf(mesaj, sizeof(mesaj), "Bolum %d basladi! Mavi Anahtar + %d Altin -> Sari Anahtar!", no, GEREKLI_ALTIN);
    }
    return haritaYukle(no, harita, o);
}

// --- FOYDE ZORUNLU ISARETCI (POINTER) FONKSIYONU ---
// Maceraci *oyuncu ile gercek oyuncu degiskenini gunceller (duvar, tuzak, altin, anahtar, kapi)
void KarakteriHareketEttir(Maceraci *oyuncu, int harita[SATIR][SUTUN], int hedefSatir, int hedefSutun) {
    if (oyuncu->kalanHamle <= 0 || oyuncu->can <= 0) return;
    if (hedefSatir < 0 || hedefSatir >= SATIR || hedefSutun < 0 || hedefSutun >= SUTUN) return;

    int kod = harita[hedefSatir][hedefSutun];
    if (kod == DUVAR) { strcpy(mesaj, "Duvar! Buradan gecilemez."); return; } // Duvar hamle harcamaz
    if (kod == KAPI && !sariAnahtarVar(*oyuncu)) {
        strcpy(mesaj, "Kapi kilitli! Sari Anahtar (Mavi Anahtar + 2 Altin) gerekli."); return;
    }
    // 2 canli dusman tasina ilk vurusta tas catlar (turuncu olur), 1 hamle gider, oyuncu yerinde kalir
    if (kod == TUZAK && dusmanCan[hedefSatir][hedefSutun] > 1) {
        dusmanCan[hedefSatir][hedefSutun]--;
        oyuncu->kalanHamle--;
        strcpy(mesaj, "Dusman tasina vurdun! Bir vurus daha gerekli.");
        return;
    }

    // Gecerli hareket: oyuncuyu ilerlet ve 1 hamle dus
    oyuncu->satir = hedefSatir;
    oyuncu->sutun = hedefSutun;
    oyuncu->kalanHamle--;

    switch (kod) {
        case TUZAK: // Ikinci vurusta dusman kirilir, 1 can gider
            dusmanCan[hedefSatir][hedefSutun] = 0;
            oyuncu->can -= TUZAK_HASARI;
            harita[hedefSatir][hedefSutun] = BOS;
            snprintf(mesaj, sizeof(mesaj), "Dusman tasi kirildi! -%d Can.", TUZAK_HASARI);
            break;
        case HAZINE: // Katalogdan siradaki altini envantere ekle
            bolumAltin++;
            if (oyuncu->envanterSayaci < MAX_ENVANTER) {
                Hazine h = katalog[oyuncu->envanterSayaci % 5];
                h.toplandiMi = true;
                oyuncu->envanter[oyuncu->envanterSayaci++] = h;
                if (sariAnahtarVar(*oyuncu) && bolumAltin == GEREKLI_ALTIN)
                    strcpy(mesaj, "Mavi Anahtar + 2 Altin -> SARI ANAHTAR olustu! Kapi acildi!");
                else
                    snprintf(mesaj, sizeof(mesaj), "Altin alindi: %s (+%d) | Bolum: %d/%d", h.isim, h.altinDegeri, bolumAltin, GEREKLI_ALTIN);
            }
            harita[hedefSatir][hedefSutun] = BOS;
            break;
        case ANAHTAR: // Mavi anahtar al (2 altin varsa hemen Sari Anahtar olur)
            oyuncu->anahtarSayisi++;
            harita[hedefSatir][hedefSutun] = BOS;
            if (sariAnahtarVar(*oyuncu)) strcpy(mesaj, "Mavi Anahtar + 2 Altin -> SARI ANAHTAR olustu! Kapi acildi!");
            else snprintf(mesaj, sizeof(mesaj), "Mavi Anahtar alindi! %d altin daha al.", GEREKLI_ALTIN - bolumAltin);
            break;
        case HAMLE_TASI: // +9 ekstra hamle hakki
            oyuncu->kalanHamle += HAMLE_BONUSU;
            harita[hedefSatir][hedefSutun] = BOS;
            snprintf(mesaj, sizeof(mesaj), "Hamle tasi alindi! +%d Hamle.", HAMLE_BONUSU);
            break;
        case KAPI: // Sari Anahtar ile acilan kapidan gecildi
            bolumBitti = true;
            break;
    }
}

// --- CIZIM FONKSIYONLARI ---

// Foyde zorunlu: tum ekranlarda sag ustte ekip isimleri ve numaralari gorunur
void filigranCiz(void) {
    DrawText("Berat Sen - 26253049", EKRAN_W - 275, 14, 18, YELLOW);
    DrawText("Egemen Gulacar - 25253023", EKRAN_W - 275, 42, 18, YELLOW);
}

// Ortak Bubble Sort tablosu (hem I envanter panelinde hem Oyun Bitti ekraninda kullanilir)
void hazineTablosuCiz(Maceraci o, int x, int y) {
    Hazine liste[MAX_ENVANTER];
    for (int i = 0; i < o.envanterSayaci; i++) liste[i] = o.envanter[i];
    if (siraMod != 0) bubbleSort(liste, o.envanterSayaci, siraMod);

    DrawText("[0] Ham (Sirasiz)", x, y, 17, siraMod == 0 ? YELLOW : GRAY);
    DrawText("[1] Altin (Buyuk->Kucuk)", x + 200, y, 17, siraMod == 1 ? YELLOW : GRAY);
    DrawText("[2] Agirlik (Kucuk->Buyuk)", x + 460, y, 17, siraMod == 2 ? YELLOW : GRAY);
    DrawLine(x - 10, y + 26, x + 710, y + 26, PURPLE);
    DrawText("Sira", x, y + 34, 17, SKYBLUE);
    DrawText("Altin Turu", x + 80, y + 34, 17, SKYBLUE);
    DrawText("Altin Degeri", x + 340, y + 34, 17, SKYBLUE);
    DrawText("Agirlik", x + 550, y + 34, 17, SKYBLUE);
    DrawLine(x - 10, y + 58, x + 710, y + 58, PURPLE);

    if (o.envanterSayaci == 0) DrawText("Envanterde henuz altin yok.", x + 210, y + 110, 19, LIGHTGRAY);
    for (int i = 0; i < o.envanterSayaci; i++) {
        int sy = y + 68 + i * 24;
        DrawText(TextFormat("%d.", i + 1), x + 5, sy, 17, RAYWHITE);
        DrawText(liste[i].isim, x + 80, sy, 17, RAYWHITE);
        DrawText(TextFormat("%d Altin", liste[i].altinDegeri), x + 340, sy, 17, GOLD);
        DrawText(TextFormat("%d kg", liste[i].agirlik), x + 550, sy, 17, LIME);
    }
}

// 10x15 zindani, nesneleri ve oyuncuyu raylib sekilleriyle cizer
void haritaCiz(int harita[SATIR][SUTUN], Maceraci o) {
    for (int i = 0; i < SATIR; i++) {
        for (int j = 0; j < SUTUN; j++) {
            int x = HARITA_X + j * KARE, y = HARITA_Y + i * KARE;
            // Zemin (#5e6fb5 tonlariyla dama deseni)
            Color zemin = ((i + j) % 2 == 0) ? (Color){ 94, 111, 181, 255 } : (Color){ 78, 94, 158, 255 };
            DrawRectangle(x, y, KARE, KARE, zemin);

            int kod = harita[i][j];
            if (kod == DUVAR) { // Duvar (#2a1622)
                DrawRectangle(x + 2, y + 2, KARE - 4, KARE - 4, (Color){ 42, 22, 34, 255 });
                DrawRectangleLines(x + 2, y + 2, KARE - 4, KARE - 4, (Color){ 72, 42, 60, 255 });
            } else if (kod == TUZAK) { // Dusman: 2 can kirmizi, 1 can turuncu (sayisiz)
                DrawCircle(x + 24, y + 24, 15, dusmanCan[i][j] >= 2 ? RED : ORANGE);
                DrawCircleLines(x + 24, y + 24, 15, WHITE);
            } else if (kod == HAZINE) { // Altin
                DrawRectangle(x + 12, y + 12, 24, 24, GOLD);
                DrawRectangleLines(x + 12, y + 12, 24, 24, WHITE);
            } else if (kod == ANAHTAR) { // Mavi Anahtar
                DrawCircle(x + 24, y + 24, 13, SKYBLUE);
                DrawText("A", x + 18, y + 14, 20, DARKBLUE);
            } else if (kod == HAMLE_TASI) { // Hamle Tasi (#e4fffe)
                DrawCircle(x + 24, y + 24, 13, (Color){ 228, 255, 254, 255 });
                DrawCircleLines(x + 24, y + 24, 13, WHITE);
                DrawText("+", x + 18, y + 12, 22, (Color){ 25, 65, 55, 255 });
            } else if (kod == KAPI) { // Kapi (#cebbad)
                bool acik = sariAnahtarVar(o);
                DrawRectangle(x + 6, y + 4, 36, 40, (Color){ 206, 187, 173, 255 });
                DrawRectangleLines(x + 6, y + 4, 36, 40, acik ? GOLD : (Color){ 42, 22, 34, 255 });
                DrawText("K", x + 18, y + 14, 20, acik ? GOLD : (Color){ 42, 22, 34, 255 });
            }
        }
    }
    // Oyuncu karakteri
    int ox = HARITA_X + o.sutun * KARE, oy = HARITA_Y + o.satir * KARE;
    DrawCircle(ox + 24, oy + 24, 16, (Color){ 100, 220, 255, 255 });
    DrawCircleLines(ox + 24, oy + 24, 16, WHITE);
}

// Ust bilgi cubugu, sag panel (semboller + envanter) ve alt mesaj cubugu
void arayuzCiz(Maceraci o) {
    DrawRectangle(0, 0, EKRAN_W, 74, (Color){ 12, 10, 22, 255 });
    DrawLine(0, 74, EKRAN_W, 74, PURPLE);
    DrawText(TextFormat("KHAENRI'AH ZINDANI - BOLUM %d / %d", bolum, TOPLAM_BOLUM), 20, 12, 22, GOLD);
    DrawText(TextFormat("Hamle: %d | Can: %d | Hak: %d | Altin: %d (%d/%d)",
             o.kalanHamle, o.can, dogumHakki, skorHesapla(o), bolumAltin, GEREKLI_ALTIN), 20, 44, 18, RAYWHITE);
    if (sariAnahtarVar(o)) DrawText("SARI ANAHTAR!", 562, 44, 18, GOLD);
    else if (o.anahtarSayisi > 0) DrawText("MAVI ANAHTAR", 562, 44, 18, SKYBLUE);
    else DrawText("Anahtar: Yok", 562, 44, 18, GRAY);
    filigranCiz();

    int px = HARITA_X + SUTUN * KARE + 25;
    DrawText("KONTROLLER", px, 95, 18, GOLD);
    DrawText("W A S D / Oklar: Hareket", px, 118, 15, RAYWHITE);
    DrawText("I: Envanter / Siralama", px, 138, 15, YELLOW);
    DrawText("SEMBOLLER", px, 168, 18, GOLD);
    DrawCircle(px + 10, 198, 7, (Color){ 100, 220, 255, 255 }); DrawText("Oyuncu", px + 26, 190, 15, RAYWHITE);
    DrawCircle(px + 10, 222, 7, RED);                           DrawText("Dusman (2 Vurus)", px + 26, 214, 15, RAYWHITE);
    DrawCircle(px + 10, 246, 7, ORANGE);                        DrawText("Catlak Dusman", px + 26, 238, 15, RAYWHITE);
    DrawCircle(px + 10, 270, 7, (Color){ 228, 255, 254, 255 }); DrawText("Hamle Tasi (+9)", px + 26, 262, 15, RAYWHITE);
    DrawRectangle(px + 4, 288, 12, 12, GOLD);                   DrawText("Altin", px + 26, 286, 15, RAYWHITE);
    DrawCircle(px + 10, 316, 7, SKYBLUE);                       DrawText("Mavi Anahtar", px + 26, 308, 15, RAYWHITE);
    DrawRectangle(px + 4, 334, 12, 12, (Color){ 206, 187, 173, 255 }); DrawText("Cikis Kapisi", px + 26, 332, 15, RAYWHITE);

    DrawText("ENVANTER", px, 368, 18, GOLD);
    DrawText(sariAnahtarVar(o) ? "- Sari Anahtar" : (o.anahtarSayisi > 0 ? "- Mavi Anahtar" : "- Anahtar: Yok"),
             px, 394, 15, sariAnahtarVar(o) ? GOLD : (o.anahtarSayisi > 0 ? SKYBLUE : GRAY));
    for (int i = 0; i < o.envanterSayaci && i < 8; i++)
        DrawText(TextFormat("- %s (%d)", o.envanter[i].isim, o.envanter[i].altinDegeri), px, 418 + i * 20, 15, YELLOW);

    int altY = HARITA_Y + SATIR * KARE + 12;
    DrawRectangle(HARITA_X, altY, SUTUN * KARE, 30, (Color){ 25, 22, 42, 255 });
    DrawRectangleLines(HARITA_X, altY, SUTUN * KARE, 30, PURPLE);
    DrawText(mesaj, HARITA_X + 10, altY + 6, 17, YELLOW);
}

// ============================================================================
// ANA PROGRAM (main)
// ============================================================================
int main(void) {
    InitWindow(EKRAN_W, EKRAN_H, "Khaenri'ah Zindani - CENG111");
    SetTargetFPS(60);

    int harita[SATIR][SUTUN] = { 0 };
    Maceraci oyuncu = { 0 };
    bool yuklendi = true;
    raporlariOku(); // maceraci_rapor.txt gecmis kayitlarini 1 kez oku

    // Ana oyun dongusu (saniyede 60 kare doner)
    while (!WindowShouldClose()) {
        // --- 1. GUNCELLEME (Klavye ve oyun kurallari) ---
        if (durum == BASLIK && IsKeyPressed(KEY_ENTER)) {
            oyuncu.envanterSayaci = 0; kazandi = false; envanterAcik = false; siraMod = 0;
            yuklendi = bolumBaslat(1, harita, &oyuncu, false);
            durum = OYNANIYOR;
        } else if (durum == OYNANIYOR && yuklendi) {
            if (IsKeyPressed(KEY_I)) envanterAcik = !envanterAcik;
            if (envanterAcik) {
                // Envanter acikken 0/1/2 tuslariyla Bubble Sort modunu degistir
                if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) siraMod = 0;
                if (IsKeyPressed(KEY_ONE)  || IsKeyPressed(KEY_KP_1)) siraMod = 1;
                if (IsKeyPressed(KEY_TWO)  || IsKeyPressed(KEY_KP_2)) siraMod = 2;
            } else {
                // Hareket tuslari (pointer fonksiyonu ile oyuncuyu ilerlet)
                if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))         KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir - 1, oyuncu.sutun);
                else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))  KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir + 1, oyuncu.sutun);
                else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir, oyuncu.sutun - 1);
                else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir, oyuncu.sutun + 1);

                // Bolum gecildi mi veya oyuncu yandi mi kontrol et
                if (bolumBitti) {
                    if (bolum < TOPLAM_BOLUM) yuklendi = bolumBaslat(bolum + 1, harita, &oyuncu, false);
                    else { kazandi = true; siraMod = 1; raporKaydet(oyuncu, true); durum = BITTI; }
                } else if (oyuncu.can <= 0 || oyuncu.kalanHamle <= 0) {
                    if (dogumHakki > 0) yuklendi = bolumBaslat(bolum, harita, &oyuncu, true);
                    else { kazandi = false; siraMod = 1; raporKaydet(oyuncu, false); durum = BITTI; }
                }
            }
        } else if (durum == BITTI) {
            if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) siraMod = 0;
            if (IsKeyPressed(KEY_ONE)  || IsKeyPressed(KEY_KP_1)) siraMod = 1;
            if (IsKeyPressed(KEY_TWO)  || IsKeyPressed(KEY_KP_2)) siraMod = 2;
            if (IsKeyPressed(KEY_ENTER)) {
                oyuncu.envanterSayaci = 0; kazandi = false; envanterAcik = false; siraMod = 0;
                yuklendi = bolumBaslat(1, harita, &oyuncu, false);
                durum = OYNANIYOR;
            } else if (IsKeyPressed(KEY_M)) durum = BASLIK;
        }

        // --- 2. CIZIM (Oyun durumuna gore ekrani ciz) ---
        BeginDrawing();
            ClearBackground((Color){ 15, 13, 26, 255 });
            switch (durum) {
                case BASLIK:
                    DrawRectangle(90, 65, 820, 515, (Color){ 24, 20, 42, 255 });
                    DrawRectangleLines(90, 65, 820, 515, GOLD);
                    DrawText("KHAENRI'AH ZINDANI", 270, 88, 40, GOLD);
                    DrawText("Hazine Avi ve Satranc Macerasi", 315, 136, 22, SKYBLUE);
                    DrawText("- W A S D / Ok tuslari: Hareket  |  I: Envanter & Bubble Sort", 160, 178, 17, RAYWHITE);
                    DrawText("- 10 hamle ile basla, +9 hamle taslarini topla", 160, 204, 17, (Color){ 228, 255, 254, 255 });
                    DrawText("- Mavi Anahtar + 2 Altin = Sari Anahtar (Kapiyi acar)", 160, 230, 17, GOLD);
                    DrawRectangle(310, 268, 380, 44, PURPLE); DrawRectangleLines(310, 268, 380, 44, GOLD);
                    DrawText("Baslamak icin ENTER tusuna bas", 336, 280, 20, YELLOW);
                    DrawRectangle(125, 332, 750, 225, (Color){ 16, 14, 28, 255 });
                    DrawRectangleLines(125, 332, 750, 225, PURPLE);
                    DrawText("GECMIS OYUN KAYITLARI (maceraci_rapor.txt)", 145, 344, 17, SKYBLUE);
                    DrawLine(140, 368, 860, 368, PURPLE);
                    if (raporSayisi == 0) DrawText("Henuz kayitli oyun raporu yok.", 320, 425, 16, GRAY);
                    for (int i = 0; i < raporSayisi; i++)
                        DrawText(raporlar[i], 145, 380 + i * 27, 15, raporlar[i][0] == '[' ? YELLOW : LIGHTGRAY);
                    filigranCiz();
                    break;
                case OYNANIYOR:
                    if (yuklendi) {
                        arayuzCiz(oyuncu);
                        haritaCiz(harita, oyuncu);
                        if (envanterAcik) {
                            DrawRectangle(0, 0, EKRAN_W, EKRAN_H, (Color){ 0, 0, 0, 170 });
                            DrawRectangle(110, 90, 780, 440, (Color){ 24, 20, 44, 255 });
                            DrawRectangleLines(110, 90, 780, 440, GOLD);
                            DrawText("ENVANTER VE KABARCIK SIRALAMA (BUBBLE SORT)", 175, 110, 24, GOLD);
                            DrawText(sariAnahtarVar(oyuncu) ? "Anahtar: SARI ANAHTAR (Kapi Acik!)" :
                                    (oyuncu.anahtarSayisi > 0 ? TextFormat("Anahtar: MAVI ANAHTAR (%d/2 Altin)", bolumAltin) : "Anahtar: Yok"),
                                    145, 145, 17, sariAnahtarVar(oyuncu) ? GOLD : SKYBLUE);
                            hazineTablosuCiz(oyuncu, 145, 175);
                            DrawText("Kapatmak icin I  |  0 / 1 / 2 ile siralamayi degistir", 220, 495, 18, YELLOW);
                            filigranCiz();
                        }
                    } else { DrawText("HATA: Bolum dosyasi bulunamadi!", 220, 280, 26, RED); filigranCiz(); }
                    break;
                case BITTI:
                    DrawRectangle(90, 75, 820, 490, (Color){ 24, 20, 42, 255 });
                    DrawRectangleLines(90, 75, 820, 490, kazandi ? GREEN : RED);
                    DrawText(kazandi ? "TEBRIKLER! KAZANDIN!" : "OYUN BITTI!", kazandi ? 270 : 380, 95, 36, kazandi ? GREEN : RED);
                    DrawText(TextFormat("Bolum: %d/%d  |  Hamle: %d  |  Altin: %d  |  Toplam Skor: %d",
                             bolum, TOPLAM_BOLUM, oyuncu.kalanHamle, oyuncu.envanterSayaci, skorHesapla(oyuncu)), 135, 150, 19, GOLD);
                    hazineTablosuCiz(oyuncu, 145, 195);
                    DrawText("Tekrar oynamak icin ENTER  |  Ana Menu icin M", 250, 525, 20, YELLOW);
                    filigranCiz();
                    break;
            }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
