#include "raylib.h"
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define EKRAN_W 1000
#define EKRAN_H 620
#define SATIR 10
#define SUTUN 15
#define KARE 48
#define HARITA_X 40
#define HARITA_Y 90

#define TOPLAM_BOLUM 3
#define ILK_HAMLE 10
#define HAMLE_ARTIS 9
#define ILK_CAN 2
#define BOLUM_HAKKI 1
#define DUSMAN_CAN 2
#define TUZAK_HASAR 1
#define GEREKLI_ALTIN 2
#define MAX_ENVANTER 10
#define KATALOG_SAYI 5
#define MAX_RAPOR 6
#define RAPOR_DOSYA "maceraci_rapor.txt"

#define BASLIK 0
#define OYNANIYOR 1
#define BITTI 2

#define SIRA_HAM 0
#define SIRA_ALTIN 1
#define SIRA_AGIRLIK 2

#define BOS 0
#define DUVAR 1
#define TUZAK 2
#define HAZINE 3
#define ANAHTAR 4
#define BASLANGIC 5
#define HAMLE_TASI 6
#define KAPI 9

typedef struct {
    int id;
    char isim[20];
    int agirlik;
    int altinDegeri;
    bool toplandiMi;
} Hazine;

typedef struct {
    int satir;
    int sutun;
    int kalanHamle;
    int can;
    int anahtarSayisi;
    Hazine envanter[MAX_ENVANTER];
    int envanterSayaci;
} Maceraci;

typedef struct {
    Texture2D doku;
    bool hazir;
} Gorsel;

typedef struct {
    Gorsel oyuncu, dusmanTam, dusmanCatlak;
    Gorsel zeminAcik, zeminKoyu, duvar;
    Gorsel altin, anahtarMavi, anahtarSari;
    Gorsel hamleTasi, kapiKilitli, kapiAcik;
} OyunGorselleri;

Hazine katalog[KATALOG_SAYI] = {
    { 1, "Altin (Kucuk)", 2, 100, false },
    { 2, "Altin (Kulce)", 5, 250, false },
    { 3, "Altin (Sikke)", 1, 150, false },
    { 4, "Altin (Sandik)", 6, 350, false },
    { 5, "Altin (Saf)", 3, 200, false }
};

int dusmanCan[SATIR][SUTUN] = { 0 };
int durum = BASLIK;
int bolum = 1;
int bolumAltin = 0;
int dogumHakki = BOLUM_HAKKI;
int bolumBasiEnvanter = 0;
bool bolumBitti = false;
bool kazandi = false;
bool envanterAcik = false;
int siraMod = SIRA_HAM;
char mesaj[100] = "Mavi Anahtar + 2 Altin = Sari Anahtar! Kapiyi o acar.";
char raporlar[MAX_RAPOR][120];
int raporSayisi = 0;
OyunGorselleri gorseller = { 0 };

Gorsel tekGorselYukle(const char *yol) {
    Gorsel g = { 0 };
    if (!FileExists(yol)) return g;
    Image img = LoadImage(yol);
    bool dolu = false;
    for (int y = 0; y < img.height && !dolu; y++) {
        for (int x = 0; x < img.width && !dolu; x++) {
            if (GetImageColor(img, x, y).a > 0) dolu = true;
        }
    }
    if (dolu) {
        g.doku = LoadTextureFromImage(img);
        SetTextureFilter(g.doku, TEXTURE_FILTER_POINT);
        g.hazir = true;
    }
    UnloadImage(img);
    return g;
}

void gorselleriYukle(void) {
    gorseller.oyuncu = tekGorselYukle("assets/oyuncu/oyuncu.png");
    gorseller.dusmanTam = tekGorselYukle("assets/dusman/dusman_tam.png");
    gorseller.dusmanCatlak = tekGorselYukle("assets/dusman/dusman_catlak.png");
    gorseller.zeminAcik = tekGorselYukle("assets/zemin/zemin_acik.png");
    gorseller.zeminKoyu = tekGorselYukle("assets/zemin/zemin_koyu.png");
    gorseller.duvar = tekGorselYukle("assets/duvar/duvar.png");
    gorseller.altin = tekGorselYukle("assets/altin/altin.png");
    gorseller.anahtarMavi = tekGorselYukle("assets/anahtar/anahtar_mavi.png");
    gorseller.anahtarSari = tekGorselYukle("assets/anahtar/anahtar_sari.png");
    gorseller.hamleTasi = tekGorselYukle("assets/hamle/hamle_tasi.png");
    gorseller.kapiKilitli = tekGorselYukle("assets/kapi/kapi_kilitli.png");
    gorseller.kapiAcik = tekGorselYukle("assets/kapi/kapi_acik.png");
}

void gorselleriTemizle(void) {
    if (gorseller.oyuncu.hazir) UnloadTexture(gorseller.oyuncu.doku);
    if (gorseller.dusmanTam.hazir) UnloadTexture(gorseller.dusmanTam.doku);
    if (gorseller.dusmanCatlak.hazir) UnloadTexture(gorseller.dusmanCatlak.doku);
    if (gorseller.zeminAcik.hazir) UnloadTexture(gorseller.zeminAcik.doku);
    if (gorseller.zeminKoyu.hazir) UnloadTexture(gorseller.zeminKoyu.doku);
    if (gorseller.duvar.hazir) UnloadTexture(gorseller.duvar.doku);
    if (gorseller.altin.hazir) UnloadTexture(gorseller.altin.doku);
    if (gorseller.anahtarMavi.hazir) UnloadTexture(gorseller.anahtarMavi.doku);
    if (gorseller.anahtarSari.hazir) UnloadTexture(gorseller.anahtarSari.doku);
    if (gorseller.hamleTasi.hazir) UnloadTexture(gorseller.hamleTasi.doku);
    if (gorseller.kapiKilitli.hazir) UnloadTexture(gorseller.kapiKilitli.doku);
    if (gorseller.kapiAcik.hazir) UnloadTexture(gorseller.kapiAcik.doku);
}

void kareGorselCiz(Gorsel g, int x, int y) {
    Rectangle src = { 0, 0, (float)g.doku.width, (float)g.doku.height };
    Rectangle dst = { (float)x, (float)y, (float)KARE, (float)KARE };
    DrawTexturePro(g.doku, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

bool sariAnahtarVar(Maceraci o) {
    return (o.anahtarSayisi > 0 && bolumAltin >= GEREKLI_ALTIN);
}

void altinaGoreSirala(Hazine d[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (d[j].altinDegeri < d[j + 1].altinDegeri) {
                Hazine tmp = d[j];
                d[j] = d[j + 1];
                d[j + 1] = tmp;
            }
        }
    }
}

void agirligaGoreSirala(Hazine d[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            if (d[j].agirlik > d[j + 1].agirlik) {
                Hazine tmp = d[j];
                d[j] = d[j + 1];
                d[j + 1] = tmp;
            }
        }
    }
}

int skorHesapla(Maceraci o) {
    int toplam = 0;
    for (int i = 0; i < o.envanterSayaci; i++) {
        toplam += o.envanter[i].altinDegeri;
    }
    return toplam;
}

void raporlariOku(void) {
    raporSayisi = 0;
    FILE *f = fopen(RAPOR_DOSYA, "r");
    if (f == NULL) return;

    char satir[120];
    while (fgets(satir, sizeof(satir), f) != NULL) {
        satir[strcspn(satir, "\r\n")] = '\0';
        if (raporSayisi < MAX_RAPOR) {
            strcpy(raporlar[raporSayisi++], satir);
        } else {
            for (int i = 0; i < MAX_RAPOR - 1; i++) strcpy(raporlar[i], raporlar[i + 1]);
            strcpy(raporlar[MAX_RAPOR - 1], satir);
        }
    }
    fclose(f);
}

void raporYaz(Maceraci o, bool kazandiMi) {
    FILE *f = fopen(RAPOR_DOSYA, "a");
    if (f == NULL) return;

    Hazine sirali[MAX_ENVANTER];
    for (int i = 0; i < o.envanterSayaci; i++) sirali[i] = o.envanter[i];
    altinaGoreSirala(sirali, o.envanterSayaci);

    fprintf(f, "[%s] Bolum:%d/%d | Hamle:%d | Skor:%d Altin\n",
            kazandiMi ? "KAZANDI" : "BITTI", bolum, TOPLAM_BOLUM, o.kalanHamle, skorHesapla(o));
    fprintf(f, "  Sirali Altinlar: ");
    if (o.envanterSayaci == 0) fprintf(f, "Yok");
    for (int i = 0; i < o.envanterSayaci; i++) {
        fprintf(f, "%s(%d)", sirali[i].isim, sirali[i].altinDegeri);
        if (i < o.envanterSayaci - 1) fprintf(f, ", ");
    }
    fprintf(f, "\n");
    fclose(f);
    raporlariOku();
}

bool haritaOku(const char *dosyaAdi, int harita[SATIR][SUTUN], Maceraci *o) {
    FILE *f = fopen(dosyaAdi, "r");
    if (f == NULL) return false;

    for (int i = 0; i < SATIR; i++) {
        for (int j = 0; j < SUTUN; j++) {
            fscanf(f, "%d", &harita[i][j]);
            dusmanCan[i][j] = 0;
            if (harita[i][j] == BASLANGIC) {
                o->satir = i;
                o->sutun = j;
                harita[i][j] = BOS;
            } else if (harita[i][j] == TUZAK) {
                dusmanCan[i][j] = DUSMAN_CAN;
            }
        }
    }
    fclose(f);
    return true;
}

bool bolumYukle(int no, int harita[SATIR][SUTUN], Maceraci *o) {
    char ad[30];
    snprintf(ad, sizeof(ad), "bolum%d.txt", no);
    bolum = no;
    bolumAltin = 0;
    dogumHakki = BOLUM_HAKKI;
    bolumBasiEnvanter = o->envanterSayaci;
    bolumBitti = false;
    o->kalanHamle = ILK_HAMLE;
    o->can = ILK_CAN;
    o->anahtarSayisi = 0;
    snprintf(mesaj, sizeof(mesaj), "Bolum %d basladi! Mavi Anahtar + %d Altin -> Sari Anahtar!", no, GEREKLI_ALTIN);
    return haritaOku(ad, harita, o);
}

bool yenidenDog(int harita[SATIR][SUTUN], Maceraci *o) {
    char ad[30];
    snprintf(ad, sizeof(ad), "bolum%d.txt", bolum);
    dogumHakki--;
    bolumAltin = 0;
    o->envanterSayaci = bolumBasiEnvanter;
    o->kalanHamle = ILK_HAMLE;
    o->can = ILK_CAN;
    o->anahtarSayisi = 0;
    snprintf(mesaj, sizeof(mesaj), "Yandin! Baslangicta yeniden dogdun. (Kalan Hak: %d)", dogumHakki);
    return haritaOku(ad, harita, o);
}

bool oyunuBaslat(int harita[SATIR][SUTUN], Maceraci *o) {
    o->envanterSayaci = 0;
    kazandi = false;
    bolumBitti = false;
    envanterAcik = false;
    siraMod = SIRA_HAM;
    return bolumYukle(1, harita, o);
}

void KarakteriHareketEttir(Maceraci *oyuncu, int harita[SATIR][SUTUN], int hedefSatir, int hedefSutun) {
    if (oyuncu->kalanHamle <= 0 || oyuncu->can <= 0) return;
    if (hedefSatir < 0 || hedefSatir >= SATIR || hedefSutun < 0 || hedefSutun >= SUTUN) return;

    int kod = harita[hedefSatir][hedefSutun];

    if (kod == DUVAR) {
        strcpy(mesaj, "Duvar! Buradan gecilemez.");
        return;
    }
    if (kod == KAPI && !sariAnahtarVar(*oyuncu)) {
        snprintf(mesaj, sizeof(mesaj), "Kapi kilitli! Sari Anahtar (Mavi + %d Altin) gerekli.", GEREKLI_ALTIN);
        return;
    }
    if (kod == TUZAK && dusmanCan[hedefSatir][hedefSutun] > 1) {
        dusmanCan[hedefSatir][hedefSutun]--;
        oyuncu->kalanHamle--;
        snprintf(mesaj, sizeof(mesaj), "Dusman tasina vurdun! Kalan cani: %d", dusmanCan[hedefSatir][hedefSutun]);
        return;
    }

    oyuncu->satir = hedefSatir;
    oyuncu->sutun = hedefSutun;
    oyuncu->kalanHamle--;

    switch (kod) {
        case TUZAK:
            dusmanCan[hedefSatir][hedefSutun] = 0;
            oyuncu->can -= TUZAK_HASAR;
            harita[hedefSatir][hedefSutun] = BOS;
            snprintf(mesaj, sizeof(mesaj), "Dusman tasi kirildi! -%d Can.", TUZAK_HASAR);
            break;
        case HAZINE:
            bolumAltin++;
            if (oyuncu->envanterSayaci < MAX_ENVANTER) {
                Hazine h = katalog[oyuncu->envanterSayaci % KATALOG_SAYI];
                h.toplandiMi = true;
                oyuncu->envanter[oyuncu->envanterSayaci] = h;
                oyuncu->envanterSayaci++;
                if (sariAnahtarVar(*oyuncu) && bolumAltin == GEREKLI_ALTIN) {
                    strcpy(mesaj, "Mavi Anahtar + 2 Altin -> SARI ANAHTAR olustu! Kapi acildi!");
                } else {
                    snprintf(mesaj, sizeof(mesaj), "Altin alindi: %s (+%d) | Bolum: %d/%d",
                             h.isim, h.altinDegeri, bolumAltin, GEREKLI_ALTIN);
                }
            }
            harita[hedefSatir][hedefSutun] = BOS;
            break;
        case ANAHTAR:
            oyuncu->anahtarSayisi++;
            harita[hedefSatir][hedefSutun] = BOS;
            if (sariAnahtarVar(*oyuncu)) {
                strcpy(mesaj, "Mavi Anahtar + 2 Altin -> SARI ANAHTAR olustu! Kapi acildi!");
            } else {
                snprintf(mesaj, sizeof(mesaj), "Mavi Anahtar alindi! %d altin daha al.", GEREKLI_ALTIN - bolumAltin);
            }
            break;
        case HAMLE_TASI:
            oyuncu->kalanHamle += HAMLE_ARTIS;
            harita[hedefSatir][hedefSutun] = BOS;
            snprintf(mesaj, sizeof(mesaj), "Hamle tasi alindi! +%d Hamle.", HAMLE_ARTIS);
            break;
        case KAPI:
            bolumBitti = true;
            break;
        default:
            break;
    }
}

void filigranCiz(void) {
    DrawText("Berat - 26253049", EKRAN_W - 210, 14, 18, YELLOW);
    DrawText("Egemen - 25253023", EKRAN_W - 210, 42, 18, YELLOW);
}

void baslikCiz(void) {
    DrawRectangle(90, 65, 820, 515, (Color){ 24, 20, 42, 255 });
    DrawRectangleLines(90, 65, 820, 515, GOLD);
    DrawText("KHAENRI'AH ZINDANI", 270, 88, 40, GOLD);
    DrawText("Hazine Avi ve Satranc Macerasi", 315, 136, 22, SKYBLUE);
    DrawText("- W A S D / Ok tuslari: Hareket  |  I: Envanter & Bubble Sort", 160, 178, 17, RAYWHITE);
    DrawText("- 10 hamle ile basla, yesil (+) taslarla +9 hamle topla", 160, 204, 17, LIME);
    DrawText("- Mavi Anahtar + 2 Altin = Sari Anahtar (Magara kapisini acar)", 160, 230, 17, GOLD);
    DrawRectangle(310, 268, 380, 44, PURPLE);
    DrawRectangleLines(310, 268, 380, 44, GOLD);
    DrawText("Baslamak icin ENTER tusuna bas", 336, 280, 20, YELLOW);

    DrawRectangle(125, 332, 750, 225, (Color){ 16, 14, 28, 255 });
    DrawRectangleLines(125, 332, 750, 225, PURPLE);
    DrawText("GECMIS OYUN KAYITLARI (maceraci_rapor.txt)", 145, 344, 17, SKYBLUE);
    DrawLine(140, 368, 860, 368, PURPLE);
    if (raporSayisi == 0) {
        DrawText("Henuz kayitli oyun raporu yok.", 320, 425, 16, GRAY);
    } else {
        for (int i = 0; i < raporSayisi; i++) {
            DrawText(raporlar[i], 145, 380 + i * 27, 15, raporlar[i][0] == '[' ? YELLOW : LIGHTGRAY);
        }
    }
    filigranCiz();
}

void bitisCiz(Maceraci o) {
    int skor = skorHesapla(o);
    Hazine liste[MAX_ENVANTER];
    for (int i = 0; i < o.envanterSayaci; i++) liste[i] = o.envanter[i];
    if (siraMod == SIRA_ALTIN) altinaGoreSirala(liste, o.envanterSayaci);
    else if (siraMod == SIRA_AGIRLIK) agirligaGoreSirala(liste, o.envanterSayaci);

    DrawRectangle(90, 75, 820, 490, (Color){ 24, 20, 42, 255 });
    DrawRectangleLines(90, 75, 820, 490, kazandi ? GREEN : RED);

    if (kazandi) {
        DrawText("TEBRIKLER! KAZANDIN!", 270, 95, 36, GREEN);
    } else {
        DrawText("OYUN BITTI!", 380, 95, 38, RED);
        DrawText(o.can <= 0 ? "Canin tukendi!" : "Hamlen bitti!", 415, 138, 20, ORANGE);
    }

    DrawText(TextFormat("Bolum: %d/%d  |  Hamle: %d  |  Hazine: %d  |  Toplam Altin: %d",
             bolum, TOPLAM_BOLUM, o.kalanHamle, o.envanterSayaci, skor), 135, 175, 19, GOLD);

    DrawText("[0] Ham (Sirasiz)", 140, 212, 17, siraMod == SIRA_HAM ? YELLOW : GRAY);
    DrawText("[1] Altin (Buyuk->Kucuk)", 340, 212, 17, siraMod == SIRA_ALTIN ? YELLOW : GRAY);
    DrawText("[2] Agirlik (Kucuk->Buyuk)", 600, 212, 17, siraMod == SIRA_AGIRLIK ? YELLOW : GRAY);

    DrawLine(130, 240, 870, 240, PURPLE);
    DrawText("#", 145, 248, 17, SKYBLUE);
    DrawText("Hazine Adi", 200, 248, 17, SKYBLUE);
    DrawText("Altin Degeri", 470, 248, 17, SKYBLUE);
    DrawText("Agirlik", 690, 248, 17, SKYBLUE);
    DrawLine(130, 272, 870, 272, PURPLE);

    if (o.envanterSayaci == 0) {
        DrawText("Hic hazine toplanmadi.", 380, 320, 20, GRAY);
    } else {
        for (int i = 0; i < o.envanterSayaci; i++) {
            int y = 282 + i * 24;
            DrawText(TextFormat("%d.", i + 1), 145, y, 17, RAYWHITE);
            DrawText(liste[i].isim, 200, y, 17, RAYWHITE);
            DrawText(TextFormat("%d Altin", liste[i].altinDegeri), 470, y, 17, GOLD);
            DrawText(TextFormat("%d kg", liste[i].agirlik), 690, y, 17, LIME);
        }
    }

    DrawText("Tekrar oynamak icin ENTER  |  Ana Menu icin M", 250, 525, 20, YELLOW);
    filigranCiz();
}

void envanterPanelCiz(Maceraci o) {
    DrawRectangle(0, 0, EKRAN_W, EKRAN_H, (Color){ 0, 0, 0, 170 });
    DrawRectangle(110, 90, 780, 440, (Color){ 24, 20, 44, 255 });
    DrawRectangleLines(110, 90, 780, 440, GOLD);

    DrawText("ENVANTER VE KABARCIK SIRALAMA (BUBBLE SORT)", 175, 110, 24, GOLD);
    if (sariAnahtarVar(o)) DrawText("Anahtar: SARI ANAHTAR (Magara Kapisi Acik!)", 145, 146, 17, GOLD);
    else if (o.anahtarSayisi > 0) DrawText(TextFormat("Anahtar: MAVI ANAHTAR (Sari icin %d/2 Altin)", bolumAltin), 145, 146, 17, SKYBLUE);
    else DrawText("Anahtar: Yok", 145, 146, 17, GRAY);

    DrawText("[0] Ham (Sirasiz)", 145, 172, 17, siraMod == SIRA_HAM ? YELLOW : GRAY);
    DrawText("[1] Altin (Buyuk->Kucuk)", 345, 172, 17, siraMod == SIRA_ALTIN ? YELLOW : GRAY);
    DrawText("[2] Agirlik (Kucuk->Buyuk)", 605, 172, 17, siraMod == SIRA_AGIRLIK ? YELLOW : GRAY);

    Hazine liste[MAX_ENVANTER];
    for (int i = 0; i < o.envanterSayaci; i++) liste[i] = o.envanter[i];
    if (siraMod == SIRA_ALTIN) altinaGoreSirala(liste, o.envanterSayaci);
    else if (siraMod == SIRA_AGIRLIK) agirligaGoreSirala(liste, o.envanterSayaci);

    DrawLine(140, 200, 860, 200, PURPLE);
    DrawText("Sira", 155, 208, 18, SKYBLUE);
    DrawText("Altin Turu", 240, 208, 18, SKYBLUE);
    DrawText("Altin Degeri", 490, 208, 18, SKYBLUE);
    DrawText("Agirlik", 700, 208, 18, SKYBLUE);
    DrawLine(140, 234, 860, 234, PURPLE);

    if (o.envanterSayaci == 0) {
        DrawText("Envanterde henuz altin yok.", 320, 315, 20, LIGHTGRAY);
    } else {
        for (int i = 0; i < o.envanterSayaci; i++) {
            int y = 246 + i * 25;
            DrawText(TextFormat("%d.", i + 1), 160, y, 18, RAYWHITE);
            DrawText(liste[i].isim, 240, y, 18, RAYWHITE);
            DrawText(TextFormat("%d Altin", liste[i].altinDegeri), 490, y, 18, GOLD);
            DrawText(TextFormat("%d kg", liste[i].agirlik), 700, y, 18, LIME);
        }
    }

    DrawText("Kapatmak icin I tusuna bas  |  0 / 1 / 2 ile siralamayi degistir", 205, 495, 18, YELLOW);
    filigranCiz();
}

void haritaCiz(int harita[SATIR][SUTUN], Maceraci o) {
    for (int i = 0; i < SATIR; i++) {
        for (int j = 0; j < SUTUN; j++) {
            int x = HARITA_X + j * KARE;
            int y = HARITA_Y + i * KARE;

            if ((i + j) % 2 == 0) {
                if (gorseller.zeminAcik.hazir) kareGorselCiz(gorseller.zeminAcik, x, y);
                else DrawRectangle(x, y, KARE, KARE, (Color){ 94, 111, 181, 255 });
            } else {
                if (gorseller.zeminKoyu.hazir) kareGorselCiz(gorseller.zeminKoyu, x, y);
                else DrawRectangle(x, y, KARE, KARE, (Color){ 78, 94, 158, 255 });
            }

            int kod = harita[i][j];
            if (kod == DUVAR) {
                if (gorseller.duvar.hazir) kareGorselCiz(gorseller.duvar, x, y);
                else {
                    DrawRectangle(x + 2, y + 2, KARE - 4, KARE - 4, (Color){ 42, 22, 34, 255 });
                    DrawRectangleLines(x + 2, y + 2, KARE - 4, KARE - 4, (Color){ 72, 42, 60, 255 });
                }
            } else if (kod == TUZAK) {
                int kalan = dusmanCan[i][j];
                if (kalan >= 2 && gorseller.dusmanTam.hazir) kareGorselCiz(gorseller.dusmanTam, x, y);
                else if (kalan == 1 && gorseller.dusmanCatlak.hazir) kareGorselCiz(gorseller.dusmanCatlak, x, y);
                else {
                    DrawCircle(x + KARE / 2, y + KARE / 2, 15, kalan >= 2 ? RED : ORANGE);
                    DrawCircleLines(x + KARE / 2, y + KARE / 2, 15, WHITE);
                }
            } else if (kod == HAZINE) {
                if (gorseller.altin.hazir) kareGorselCiz(gorseller.altin, x, y);
                else {
                    DrawRectangle(x + 12, y + 12, KARE - 24, KARE - 24, GOLD);
                    DrawRectangleLines(x + 12, y + 12, KARE - 24, KARE - 24, WHITE);
                }
            } else if (kod == ANAHTAR) {
                if (gorseller.anahtarMavi.hazir) kareGorselCiz(gorseller.anahtarMavi, x, y);
                else {
                    DrawCircle(x + KARE / 2, y + KARE / 2, 13, SKYBLUE);
                    DrawText("A", x + 18, y + 14, 20, DARKBLUE);
                }
            } else if (kod == HAMLE_TASI) {
                if (gorseller.hamleTasi.hazir) kareGorselCiz(gorseller.hamleTasi, x, y);
                else {
                    DrawCircle(x + KARE / 2, y + KARE / 2, 13, (Color){ 228, 255, 254, 255 });
                    DrawCircleLines(x + KARE / 2, y + KARE / 2, 13, WHITE);
                    DrawText("+", x + 18, y + 12, 22, (Color){ 25, 65, 55, 255 });
                }
            } else if (kod == KAPI) {
                bool acik = sariAnahtarVar(o);
                if (acik && gorseller.kapiAcik.hazir) kareGorselCiz(gorseller.kapiAcik, x, y);
                else if (!acik && gorseller.kapiKilitli.hazir) kareGorselCiz(gorseller.kapiKilitli, x, y);
                else {
                    DrawRectangle(x + 6, y + 4, KARE - 12, KARE - 8, (Color){ 206, 187, 173, 255 });
                    DrawRectangleLines(x + 6, y + 4, KARE - 12, KARE - 8, acik ? GOLD : (Color){ 42, 22, 34, 255 });
                    DrawText("K", x + 18, y + 14, 20, acik ? GOLD : (Color){ 42, 22, 34, 255 });
                }
            }
        }
    }

    int ox = HARITA_X + o.sutun * KARE;
    int oy = HARITA_Y + o.satir * KARE;
    if (gorseller.oyuncu.hazir) {
        kareGorselCiz(gorseller.oyuncu, ox, oy);
    } else {
        DrawCircle(ox + KARE / 2, oy + KARE / 2, 16, (Color){ 100, 220, 255, 255 });
        DrawCircleLines(ox + KARE / 2, oy + KARE / 2, 16, WHITE);
    }
}

void panelCiz(Maceraci o) {
    DrawRectangle(0, 0, EKRAN_W, 74, (Color){ 12, 10, 22, 255 });
    DrawLine(0, 74, EKRAN_W, 74, PURPLE);
    DrawText(TextFormat("KHAENRI'AH ZINDANI - BOLUM %d / %d", bolum, TOPLAM_BOLUM), 20, 12, 22, GOLD);
    DrawText(TextFormat("Hamle: %d | Can: %d | Hak: %d | Altin: %d (%d/%d)",
             o.kalanHamle, o.can, dogumHakki, skorHesapla(o), bolumAltin, GEREKLI_ALTIN), 20, 44, 18, RAYWHITE);
    if (sariAnahtarVar(o)) {
        if (gorseller.anahtarSari.hazir) {
            Rectangle k = { 0, 0, (float)gorseller.anahtarSari.doku.width, (float)gorseller.anahtarSari.doku.height };
            DrawTexturePro(gorseller.anahtarSari.doku, k, (Rectangle){ 532, 38, 26, 26 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
        }
        DrawText("SARI ANAHTAR!", 562, 44, 18, GOLD);
    } else if (o.anahtarSayisi > 0) {
        if (gorseller.anahtarMavi.hazir) {
            Rectangle k = { 0, 0, (float)gorseller.anahtarMavi.doku.width, (float)gorseller.anahtarMavi.doku.height };
            DrawTexturePro(gorseller.anahtarMavi.doku, k, (Rectangle){ 532, 38, 26, 26 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
        }
        DrawText("MAVI ANAHTAR", 562, 44, 18, SKYBLUE);
    } else {
        DrawText("Anahtar: Yok", 562, 44, 18, GRAY);
    }
    filigranCiz();

    int px = HARITA_X + SUTUN * KARE + 25;
    DrawText("KONTROLLER", px, 95, 18, GOLD);
    DrawText("W A S D / Oklar: Hareket", px, 118, 15, RAYWHITE);
    DrawText("I: Envanter / Siralama", px, 138, 15, YELLOW);

    DrawText("SEMBOLLER", px, 165, 18, GOLD);
    DrawCircle(px + 10, 188, 7, (Color){ 100, 220, 255, 255 });
    DrawText("Oyuncu", px + 26, 180, 15, RAYWHITE);
    DrawCircle(px + 10, 213, 7, RED);
    DrawText("Dusman (2 Vurus)", px + 26, 205, 15, RAYWHITE);
    DrawCircle(px + 10, 238, 7, ORANGE);
    DrawText("Catlak Dusman (1)", px + 26, 230, 15, RAYWHITE);
    DrawCircle(px + 10, 263, 7, (Color){ 228, 255, 254, 255 });
    DrawText("Hamle Tasi (+9)", px + 26, 255, 15, RAYWHITE);
    DrawRectangle(px + 4, 283, 12, 12, GOLD);
    DrawText("Altin", px + 26, 281, 15, RAYWHITE);
    DrawCircle(px + 10, 313, 7, SKYBLUE);
    DrawText("Mavi Anahtar", px + 26, 305, 15, RAYWHITE);
    DrawRectangle(px + 4, 333, 12, 12, (Color){ 206, 187, 173, 255 });
    DrawText("Cikis Kapisi", px + 26, 331, 15, RAYWHITE);

    DrawText("ENVANTER", px, 368, 18, GOLD);
    if (sariAnahtarVar(o)) DrawText("- Sari Anahtar", px, 394, 15, GOLD);
    else if (o.anahtarSayisi > 0) DrawText("- Mavi Anahtar", px, 394, 15, SKYBLUE);
    else DrawText("- Anahtar: Yok", px, 394, 15, GRAY);
    for (int i = 0; i < o.envanterSayaci && i < 8; i++) {
        DrawText(TextFormat("- %s (%d)", o.envanter[i].isim, o.envanter[i].altinDegeri),
                 px, 418 + i * 20, 15, YELLOW);
    }

    int altY = HARITA_Y + SATIR * KARE + 12;
    DrawRectangle(HARITA_X, altY, SUTUN * KARE, 30, (Color){ 25, 22, 42, 255 });
    DrawRectangleLines(HARITA_X, altY, SUTUN * KARE, 30, PURPLE);
    DrawText(mesaj, HARITA_X + 10, altY + 6, 17, YELLOW);
}

int main(void) {
    InitWindow(EKRAN_W, EKRAN_H, "Khaenri'ah Zindani - CENG111");
    SetTargetFPS(60);

    int harita[SATIR][SUTUN] = { 0 };
    Maceraci oyuncu = { 0 };
    bool yuklendi = true;
    gorselleriYukle();
    raporlariOku();

    while (!WindowShouldClose()) {
        switch (durum) {
            case BASLIK:
                if (IsKeyPressed(KEY_ENTER)) {
                    yuklendi = oyunuBaslat(harita, &oyuncu);
                    durum = OYNANIYOR;
                }
                break;

            case OYNANIYOR:
                if (yuklendi) {
                    if (IsKeyPressed(KEY_I)) envanterAcik = !envanterAcik;

                    if (envanterAcik) {
                        if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) siraMod = SIRA_HAM;
                        if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) siraMod = SIRA_ALTIN;
                        if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) siraMod = SIRA_AGIRLIK;
                    } else {
                        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir - 1, oyuncu.sutun);
                        else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir + 1, oyuncu.sutun);
                        else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir, oyuncu.sutun - 1);
                        else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir, oyuncu.sutun + 1);

                        if (bolumBitti) {
                            if (bolum < TOPLAM_BOLUM) {
                                yuklendi = bolumYukle(bolum + 1, harita, &oyuncu);
                            } else {
                                kazandi = true;
                                bolumBitti = false;
                                siraMod = SIRA_ALTIN;
                                raporYaz(oyuncu, true);
                                durum = BITTI;
                            }
                        } else if (oyuncu.can <= 0 || oyuncu.kalanHamle <= 0) {
                            if (dogumHakki > 0) {
                                yuklendi = yenidenDog(harita, &oyuncu);
                            } else {
                                kazandi = false;
                                siraMod = SIRA_ALTIN;
                                raporYaz(oyuncu, false);
                                durum = BITTI;
                            }
                        }
                    }
                }
                break;

            case BITTI:
                if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) siraMod = SIRA_HAM;
                if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) siraMod = SIRA_ALTIN;
                if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) siraMod = SIRA_AGIRLIK;

                if (IsKeyPressed(KEY_ENTER)) {
                    yuklendi = oyunuBaslat(harita, &oyuncu);
                    durum = OYNANIYOR;
                } else if (IsKeyPressed(KEY_M)) {
                    durum = BASLIK;
                }
                break;
        }

        BeginDrawing();
            ClearBackground((Color){ 15, 13, 26, 255 });
            if (durum == BASLIK) {
                baslikCiz();
            } else if (durum == OYNANIYOR) {
                if (yuklendi) {
                    panelCiz(oyuncu);
                    haritaCiz(harita, oyuncu);
                    if (envanterAcik) envanterPanelCiz(oyuncu);
                } else {
                    DrawText("HATA: Bolum dosyasi bulunamadi!", 220, 280, 26, RED);
                    filigranCiz();
                }
            } else {
                bitisCiz(oyuncu);
            }
        EndDrawing();
    }

    gorselleriTemizle();
    CloseWindow();
    return 0;
}
