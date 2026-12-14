// ============================================================================
// CENG111 Donem Projesi - Alternatif 1: Zindan Macerasi ve Hazine Avi
// Tema : Khaenri'ah / Satranc Tahtasi (Hamle Tabanli)
// Ekip : Berat (26253049) & Egemen (25253023)
// ADIM 4+: 10 baslangic hamlesi, haritada toplanabilir hamle tasi (6) ve sade envanter
// ============================================================================

#include "raylib.h"   // Pencere acmak, sekil/yazi cizmek ve klavyeyi okumak icin
#include <stdio.h>    // Dosya okuma/yazma (fopen, fscanf, fclose) ve snprintf icin
#include <stdbool.h>  // bool (true / false) tipini kullanabilmek icin
#include <string.h>   // Yazi kopyalama (strcpy) icin

// --- SABITLER (Canli degisiklikte sayilari buradan tek seferde degistirebiliriz) ---
#define EKRAN_GENISLIK      1000   // Pencerenin piksel cinsinden genisligi
#define EKRAN_YUKSEKLIK     620    // Pencerenin piksel cinsinden yuksekligi

#define SATIR_SAYISI        10     // Foyde zorunlu harita satir sayisi
#define SUTUN_SAYISI        15     // Foyde zorunlu harita sutun sayisi
#define KARE_BOYUTU         48     // Ekrandaki her bir karenin boyutu (48x48 piksel)

#define HARITA_BASLANGIC_X  40     // Haritanin soldan baslama konumu (piksel)
#define HARITA_BASLANGIC_Y  90     // Haritanin yukaridan baslama konumu (ust panelden sonra)

#define TOPLAM_BOLUM        3      // Toplam bolum sayisi (bolum1.txt, bolum2.txt, bolum3.txt)
#define BASLANGIC_HAMLE     10     // Her bolum basindaki hamle hakki
#define HAMLE_BONUSU        9      // Haritadan toplanan her hamle tasinin verdigi hak
#define BASLANGIC_CAN       2      // Her denemedeki can sayisi (dusman kirinca 1 azalir)
#define BOLUM_DOGUM_HAKKI   1      // Her bolumde kac defa yanip baslangicta tekrar dogabilecegi
#define DUSMAN_CANI         2      // Bir dusman tasini kirmak icin gereken vurus sayisi
#define TUZAK_HASARI        1      // Dusman tasi kirilirken oyuncunun kaybetigi can
#define GEREKLI_ALTIN       2      // Mavi anahtarin Sari Anahtar olmasi icin gereken altin sayisi

#define ENVANTER_KAPASITE   10     // Envanterde tutulabilecek maksimum hazine sayisi
#define KATALOG_BOYUTU      5      // Sabit hazine katalogundaki hazine sayisi
#define MAX_RAPOR_SATIR     6      // Acilis ekraninda gosterilecek son rapor satir sayisi
#define RAPOR_DOSYA_ADI     "maceraci_rapor.txt" // Foyde zorunlu kayit dosyasi adi

// --- OYUN DURUMLARI (Foyde zorunlu en az 3 durum) ---
#define DURUM_BASLIK        0      // Acilis / Ana Menu ekrani
#define DURUM_OYNANIYOR     1      // Zindan oynanis ekrani
#define DURUM_BITTI         2      // Oyun Bitti veya Kazandin ekrani

// --- SIRALAMA MODLARI (Bubble Sort paneli icin) ---
#define SIRA_HAM            0      // Toplandigi sirayla (sirasiz ham liste)
#define SIRA_ALTIN          1      // Altin degerine gore buyukten kucuge (Bubble Sort)
#define SIRA_AGIRLIK        2      // Agirliga gore kucukten buyuge (Bubble Sort)

// --- HARITA HUCRE KODLARI (bolum1.txt, bolum2.txt, bolum3.txt icindeki sayilar) ---
#define HUCRE_BOS           0      // Yurulenebilir bos satranc karesi
#define HUCRE_DUVAR         1      // Gecilemez duvar / antik sutun (hamle harcamaz)
#define HUCRE_TUZAK         2      // Dusman satranc tasi / tuzak (2 canli)
#define HUCRE_HAZINE        3      // Toplanabilir hazine / run
#define HUCRE_ANAHTAR       4      // Cikis kapisini acan anahtar
#define HUCRE_BASLANGIC     5      // Oyuncunun baslangic konumu
#define HUCRE_HAMLE         6      // Toplanabilir hamle tasi (+10 hamle hakki)
#define HUCRE_KAPI          9      // Kilitli cikis kapisi

// --- VERI YAPILARI (struct) - Foyde istenen yapilar ---

// Toplanan her bir hazinenin bilgilerini bir arada tutan paket
typedef struct {
    int id;                 // Hazinenin numarasi
    char isim[20];          // Hazinenin adi
    int agirlik;            // Hazinenin agirligi
    int altinDegeri;        // Hazinenin altin degeri (skor icin)
    bool toplandiMi;        // Toplandi mi bilgisi
} Hazine;

// Oyuncunun (maceracinin) tum bilgilerini bir arada tutan paket
typedef struct {
    int satir;                           // Harita matrisindeki Y indisi (0..9)
    int sutun;                           // Harita matrisindeki X indisi (0..14)
    int kalanHamle;                      // Kalan hamle hakki
    int can;                             // Kalan can sayisi
    int anahtarSayisi;                   // Toplanan anahtar sayisi
    Hazine envanter[ENVANTER_KAPASITE];  // Toplanan hazinelerin tutuldugu dizi
    int envanterSayaci;                  // Envanterde kac hazine oldugu
} Maceraci;

// Bir PNG gorselini (Aseprite cizimi) ve hazir olup olmadigini tutan yapi
typedef struct {
    Texture2D doku;         // Ekran kartina yuklenen PNG dokusu
    bool hazir;             // Dosya dolu cizilmisse true, bos taslaksa false
} Gorsel;

// Oyundaki 12 parcanin gorsellerini tek yerde tutan paket
typedef struct {
    Gorsel oyuncu;
    Gorsel dusmanTam;
    Gorsel dusmanCatlak;
    Gorsel zeminAcik;
    Gorsel zeminKoyu;
    Gorsel duvar;
    Gorsel altin;
    Gorsel anahtarMavi;
    Gorsel anahtarSari;
    Gorsel hamleTasi;
    Gorsel kapiKilitli;
    Gorsel kapiAcik;
} OyunGorselleri;

// --- SABIT HAZINE KATALOGU (Sadece Altin cesitleri - Bubble Sort icin farkli deger/agirlik) ---
// Haritada 3 (Altin) alindiginda buradan sirayla envantere eklenir
Hazine katalog[KATALOG_BOYUTU] = {
    { 1, "Altin (Kucuk)",  2, 100, false },
    { 2, "Altin (Kulce)",  5, 250, false },
    { 3, "Altin (Sikke)",  1, 150, false },
    { 4, "Altin (Sandik)", 6, 350, false },
    { 5, "Altin (Saf)",    3, 200, false }
};

// Her karedeki dusman tasinin kalan canini tutan 2 boyutlu dizi
int dusmanCan[SATIR_SAYISI][SUTUN_SAYISI] = { 0 };

// Oyun ilerleyisi ile ilgili durum degiskenleri
int oyunDurumu = DURUM_BASLIK;   // Oyun Baslik Ekrani ile baslar
int mevcutBolum = 1;             // Su an oynanan bolum (1, 2 veya 3)
int bolumAltinSayisi = 0;        // Bu bolumde toplanan altin/hazine adedi (2 olunca Sari Anahtar!)
int bolumDogumHakki = BOLUM_DOGUM_HAKKI; // Mevcut bolumde kalan yeniden dogma hakki (2)
int bolumBasiEnvanter = 0;       // Yeniden dogarken onceki bolum altinlarini korumak icin kayit
bool bolumGecildi = false;       // Bulunulan bolumun kapisindan gecildi mi?
bool oyunKazandi = false;        // Tum bolumler bitirilip oyun kazanildi mi?
bool envanterAcik = false;       // I tusu ile acilan Envanter/Bubble Sort paneli acik mi?
int siralamaModu = SIRA_HAM;     // 0: Ham, 1: Altin (Buyuk->Kucuk), 2: Agirlik (Kucuk->Buyuk)
char bilgiMesaji[100] = "Mavi Anahtar + 2 Altin = Sari Anahtar! Kapiyi o acar.";

// Dosyadan (maceraci_rapor.txt) okunan gecmis kayit satirlari (kalicilik icin)
char gecmisRapor[MAX_RAPOR_SATIR][120];
int gecmisRaporSayisi = 0;

// Aseprite PNG gorsellerini tutan degisken (oyun basinda 1 kez yuklenir)
OyunGorselleri gorseller = { 0 };

// ----------------------------------------------------------------------------
// GORSEL YUKLEME (ADIM 7): Tek bir PNG dosyasini yukler (bos taslaksa atlar)
// NOT: LoadTexture asla oyun dongusunun icinde cagrilmaz! Sadece baslangicta 1 kez.
// ----------------------------------------------------------------------------
Gorsel TekGorselYukle(const char *dosyaYolu)
{
    Gorsel g = { 0 };
    g.hazir = false;

    if (!FileExists(dosyaYolu))
    {
        return g;
    }

    // Resmi RAM'e yukle ve icinde boyanmis (seffaf olmayan) en az 1 piksel var mi bak
    Image resim = LoadImage(dosyaYolu);
    bool doluMu = false;

    for (int y = 0; y < resim.height && !doluMu; y++)
    {
        for (int x = 0; x < resim.width && !doluMu; x++)
        {
            if (GetImageColor(resim, x, y).a > 0)
            {
                doluMu = true; // Aseprite'ta cizilmis!
            }
        }
    }

    // Eger ici boyanmissa ekran kartina doku olarak yukle ve piksel art filtresi uygula
    if (doluMu)
    {
        g.doku = LoadTextureFromImage(resim);
        SetTextureFilter(g.doku, TEXTURE_FILTER_POINT); // Piksel art bulaniklasmasin
        g.hazir = true;
    }

    UnloadImage(resim); // RAM'deki gecici resmi temizle
    return g;
}

// Tum Aseprite PNG dosyalarini assets/ klasorunden yukler (oyun basinda 1 kez)
void GorselleriYukle(void)
{
    gorseller.oyuncu       = TekGorselYukle("assets/oyuncu/oyuncu.png");
    gorseller.dusmanTam    = TekGorselYukle("assets/dusman/dusman_tam.png");
    gorseller.dusmanCatlak = TekGorselYukle("assets/dusman/dusman_catlak.png");
    gorseller.zeminAcik    = TekGorselYukle("assets/zemin/zemin_acik.png");
    gorseller.zeminKoyu    = TekGorselYukle("assets/zemin/zemin_koyu.png");
    gorseller.duvar        = TekGorselYukle("assets/duvar/duvar.png");
    gorseller.altin        = TekGorselYukle("assets/altin/altin.png");
    gorseller.anahtarMavi  = TekGorselYukle("assets/anahtar/anahtar_mavi.png");
    gorseller.anahtarSari  = TekGorselYukle("assets/anahtar/anahtar_sari.png");
    gorseller.hamleTasi    = TekGorselYukle("assets/hamle/hamle_tasi.png");
    gorseller.kapiKilitli  = TekGorselYukle("assets/kapi/kapi_kilitli.png");
    gorseller.kapiAcik     = TekGorselYukle("assets/kapi/kapi_acik.png");
}

// Oyun kapanirken yuklenen tum dokulari bellekten temizler (foyde zorunlu!)
void GorselleriTemizle(void)
{
    if (gorseller.oyuncu.hazir)       UnloadTexture(gorseller.oyuncu.doku);
    if (gorseller.dusmanTam.hazir)    UnloadTexture(gorseller.dusmanTam.doku);
    if (gorseller.dusmanCatlak.hazir) UnloadTexture(gorseller.dusmanCatlak.doku);
    if (gorseller.zeminAcik.hazir)    UnloadTexture(gorseller.zeminAcik.doku);
    if (gorseller.zeminKoyu.hazir)    UnloadTexture(gorseller.zeminKoyu.doku);
    if (gorseller.duvar.hazir)        UnloadTexture(gorseller.duvar.doku);
    if (gorseller.altin.hazir)        UnloadTexture(gorseller.altin.doku);
    if (gorseller.anahtarMavi.hazir)  UnloadTexture(gorseller.anahtarMavi.doku);
    if (gorseller.anahtarSari.hazir)  UnloadTexture(gorseller.anahtarSari.doku);
    if (gorseller.hamleTasi.hazir)    UnloadTexture(gorseller.hamleTasi.doku);
    if (gorseller.kapiKilitli.hazir)  UnloadTexture(gorseller.kapiKilitli.doku);
    if (gorseller.kapiAcik.hazir)     UnloadTexture(gorseller.kapiAcik.doku);
}

// 32x32 Aseprite PNG'sini haritadaki 48x48 kareye tam oturtarak cizer
void KareGorselCiz(Gorsel g, int x, int y)
{
    Rectangle kaynak = { 0, 0, (float)g.doku.width, (float)g.doku.height };
    Rectangle hedef  = { (float)x, (float)y, (float)KARE_BOYUTU, (float)KARE_BOYUTU };
    DrawTexturePro(g.doku, kaynak, hedef, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

// Mavi Anahtar ile birlikte en az 2 altin alindiysa Sari Anahtar hazirdir
bool SariAnahtarHazirMi(Maceraci oyuncu)
{
    return (oyuncu.anahtarSayisi > 0 && bolumAltinSayisi >= GEREKLI_ALTIN);
}

// ----------------------------------------------------------------------------
// KABARCIK SIRALAMA (BUBBLE SORT) 1: Altin degerine gore BUYUKTEN KUCUGE siralar
// ----------------------------------------------------------------------------
void BubbleSortAltin(Hazine dizi[], int adet)
{
    // Dis dongu: kac tur donecegimiz
    for (int i = 0; i < adet - 1; i++)
    {
        // Ic dongu: yan yana duran [j] ve [j + 1] elemanlarini karsilastir
        for (int j = 0; j < adet - 1 - i; j++)
        {
            // Buyukten kucuge: soldaki daha kucukse ikisinin yerini degistir
            if (dizi[j].altinDegeri < dizi[j + 1].altinDegeri)
            {
                Hazine gecici = dizi[j];     // Gecici degiskene sakla (deger kaybolmasin)
                dizi[j] = dizi[j + 1];
                dizi[j + 1] = gecici;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// KABARCIK SIRALAMA (BUBBLE SORT) 2: Agirliga gore KUCUKTEN BUYUGE siralar
// ----------------------------------------------------------------------------
void BubbleSortAgirlik(Hazine dizi[], int adet)
{
    for (int i = 0; i < adet - 1; i++)
    {
        for (int j = 0; j < adet - 1 - i; j++)
        {
            // Kucukten buyuge: soldaki daha buyukse ikisinin yerini degistir
            if (dizi[j].agirlik > dizi[j + 1].agirlik)
            {
                Hazine gecici = dizi[j];
                dizi[j] = dizi[j + 1];
                dizi[j + 1] = gecici;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// FONKSIYON 1: Envanterdeki tum hazinelerin toplam altin degerini hesaplar
// ----------------------------------------------------------------------------
int ToplamSkorHesapla(Maceraci oyuncu)
{
    int toplam = 0;

    // Envanterdeki her hazinenin altin degerini toplama ekle
    for (int i = 0; i < oyuncu.envanterSayaci; i++)
    {
        toplam += oyuncu.envanter[i].altinDegeri;
    }

    return toplam;
}

// ----------------------------------------------------------------------------
// DOSYA ISLEMLERI (ADIM 6): maceraci_rapor.txt dosyasindan gecmis kayitlari okur
// Oyun kapatilip yeniden acildiginda kayitlarin korundugunu gostermek icin kullanilir
// ----------------------------------------------------------------------------
void GecmisRaporlariYukle(void)
{
    gecmisRaporSayisi = 0;

    // Dosyayi okuma ("r") modunda ac
    FILE *dosya = fopen(RAPOR_DOSYA_ADI, "r");
    if (dosya == NULL)
    {
        return; // Dosya henuz olusturulmamissa sorun yok, bos kalsin
    }

    char satir[120];

    // Dosyadaki tum satirlari oku, sadece en son MAX_RAPOR_SATIR (6) satiri hafizada tut
    while (fgets(satir, sizeof(satir), dosya) != NULL)
    {
        // Satir sonundaki '\n' ve '\r' karakterlerini temizle
        satir[strcspn(satir, "\r\n")] = '\0';

        if (gecmisRaporSayisi < MAX_RAPOR_SATIR)
        {
            strcpy(gecmisRapor[gecmisRaporSayisi], satir);
            gecmisRaporSayisi++;
        }
        else
        {
            // Dizi dolduysa hepsini 1 yukari kaydir, yeni satiri en alta koy (son kayitlar gorunsun)
            for (int i = 0; i < MAX_RAPOR_SATIR - 1; i++)
            {
                strcpy(gecmisRapor[i], gecmisRapor[i + 1]);
            }
            strcpy(gecmisRapor[MAX_RAPOR_SATIR - 1], satir);
        }
    }

    fclose(dosya);
}

// ----------------------------------------------------------------------------
// DOSYA ISLEMLERI (ADIM 6): Oyun sonunda sirali hazineleri ve skoru dosyaya yazar
// ----------------------------------------------------------------------------
void RaporKaydet(Maceraci oyuncu, bool kazandiMi)
{
    // Dosyayi ekleme ("a" = append) modunda ac ki eski kayitlar silinmesin
    FILE *dosya = fopen(RAPOR_DOSYA_ADI, "a");
    if (dosya == NULL)
    {
        return;
    }

    // Hazineleri Bubble Sort ile altin degerine gore buyukten kucuge sirala
    Hazine sirali[ENVANTER_KAPASITE];
    for (int i = 0; i < oyuncu.envanterSayaci; i++)
    {
        sirali[i] = oyuncu.envanter[i];
    }
    BubbleSortAltin(sirali, oyuncu.envanterSayaci);

    int skor = ToplamSkorHesapla(oyuncu);

    // 1. satir: Ozet bilgi (Durum, Bolum, Kalan Hamle, Toplam Skor)
    fprintf(dosya, "[%s] Bolum:%d/%d | Hamle:%d | Skor:%d Altin\n",
            kazandiMi ? "KAZANDI" : "BITTI", mevcutBolum, TOPLAM_BOLUM, oyuncu.kalanHamle, skor);

    // 2. satir: Toplanan hazinelerin sirali listesi
    fprintf(dosya, "  Sirali Altinlar: ");
    if (oyuncu.envanterSayaci == 0)
    {
        fprintf(dosya, "Yok");
    }
    else
    {
        for (int i = 0; i < oyuncu.envanterSayaci; i++)
        {
            fprintf(dosya, "%s(%d)", sirali[i].isim, sirali[i].altinDegeri);
            if (i < oyuncu.envanterSayaci - 1) fprintf(dosya, ", ");
        }
    }
    fprintf(dosya, "\n");

    fclose(dosya);

    // Yeni yazilan kayit hemen gorunsun diye listeyi guncelle
    GecmisRaporlariYukle();
}

// ----------------------------------------------------------------------------
// FONKSIYON 2: Haritayi dosyadan (.txt) okur, oyuncuyu ve dusman canlarini kurar
// ----------------------------------------------------------------------------
bool HaritayiYukle(const char *dosyaAdi, int harita[SATIR_SAYISI][SUTUN_SAYISI], Maceraci *oyuncu)
{
    // Dosyayi okuma ("r" = read) modunda ac
    FILE *dosya = fopen(dosyaAdi, "r");

    // Dosya acilamadiysa (bulunamadiysa) false don
    if (dosya == NULL)
    {
        return false;
    }

    // 10 satir x 15 sutun boyunca dosyadaki sayilari tek tek harita dizisine oku
    for (int satir = 0; satir < SATIR_SAYISI; satir++)
    {
        for (int sutun = 0; sutun < SUTUN_SAYISI; sutun++)
        {
            fscanf(dosya, "%d", &harita[satir][sutun]);

            // Once bu karedeki dusman canini sifirla
            dusmanCan[satir][sutun] = 0;

            // Eger okunan kare 5 ise (Oyuncu Baslangic Konumu):
            if (harita[satir][sutun] == HUCRE_BASLANGIC)
            {
                oyuncu->satir = satir;            // Oyuncuyu bu satira yerlestir
                oyuncu->sutun = sutun;            // Oyuncuyu bu sutuna yerlestir
                harita[satir][sutun] = HUCRE_BOS; // Altindaki kareyi bos zemine cevir
            }
            // Eger okunan kare 2 ise (Dusman Tasi / Tuzak):
            else if (harita[satir][sutun] == HUCRE_TUZAK)
            {
                dusmanCan[satir][sutun] = DUSMAN_CANI; // Her dusman tasina 2 can ver
            }
        }
    }

    // Isimiz bitince dosyayi kapat
    fclose(dosya);
    return true;
}

// ----------------------------------------------------------------------------
// FONKSIYON 3: Belirtilen bolum numarasini (1, 2 veya 3) baslatir
// ----------------------------------------------------------------------------
bool BolumuBaslat(int bolumNo, int harita[SATIR_SAYISI][SUTUN_SAYISI], Maceraci *oyuncu)
{
    char dosyaAdi[30];
    snprintf(dosyaAdi, sizeof(dosyaAdi), "bolum%d.txt", bolumNo);

    // Yeni bolum icin hamle (10), can (2), anahtar, bolum altini ve 2 yeniden dogma hakkini kur
    mevcutBolum = bolumNo;
    bolumAltinSayisi = 0;
    bolumDogumHakki = BOLUM_DOGUM_HAKKI;
    bolumBasiEnvanter = oyuncu->envanterSayaci; // Onceki bolumlerden gelen altin sayisini hatirla
    bolumGecildi = false;
    oyuncu->kalanHamle = BASLANGIC_HAMLE;
    oyuncu->can = BASLANGIC_CAN;
    oyuncu->anahtarSayisi = 0;

    snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Bolum %d basladi! Mavi Anahtar + %d Altin -> Sari Anahtar!",
             bolumNo, GEREKLI_ALTIN);

    return HaritayiYukle(dosyaAdi, harita, oyuncu);
}

// ----------------------------------------------------------------------------
// FONKSIYON 3B: Oyuncu yandiginda (hakki varsa) mevcut bolumun baslangicinda yeniden dogar
// ----------------------------------------------------------------------------
bool BolumdeYenidenDog(int harita[SATIR_SAYISI][SUTUN_SAYISI], Maceraci *oyuncu)
{
    char dosyaAdi[30];
    snprintf(dosyaAdi, sizeof(dosyaAdi), "bolum%d.txt", mevcutBolum);

    // 1 yeniden dogma hakki kullan, bu bolumdeki ilerlemeyi sifirla ve baslangic karesine (5) don
    bolumDogumHakki--;
    bolumAltinSayisi = 0;
    oyuncu->envanterSayaci = bolumBasiEnvanter; // Onceki bolum altinlari korunur, bu bolum sifirlanir
    oyuncu->kalanHamle = BASLANGIC_HAMLE;
    oyuncu->can = BASLANGIC_CAN;
    oyuncu->anahtarSayisi = 0;

    snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Yandin! Baslangic noktasinda yeniden dogdun. (Kalan Hak: %d)",
             bolumDogumHakki);

    return HaritayiYukle(dosyaAdi, harita, oyuncu);
}

// ----------------------------------------------------------------------------
// FONKSIYON 4: Oyunu en bastan (Bolum 1'den) sifirlayarak baslatir
// ----------------------------------------------------------------------------
bool OyunuSifirla(int harita[SATIR_SAYISI][SUTUN_SAYISI], Maceraci *oyuncu)
{
    oyuncu->envanterSayaci = 0;
    oyunKazandi = false;
    bolumGecildi = false;
    envanterAcik = false;
    siralamaModu = SIRA_HAM;

    return BolumuBaslat(1, harita, oyuncu);
}

// ----------------------------------------------------------------------------
// FONKSIYON 5: Oyuncuyu hedef kareye hareket ettirir (FOYDE ZORUNLU POINTER!)
// NOT: "Maceraci *oyuncu" isaretci oldugu icin oyuncu->satir seklinde yazariz.
//      Boylece kopyayi degil, main() icindeki gercek oyuncuyu degistiririz.
// ----------------------------------------------------------------------------
void KarakteriHareketEttir(Maceraci *oyuncu, int harita[SATIR_SAYISI][SUTUN_SAYISI], int hedefSatir, int hedefSutun)
{
    // 1) Hamle veya can bittiyse hareket etme
    if (oyuncu->kalanHamle <= 0 || oyuncu->can <= 0)
    {
        return;
    }

    // 2) Harita sinirlarinin disina cikmaya calisiyorsa hareket etme
    if (hedefSatir < 0 || hedefSatir >= SATIR_SAYISI || hedefSutun < 0 || hedefSutun >= SUTUN_SAYISI)
    {
        return;
    }

    // Hedef karedeki kodu oku
    int hedefKod = harita[hedefSatir][hedefSutun];

    // 3) Hedef kare DUVAR (1) ise gecme (foy kurali: duvara carpmak hamle harcamaz)
    if (hedefKod == HUCRE_DUVAR)
    {
        strcpy(bilgiMesaji, "Duvar! Buradan gecilemez (hamle harcanmadi).");
        return;
    }

    // 4) Hedef kare KAPI (9) ise ve Sari Anahtar hazir degilse gecme
    if (hedefKod == HUCRE_KAPI && !SariAnahtarHazirMi(*oyuncu))
    {
        snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Kapi kilitli! Sari Anahtar (Mavi Anahtar + %d Altin) gerekli.",
                 GEREKLI_ALTIN);
        return;
    }

    // 5) Hedef kare DUSMAN TASI (2) ise ve cani 1'den fazlaysa:
    //    Once vurup catlatiriz! 1 hamle gider ama karakter yerinde kalir.
    if (hedefKod == HUCRE_TUZAK && dusmanCan[hedefSatir][hedefSutun] > 1)
    {
        dusmanCan[hedefSatir][hedefSutun]--; // Dusmanin canini 1 azalt (2 -> 1)
        oyuncu->kalanHamle--;                // Vurus yapmak 1 hamle harcar
        snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Dusman tasina vurdun! Kalan cani: %d (1 hamle)",
                 dusmanCan[hedefSatir][hedefSutun]);
        return;
    }

    // 6) Gecerli hareket: oyuncuyu yeni kareye tasi ve 1 hamle dus
    oyuncu->satir = hedefSatir;
    oyuncu->sutun = hedefSutun;
    oyuncu->kalanHamle--;

    // 7) Bastigimiz karenin etkisini uygula (switch-case ile okunakli kontrol)
    switch (hedefKod)
    {
        case HUCRE_TUZAK:
            // Dusman tasinin son canini da bitirip kirdik!
            dusmanCan[hedefSatir][hedefSutun] = 0;
            oyuncu->can -= TUZAK_HASARI;                // Kirarken 1 can kaybettik
            harita[hedefSatir][hedefSutun] = HUCRE_BOS; // Tas kirildi, kare bosaldi
            snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Dusman tasi kirildi! -%d Can.", TUZAK_HASARI);
            break;

        case HUCRE_HAZINE:
            // Bu bolumde toplanan altin sayisini artir
            bolumAltinSayisi++;

            // Envanterde yer varsa katalogdan siradaki hazineyi ekle
            if (oyuncu->envanterSayaci < ENVANTER_KAPASITE)
            {
                int katalogIndeks = oyuncu->envanterSayaci % KATALOG_BOYUTU;
                Hazine yeniHazine = katalog[katalogIndeks];
                yeniHazine.toplandiMi = true;

                oyuncu->envanter[oyuncu->envanterSayaci] = yeniHazine;
                oyuncu->envanterSayaci++;

                // Mavi anahtar zaten varsa ve 2. altini simdi aldiysa Sari Anahtar olustu!
                if (SariAnahtarHazirMi(*oyuncu) && bolumAltinSayisi == GEREKLI_ALTIN)
                {
                    strcpy(bilgiMesaji, "Mavi Anahtar + 2 Altin -> SARI ANAHTAR olustu! Kapi acildi!");
                }
                else
                {
                    snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Altin alindi: %s (+%d) | Bolum Altini: %d/%d",
                             yeniHazine.isim, yeniHazine.altinDegeri, bolumAltinSayisi, GEREKLI_ALTIN);
                }
            }
            harita[hedefSatir][hedefSutun] = HUCRE_BOS; // Hazine toplandi, yerden kalkti
            break;

        case HUCRE_ANAHTAR:
            // Mavi anahtari al ve yerden kaldir
            oyuncu->anahtarSayisi++;
            harita[hedefSatir][hedefSutun] = HUCRE_BOS;

            // Eger 2 altin zaten toplandiysa hemen Sari Anahtar'a donusur!
            if (SariAnahtarHazirMi(*oyuncu))
            {
                strcpy(bilgiMesaji, "Mavi Anahtar + 2 Altin -> SARI ANAHTAR olustu! Kapi acildi!");
            }
            else
            {
                snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Mavi Anahtar alindi! Sari Anahtar icin %d altin daha al.",
                         GEREKLI_ALTIN - bolumAltinSayisi);
            }
            break;

        case HUCRE_HAMLE:
            // Hamle tasi toplandi: oyuncuya +10 ekstra hamle hakki ver!
            oyuncu->kalanHamle += HAMLE_BONUSU;
            harita[hedefSatir][hedefSutun] = HUCRE_BOS;
            snprintf(bilgiMesaji, sizeof(bilgiMesaji), "Hamle tasi alindi! +%d Hamle hakki.", HAMLE_BONUSU);
            break;

        case HUCRE_KAPI:
            // Anahtar vardi, kapidan gectik -> bolum tamamlandi!
            bolumGecildi = true;
            break;

        default:
            // Bos kareye basildiysa ozel bir olay yok
            break;
    }
}

// ----------------------------------------------------------------------------
// FONKSIYON 6: FOYDE ZORUNLU FILIGRAN (Tum ekranlarda sag ustte gorunur)
// ----------------------------------------------------------------------------
void FiligranCiz(void)
{
    DrawText("Berat - 26253049", EKRAN_GENISLIK - 210, 14, 18, YELLOW);
    DrawText("Egemen - 25253023", EKRAN_GENISLIK - 210, 42, 18, YELLOW);
}

// ----------------------------------------------------------------------------
// FONKSIYON 7: Baslik (Ana Menu) ekranini cizer
// ----------------------------------------------------------------------------
void BaslikEkraniniCiz(void)
{
    DrawRectangle(90, 65, 820, 515, (Color){ 24, 20, 42, 255 });
    DrawRectangleLines(90, 65, 820, 515, GOLD);

    DrawText("KHAENRI'AH ZINDANI", 270, 88, 40, GOLD);
    DrawText("Hazine Avi ve Satranc Macerasi", 315, 136, 22, SKYBLUE);

    DrawText("- W A S D / Ok tuslari: Hareket  |  I: Envanter & Bubble Sort", 160, 178, 17, RAYWHITE);
    DrawText("- 10 hamle ile basla, yesil (+) taslarla +9 hamle topla", 160, 204, 17, LIME);
    DrawText("- Mavi Anahtar + 2 Altin = Sari Anahtar (Magara kapisini acar)", 160, 230, 17, GOLD);

    // Basla dugmesi
    DrawRectangle(310, 268, 380, 44, PURPLE);
    DrawRectangleLines(310, 268, 380, 44, GOLD);
    DrawText("Baslamak icin ENTER tusuna bas", 336, 280, 20, YELLOW);

    // Gecmis oyun kayitlari kutusu (maceraci_rapor.txt kalicilik kaniti)
    DrawRectangle(125, 332, 750, 225, (Color){ 16, 14, 28, 255 });
    DrawRectangleLines(125, 332, 750, 225, PURPLE);
    DrawText("GECMIS OYUN KAYITLARI (maceraci_rapor.txt)", 145, 344, 17, SKYBLUE);
    DrawLine(140, 368, 860, 368, PURPLE);

    if (gecmisRaporSayisi == 0)
    {
        DrawText("Henuz kayitli oyun raporu yok. Bir oyun bitince buraya kaydedilir.", 155, 425, 16, GRAY);
    }
    else
    {
        for (int i = 0; i < gecmisRaporSayisi; i++)
        {
            Color renk = (gecmisRapor[i][0] == '[') ? YELLOW : LIGHTGRAY;
            DrawText(gecmisRapor[i], 145, 380 + i * 27, 15, renk);
        }
    }

    FiligranCiz();
}

// ----------------------------------------------------------------------------
// FONKSIYON 8: Oyun Bitti veya Kazandin ekranini (sirali hazine tablosuyla) cizer
// ----------------------------------------------------------------------------
void OyunBittiEkraniniCiz(Maceraci oyuncu)
{
    int skor = ToplamSkorHesapla(oyuncu);

    // Envanteri kopyalayip secili Bubble Sort moduna gore sirala
    Hazine liste[ENVANTER_KAPASITE];
    for (int i = 0; i < oyuncu.envanterSayaci; i++)
    {
        liste[i] = oyuncu.envanter[i];
    }
    if (siralamaModu == SIRA_ALTIN) BubbleSortAltin(liste, oyuncu.envanterSayaci);
    else if (siralamaModu == SIRA_AGIRLIK) BubbleSortAgirlik(liste, oyuncu.envanterSayaci);

    DrawRectangle(90, 75, 820, 490, (Color){ 24, 20, 42, 255 });
    DrawRectangleLines(90, 75, 820, 490, oyunKazandi ? GREEN : RED);

    if (oyunKazandi)
    {
        DrawText("TEBRIKLER! KAZANDIN!", 270, 95, 36, GREEN);
    }
    else
    {
        DrawText("OYUN BITTI!", 380, 95, 38, RED);
        DrawText(oyuncu.can <= 0 ? "Canin tukendi!" : "Hamlen bitti!", 415, 138, 20, ORANGE);
    }

    // Sol kisim: istatistikler
    DrawText(TextFormat("Bolum: %d/%d  |  Hamle: %d  |  Hazine: %d  |  Toplam Altin: %d",
             mevcutBolum, TOPLAM_BOLUM, oyuncu.kalanHamle, oyuncu.envanterSayaci, skor),
             135, 175, 19, GOLD);

    // Siralama secenekleri (Bubble Sort karsilastirmasi)
    DrawText("[0] Ham (Sirasiz)", 140, 212, 17, (siralamaModu == SIRA_HAM) ? YELLOW : GRAY);
    DrawText("[1] Altin (Buyuk->Kucuk)", 340, 212, 17, (siralamaModu == SIRA_ALTIN) ? YELLOW : GRAY);
    DrawText("[2] Agirlik (Kucuk->Buyuk)", 600, 212, 17, (siralamaModu == SIRA_AGIRLIK) ? YELLOW : GRAY);

    // Tablo basligi
    DrawLine(130, 240, 870, 240, PURPLE);
    DrawText("#", 145, 248, 17, SKYBLUE);
    DrawText("Hazine Adi", 200, 248, 17, SKYBLUE);
    DrawText("Altin Degeri", 470, 248, 17, SKYBLUE);
    DrawText("Agirlik", 690, 248, 17, SKYBLUE);
    DrawLine(130, 272, 870, 272, PURPLE);

    if (oyuncu.envanterSayaci == 0)
    {
        DrawText("Hic hazine toplanmadi.", 380, 320, 20, GRAY);
    }
    else
    {
        for (int i = 0; i < oyuncu.envanterSayaci; i++)
        {
            int y = 282 + i * 24;
            DrawText(TextFormat("%d.", i + 1), 145, y, 17, RAYWHITE);
            DrawText(liste[i].isim, 200, y, 17, RAYWHITE);
            DrawText(TextFormat("%d Altin", liste[i].altinDegeri), 470, y, 17, GOLD);
            DrawText(TextFormat("%d kg", liste[i].agirlik), 690, y, 17, LIME);
        }
    }

    DrawText("Tekrar oynamak icin ENTER  |  Ana Menu icin M", 250, 525, 20, YELLOW);

    FiligranCiz();
}

// ----------------------------------------------------------------------------
// FONKSIYON 8B: Oyun icinde I tusu ile acilan Envanter + Bubble Sort Paneli
// ----------------------------------------------------------------------------
void EnvanterPaneliniCiz(Maceraci oyuncu)
{
    // Arka plani hafif karart ki panel net gorunsun
    DrawRectangle(0, 0, EKRAN_GENISLIK, EKRAN_YUKSEKLIK, (Color){ 0, 0, 0, 170 });

    // Ortada Envanter Paneli cercevesi
    DrawRectangle(110, 90, 780, 440, (Color){ 24, 20, 44, 255 });
    DrawRectangleLines(110, 90, 780, 440, GOLD);

    DrawText("ENVANTER VE KABARCIK SIRALAMA (BUBBLE SORT)", 175, 110, 24, GOLD);

    // Envanterdeki Anahtar durumunu en ustte goster (sadece Altin ve Anahtar!)
    if (SariAnahtarHazirMi(oyuncu))
        DrawText("Anahtar: SARI ANAHTAR (Magara Kapisi Acik!)", 145, 146, 17, GOLD);
    else if (oyuncu.anahtarSayisi > 0)
        DrawText(TextFormat("Anahtar: MAVI ANAHTAR (Sari icin %d/2 Altin)", bolumAltinSayisi), 145, 146, 17, SKYBLUE);
    else
        DrawText("Anahtar: Yok", 145, 146, 17, GRAY);

    // Mod secim dugmeleri: ham liste ile sirali liste arasi aninda gecis
    DrawText("[0] Ham (Sirasiz)", 145, 172, 17, (siralamaModu == SIRA_HAM) ? YELLOW : GRAY);
    DrawText("[1] Altin (Buyuk->Kucuk)", 345, 172, 17, (siralamaModu == SIRA_ALTIN) ? YELLOW : GRAY);
    DrawText("[2] Agirlik (Kucuk->Buyuk)", 605, 172, 17, (siralamaModu == SIRA_AGIRLIK) ? YELLOW : GRAY);

    // Orijinal envanteri bozmadan gecici diziye kopyala
    Hazine liste[ENVANTER_KAPASITE];
    for (int i = 0; i < oyuncu.envanterSayaci; i++)
    {
        liste[i] = oyuncu.envanter[i];
    }

    // Secili moda gore Bubble Sort uygula
    if (siralamaModu == SIRA_ALTIN)
    {
        BubbleSortAltin(liste, oyuncu.envanterSayaci);
    }
    else if (siralamaModu == SIRA_AGIRLIK)
    {
        BubbleSortAgirlik(liste, oyuncu.envanterSayaci);
    }

    // Tablo basliklari
    DrawLine(140, 200, 860, 200, PURPLE);
    DrawText("Sira", 155, 208, 18, SKYBLUE);
    DrawText("Altin Turu", 240, 208, 18, SKYBLUE);
    DrawText("Altin Degeri", 490, 208, 18, SKYBLUE);
    DrawText("Agirlik", 700, 208, 18, SKYBLUE);
    DrawLine(140, 234, 860, 234, PURPLE);

    // Altinlari satir satir ekrana yazdir
    if (oyuncu.envanterSayaci == 0)
    {
        DrawText("Envanterde henuz altin yok. Haritadaki altinlari topla!", 215, 315, 20, LIGHTGRAY);
    }
    else
    {
        for (int i = 0; i < oyuncu.envanterSayaci; i++)
        {
            int y = 246 + i * 25;
            DrawText(TextFormat("%d.", i + 1), 160, y, 18, RAYWHITE);
            DrawText(liste[i].isim, 240, y, 18, RAYWHITE);
            DrawText(TextFormat("%d Altin", liste[i].altinDegeri), 490, y, 18, GOLD);
            DrawText(TextFormat("%d kg", liste[i].agirlik), 700, y, 18, LIME);
        }
    }

    DrawText("Kapatmak icin I tusuna bas  |  0 / 1 / 2 ile siralamayi degistir", 205, 495, 18, YELLOW);
    FiligranCiz();
}

// ----------------------------------------------------------------------------
// FONKSIYON 9: 10x15 satranc tahtasi zindani ve icindeki nesneleri cizer
// ----------------------------------------------------------------------------
void HaritayiCiz(int harita[SATIR_SAYISI][SUTUN_SAYISI], Maceraci oyuncu)
{
    for (int satir = 0; satir < SATIR_SAYISI; satir++)
    {
        for (int sutun = 0; sutun < SUTUN_SAYISI; sutun++)
        {
            int x = HARITA_BASLANGIC_X + sutun * KARE_BOYUTU;
            int y = HARITA_BASLANGIC_Y + satir * KARE_BOYUTU;

            // 1) Zemin karesini ciz (Aseprite PNG cizildiyse onu, yoksa #5e6fb5 tonlari)
            if ((satir + sutun) % 2 == 0)
            {
                if (gorseller.zeminAcik.hazir) KareGorselCiz(gorseller.zeminAcik, x, y);
                else DrawRectangle(x, y, KARE_BOYUTU, KARE_BOYUTU, (Color){ 94, 111, 181, 255 }); // #5e6fb5
            }
            else
            {
                if (gorseller.zeminKoyu.hazir) KareGorselCiz(gorseller.zeminKoyu, x, y);
                else DrawRectangle(x, y, KARE_BOYUTU, KARE_BOYUTU, (Color){ 78, 94, 158, 255 });  // #5e6fb5 koyu tonu
            }

            // 2) Hucre koduna gore nesneyi ciz (Aseprite PNG hazirsa PNG, yoksa yedek sekil)
            int kod = harita[satir][sutun];

            if (kod == HUCRE_DUVAR)
            {
                if (gorseller.duvar.hazir)
                {
                    KareGorselCiz(gorseller.duvar, x, y);
                }
                else
                {
                    // Duvar rengi: #2a1622
                    DrawRectangle(x + 2, y + 2, KARE_BOYUTU - 4, KARE_BOYUTU - 4, (Color){ 42, 22, 34, 255 });
                    DrawRectangleLines(x + 2, y + 2, KARE_BOYUTU - 4, KARE_BOYUTU - 4, (Color){ 72, 42, 60, 255 });
                }
            }
            else if (kod == HUCRE_TUZAK)
            {
                int kalan = dusmanCan[satir][sutun];
                if (kalan >= 2 && gorseller.dusmanTam.hazir)
                {
                    KareGorselCiz(gorseller.dusmanTam, x, y);
                }
                else if (kalan == 1 && gorseller.dusmanCatlak.hazir)
                {
                    KareGorselCiz(gorseller.dusmanCatlak, x, y);
                }
                else
                {
                    // Sayi yazmaz; 2 canliyken KIRMIZI, 1 cana dusunce TURUNCU olur
                    Color tasRengi = (kalan >= 2) ? RED : ORANGE;
                    DrawCircle(x + KARE_BOYUTU / 2, y + KARE_BOYUTU / 2, 15, tasRengi);
                    DrawCircleLines(x + KARE_BOYUTU / 2, y + KARE_BOYUTU / 2, 15, WHITE);
                }
            }
            else if (kod == HUCRE_HAZINE)
            {
                if (gorseller.altin.hazir)
                {
                    KareGorselCiz(gorseller.altin, x, y);
                }
                else
                {
                    DrawRectangle(x + 12, y + 12, KARE_BOYUTU - 24, KARE_BOYUTU - 24, GOLD);
                    DrawRectangleLines(x + 12, y + 12, KARE_BOYUTU - 24, KARE_BOYUTU - 24, WHITE);
                }
            }
            else if (kod == HUCRE_ANAHTAR)
            {
                if (gorseller.anahtarMavi.hazir)
                {
                    KareGorselCiz(gorseller.anahtarMavi, x, y);
                }
                else
                {
                    DrawCircle(x + KARE_BOYUTU / 2, y + KARE_BOYUTU / 2, 13, SKYBLUE);
                    DrawText("A", x + 18, y + 14, 20, DARKBLUE);
                }
            }
            else if (kod == HUCRE_HAMLE)
            {
                if (gorseller.hamleTasi.hazir)
                {
                    KareGorselCiz(gorseller.hamleTasi, x, y);
                }
                else
                {
                    // Hamle tasi rengi: #e4fffe
                    DrawCircle(x + KARE_BOYUTU / 2, y + KARE_BOYUTU / 2, 13, (Color){ 228, 255, 254, 255 });
                    DrawCircleLines(x + KARE_BOYUTU / 2, y + KARE_BOYUTU / 2, 13, WHITE);
                    DrawText("+", x + 18, y + 12, 22, (Color){ 25, 65, 55, 255 });
                }
            }
            else if (kod == HUCRE_KAPI)
            {
                bool acik = SariAnahtarHazirMi(oyuncu);
                if (acik && gorseller.kapiAcik.hazir)
                {
                    KareGorselCiz(gorseller.kapiAcik, x, y);
                }
                else if (!acik && gorseller.kapiKilitli.hazir)
                {
                    KareGorselCiz(gorseller.kapiKilitli, x, y);
                }
                else
                {
                    // Kapi rengi: #cebbad (acikken altin cerceveli, kilitliyken koyu cerceveli)
                    DrawRectangle(x + 6, y + 4, KARE_BOYUTU - 12, KARE_BOYUTU - 8, (Color){ 206, 187, 173, 255 });
                    DrawRectangleLines(x + 6, y + 4, KARE_BOYUTU - 12, KARE_BOYUTU - 8, acik ? GOLD : (Color){ 42, 22, 34, 255 });
                    DrawText("K", x + 18, y + 14, 20, acik ? GOLD : (Color){ 42, 22, 34, 255 });
                }
            }
        }
    }

    // 3) Oyuncuyu bulundugu kareye ciz (Aseprite PNG hazirsa onu kullan)
    int oyuncuX = HARITA_BASLANGIC_X + oyuncu.sutun * KARE_BOYUTU;
    int oyuncuY = HARITA_BASLANGIC_Y + oyuncu.satir * KARE_BOYUTU;
    if (gorseller.oyuncu.hazir)
    {
        KareGorselCiz(gorseller.oyuncu, oyuncuX, oyuncuY);
    }
    else
    {
        DrawCircle(oyuncuX + KARE_BOYUTU / 2, oyuncuY + KARE_BOYUTU / 2, 16, (Color){ 100, 220, 255, 255 });
        DrawCircleLines(oyuncuX + KARE_BOYUTU / 2, oyuncuY + KARE_BOYUTU / 2, 16, WHITE);
    }
}

// ----------------------------------------------------------------------------
// FONKSIYON 10: Ust bilgi cubugunu ve filigrani cizer
// ----------------------------------------------------------------------------
void UstPaneliCiz(Maceraci oyuncu)
{
    int skor = ToplamSkorHesapla(oyuncu);

    DrawRectangle(0, 0, EKRAN_GENISLIK, 74, (Color){ 12, 10, 22, 255 });
    DrawLine(0, 74, EKRAN_GENISLIK, 74, PURPLE);

    DrawText(TextFormat("KHAENRI'AH ZINDANI - BOLUM %d / %d", mevcutBolum, TOPLAM_BOLUM),
             20, 12, 22, GOLD);
    DrawText(TextFormat("Hamle: %d | Can: %d | Hak: %d | Altin: %d (%d/%d)",
             oyuncu.kalanHamle, oyuncu.can, bolumDogumHakki, skor, bolumAltinSayisi, GEREKLI_ALTIN),
             20, 44, 18, RAYWHITE);

    // Anahtar durumunu renkli goster (Aseprite anahtar PNG'si hazirsa yanina ikon ciz)
    if (SariAnahtarHazirMi(oyuncu))
    {
        if (gorseller.anahtarSari.hazir)
        {
            Rectangle k = { 0, 0, (float)gorseller.anahtarSari.doku.width, (float)gorseller.anahtarSari.doku.height };
            DrawTexturePro(gorseller.anahtarSari.doku, k, (Rectangle){ 532, 38, 26, 26 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
        }
        DrawText("SARI ANAHTAR!", 562, 44, 18, GOLD);
    }
    else if (oyuncu.anahtarSayisi > 0)
    {
        if (gorseller.anahtarMavi.hazir)
        {
            Rectangle k = { 0, 0, (float)gorseller.anahtarMavi.doku.width, (float)gorseller.anahtarMavi.doku.height };
            DrawTexturePro(gorseller.anahtarMavi.doku, k, (Rectangle){ 532, 38, 26, 26 }, (Vector2){ 0, 0 }, 0.0f, WHITE);
        }
        DrawText("MAVI ANAHTAR", 562, 44, 18, SKYBLUE);
    }
    else
    {
        DrawText("Anahtar: Yok", 562, 44, 18, GRAY);
    }

    FiligranCiz();
}

// ----------------------------------------------------------------------------
// FONKSIYON 11: Sag panelde sembol rehberini ve toplanan hazineleri cizer
// ----------------------------------------------------------------------------
void SagPaneliCiz(Maceraci oyuncu)
{
    int panelX = HARITA_BASLANGIC_X + SUTUN_SAYISI * KARE_BOYUTU + 25;

    DrawText("KONTROLLER", panelX, 95, 18, GOLD);
    DrawText("W A S D / Oklar: Hareket", panelX, 118, 15, RAYWHITE);
    DrawText("I: Envanter / Siralama", panelX, 138, 15, YELLOW);

    DrawText("SEMBOLLER", panelX, 165, 18, GOLD);
    DrawCircle(panelX + 10, 188, 7, (Color){ 100, 220, 255, 255 });
    DrawText("Oyuncu", panelX + 26, 180, 15, RAYWHITE);

    DrawCircle(panelX + 10, 213, 7, RED);
    DrawText("Dusman (2 Vurus)", panelX + 26, 205, 15, RAYWHITE);

    DrawCircle(panelX + 10, 238, 7, ORANGE);
    DrawText("Catlak Dusman (1)", panelX + 26, 230, 15, RAYWHITE);

    DrawCircle(panelX + 10, 263, 7, (Color){ 228, 255, 254, 255 });
    DrawText("Hamle Tasi (+9)", panelX + 26, 255, 15, RAYWHITE);

    DrawRectangle(panelX + 4, 283, 12, 12, GOLD);
    DrawText("Altin", panelX + 26, 281, 15, RAYWHITE);

    DrawCircle(panelX + 10, 313, 7, SKYBLUE);
    DrawText("Mavi Anahtar", panelX + 26, 305, 15, RAYWHITE);

    DrawRectangle(panelX + 4, 333, 12, 12, (Color){ 206, 187, 173, 255 });
    DrawText("Cikis Kapisi", panelX + 26, 331, 15, RAYWHITE);

    // Envanterde sadece Anahtar ve Altin gosterilir
    DrawText("ENVANTER", panelX, 368, 18, GOLD);

    if (SariAnahtarHazirMi(oyuncu))
        DrawText("- Sari Anahtar", panelX, 394, 15, GOLD);
    else if (oyuncu.anahtarSayisi > 0)
        DrawText("- Mavi Anahtar", panelX, 394, 15, SKYBLUE);
    else
        DrawText("- Anahtar: Yok", panelX, 394, 15, GRAY);

    for (int i = 0; i < oyuncu.envanterSayaci && i < 8; i++)
    {
        DrawText(TextFormat("- %s (%d)", oyuncu.envanter[i].isim, oyuncu.envanter[i].altinDegeri),
                 panelX, 418 + i * 20, 15, YELLOW);
    }
}

// ----------------------------------------------------------------------------
// FONKSIYON 12: Haritanin altindaki durum mesaj cubugunu cizer
// ----------------------------------------------------------------------------
void AltMesajCubugunuCiz(void)
{
    int altY = HARITA_BASLANGIC_Y + SATIR_SAYISI * KARE_BOYUTU + 12;
    DrawRectangle(HARITA_BASLANGIC_X, altY, SUTUN_SAYISI * KARE_BOYUTU, 30, (Color){ 25, 22, 42, 255 });
    DrawRectangleLines(HARITA_BASLANGIC_X, altY, SUTUN_SAYISI * KARE_BOYUTU, 30, PURPLE);
    DrawText(bilgiMesaji, HARITA_BASLANGIC_X + 10, altY + 6, 17, YELLOW);
}

// ============================================================================
// ANA PROGRAM (main)
// ============================================================================
int main(void)
{
    // 1) Pencereyi ac ve saniyede 60 kare (FPS) ayarla
    InitWindow(EKRAN_GENISLIK, EKRAN_YUKSEKLIK, "Khaenri'ah Zindani - CENG111");
    SetTargetFPS(60);

    // 2) Harita matrisini ve oyuncuyu olustur, gorselleri ve onceki raporlari yukle
    int harita[SATIR_SAYISI][SUTUN_SAYISI] = { 0 };
    Maceraci oyuncu = { 0 };
    bool haritaYuklendi = true;
    GorselleriYukle();       // Aseprite PNG'lerini 1 kez yukle
    GecmisRaporlariYukle();  // maceraci_rapor.txt kayitlarini 1 kez oku

    // 3) Ana oyun dongusu (pencere kapatilana kadar doner)
    while (!WindowShouldClose())
    {
        // --- GUNCELLEME BOLUMU (Oyun durumuna gore switch-case) ---
        switch (oyunDurumu)
        {
            case DURUM_BASLIK:
                if (IsKeyPressed(KEY_ENTER))
                {
                    haritaYuklendi = OyunuSifirla(harita, &oyuncu);
                    oyunDurumu = DURUM_OYNANIYOR;
                }
                break;

            case DURUM_OYNANIYOR:
                if (haritaYuklendi)
                {
                    // I tusu ile Envanter / Bubble Sort panelini ac veya kapat
                    if (IsKeyPressed(KEY_I))
                    {
                        envanterAcik = !envanterAcik;
                    }

                    // Envanter aciksa 0, 1, 2 tuslari ile siralama modunu degistir
                    if (envanterAcik)
                    {
                        if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) siralamaModu = SIRA_HAM;
                        if (IsKeyPressed(KEY_ONE)  || IsKeyPressed(KEY_KP_1)) siralamaModu = SIRA_ALTIN;
                        if (IsKeyPressed(KEY_TWO)  || IsKeyPressed(KEY_KP_2)) siralamaModu = SIRA_AGIRLIK;
                    }
                    else
                    {
                        // Envanter kapaliyken karakteri hareket ettir
                        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir - 1, oyuncu.sutun);
                        else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir + 1, oyuncu.sutun);
                        else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir, oyuncu.sutun - 1);
                        else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT))
                            KarakteriHareketEttir(&oyuncu, harita, oyuncu.satir, oyuncu.sutun + 1);

                        if (bolumGecildi)
                        {
                            if (mevcutBolum < TOPLAM_BOLUM)
                            {
                                haritaYuklendi = BolumuBaslat(mevcutBolum + 1, harita, &oyuncu);
                            }
                            else
                            {
                                oyunKazandi = true;
                                bolumGecildi = false;
                                siralamaModu = SIRA_ALTIN; // Bitis ekraninda altina gore sirali acilsin
                                RaporKaydet(oyuncu, true); // Sonucu maceraci_rapor.txt dosyasina kaydet
                                oyunDurumu = DURUM_BITTI;
                            }
                        }
                        else if (oyuncu.can <= 0 || oyuncu.kalanHamle <= 0)
                        {
                            // Yeniden dogma hakki varsa mevcut bolumun baslangic noktasinda yeniden dog!
                            if (bolumDogumHakki > 0)
                            {
                                haritaYuklendi = BolumdeYenidenDog(harita, &oyuncu);
                            }
                            else
                            {
                                // Hak kalmadi -> Oyun Bitti ekranina gec ve raporu kaydet
                                oyunKazandi = false;
                                siralamaModu = SIRA_ALTIN;
                                RaporKaydet(oyuncu, false);
                                oyunDurumu = DURUM_BITTI;
                            }
                        }
                    }
                }
                break;

            case DURUM_BITTI:
                // Bitis ekraninda da 0, 1, 2 ile Bubble Sort modlari arasi gecis yapilabilir
                if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_KP_0)) siralamaModu = SIRA_HAM;
                if (IsKeyPressed(KEY_ONE)  || IsKeyPressed(KEY_KP_1)) siralamaModu = SIRA_ALTIN;
                if (IsKeyPressed(KEY_TWO)  || IsKeyPressed(KEY_KP_2)) siralamaModu = SIRA_AGIRLIK;

                if (IsKeyPressed(KEY_ENTER))
                {
                    haritaYuklendi = OyunuSifirla(harita, &oyuncu);
                    oyunDurumu = DURUM_OYNANIYOR;
                }
                else if (IsKeyPressed(KEY_M))
                {
                    oyunDurumu = DURUM_BASLIK;
                }
                break;
        }

        // --- CIZIM BOLUMU (Oyun durumuna gore ekrani ciz) ---
        BeginDrawing();
            ClearBackground((Color){ 15, 13, 26, 255 });

            switch (oyunDurumu)
            {
                case DURUM_BASLIK:
                    BaslikEkraniniCiz();
                    break;

                case DURUM_OYNANIYOR:
                    if (haritaYuklendi)
                    {
                        UstPaneliCiz(oyuncu);
                        HaritayiCiz(harita, oyuncu);
                        SagPaneliCiz(oyuncu);
                        AltMesajCubugunuCiz();

                        // Envanter paneli aciksa haritanin ustune ciz
                        if (envanterAcik)
                        {
                            EnvanterPaneliniCiz(oyuncu);
                        }
                    }
                    else
                    {
                        DrawText("HATA: Bolum dosyasi (.txt) bulunamadi!", 220, 280, 26, RED);
                        FiligranCiz();
                    }
                    break;

                case DURUM_BITTI:
                    OyunBittiEkraniniCiz(oyuncu);
                    break;
            }
        EndDrawing();
    }

    // 4) Yuklenen gorselleri bellekten temizle ve pencereyi kapat
    GorselleriTemizle();
    CloseWindow();
    return 0;
}
