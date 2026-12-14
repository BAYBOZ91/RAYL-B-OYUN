# CENG111 Dönem Projesi – Zindan Macerası (Satranç Tahtası Teması)

> **Canlı Proje Hafızası:** Bu dosya projenin güncel durumunu, tüm kararları, kuralları ve yarın nereden devam edileceğini tutar. Yeni bir oturumda veya başka bir ajanla çalışmaya başlamadan önce **ilk olarak bu dosya okunmalıdır.**
> *(Teslim sırasında föyde istendiği gibi ayrıca `README.txt` hazırlanacaktır.)*

---

## 1. Proje ve Ekip Bilgileri

- **Ders:** Algoritmalar ve Programlama (C Programlama) – Öğr. Gör. Şevket Umut ÇAKIR
- **Ekip (2 Kişi – birlikte geliştiriliyor):**
  - **Berat** – `26253049`
  - **Egemen** – `25253023`
- **Seçilen Alternatif:** **Alternatif 1 – Zindan Macerası ve Hazine Avı** (Hamle Tabanlı / Turn-Based)
- **Görsel Tema:** Satranç Zindanı — saf raylib 2B şekilleri (Aseprite kullanılmayacak). Renk paleti: Zemin `#5e6fb5`, Duvar `#2a1622`, Hamle Taşı `#e4fffe`, Kapı `#cebbad`.
- **EDS Son Yükleme:** **20 Aralık 2026, 23:59** (tek `.zip` arşivi)
- **Yüz Yüze Savunma:** **21–25 Aralık 2026** (bireysel sözlü açıklama %25 + sınıfta canlı kod değişikliği %25)
- **Föy Dosyası:** `Bunu oku/donem_projesi_foyu.pdf`

---

## 2. Kodlama Kuralları ve İki `main.c` Düzeni (Çok Önemli!)

1. **İki Kopya Senkron Tutulur:**
   - **`main.c` (ana klasör):** Öğrenme ve sunum hazırlığı için **her fonksiyonu ve önemli satırı Türkçe `//` açıklamalı** çalışma sürümü. VS Code `F5` bu dosyayı derleyip çalıştırır.
   - **`teslim/main.c` (`teslim/` alt klasörü):** Aynı mantıkla çalışan, **yorumsuz ve sade** sürüm. Alt klasörde olduğu için `F5`'i etkilemez.
   - **Kural:** Bundan sonra yapılacak her kod değişikliği **hem `main.c` hem `teslim/main.c`** içine birlikte uygulanır.
2. **Öğrenci Seviyesine Uygun ve Sade C:** Ekip derste en son *fonksiyonlar* ve *raylib* konularını işledi. Karmaşık C numaraları veya ileri veri yapıları kullanılmaz.
3. **Sabitler `#define` ile:** Canlı kod değişikliği sınavında hızlı düzenleme için tüm sayılar dosya başında `#define` ile tutulur.
4. **Hoca Sunumda `.txt` Değiştirecek:** Haritalar koda gömülü değildir; `bolum1.txt`, `bolum2.txt`, `bolum3.txt` dosyalarından okunur.

---

## 3. Oyun Mekaniği ve Föy Gereksinimleri (Tamamı Uygulandı)

- **3 Oyun Durumu (`switch-case`):** `DURUM_BASLIK` (Ana Menü + geçmiş kayıtlar), `DURUM_OYNANIYOR` (Zindan + `I` Envanter Paneli), `DURUM_BITTI` (Oyun Bitti / Kazandın + sıralı tablo).
- **3 Farklı Mimaride `10 x 15` Harita:**
  - `bolum1.txt` — Dörtgen Sütunlu Antik Salon (sol üst → sağ alt)
  - `bolum2.txt` — Çapraz Labirent & Kırık Köprüler (sol alt → sağ üst)
  - `bolum3.txt` — İkiz Odalar & Taht Kapısı (tam orta → üst orta)
- **Oyun Dengesi ve Kuralları:**
  - **Başlangıç Hamlesi:** `10` (`BASLANGIC_HAMLE`)
  - **Hamle Taşı (`6`):** Toplanınca **`+9` hamle** verir (`HAMLE_BONUSU`)
  - **Can Hakkı:** Her denemede `2` can (`BASLANGIC_CAN`); düşman taşları (`2`) **2 vuruşta** kırılır (`DUSMAN_CANI = 2`), ilk vuruşta 1 hamle gider ve taş çatlar, ikinci vuruşta kırılır ve `1` can gider (`TUZAK_HASARI = 1`).
  - **Yeniden Doğma Hakkı:** Her bölümde **`1` kez** (`BOLUM_DOGUM_HAKKI = 1`) yanıp mevcut bölümün başlangıç noktasında (`5`) yeniden doğma hakkı vardır (önceki bölüm altınları korunur). Hak `0` iken tekrar yanarsa Oyun Bitti ekranına geçer.
  - **Sarı Anahtar Dönüşümü:** O bölümde **Mavi Anahtar (`4`) + 2 Altın (`3`)** toplandığında (`SariAnahtarHazirMi()`) **Sarı Anahtar** oluşur ve çıkış kapısı (`9`) açılır.
  - **Envanter:** Sadece **Anahtar** ve **Altın** çeşitleri (`Altin (Kucuk)`, `Altin (Kulce)`, `Altin (Sikke)`, `Altin (Sandik)`, `Altin (Saf)`) bulunur; kapasite `10`.
- **Hücre Kodları (`.txt`):**
  - `0` Boş | `1` Duvar (hamle harcamaz) | `2` Düşman Taşı (2 vuruş) | `3` Altın | `4` Mavi Anahtar | `5` Başlangıç | `6` Hamle Taşı (`+9`) | `9` Kilitli Çıkış Kapısı
- **Zorunlu `struct` ve İşaretçi:**
  - `Hazine`, `Maceraci` (föydeki alan adlarıyla birebir)
  - `void KarakteriHareketEttir(Maceraci *oyuncu, int harita[SATIR_SAYISI][SUTUN_SAYISI], int hedefSatir, int hedefSutun);`
- **Zorunlu Bubble Sort ve Görselleştirme:**
  - `I` tuşu Envanter Paneli + Oyun Bitti ekranında: **`0`** Ham (sırasız), **`1`** Altın değerine göre büyükten küçüğe (`BubbleSortAltin`), **`2`** Ağırlığa göre küçükten büyüğe (`BubbleSortAgirlik`).
- **Dosyaya Yazma ve Kalıcılık (`maceraci_rapor.txt`):**
  - Oyun bitince sıralı altın listesi, kalan hamle ve skor `maceraci_rapor.txt`'ye eklenir (`RaporKaydet`), oyun açılışında okunup Başlık Ekranı'nda gösterilir (`GecmisRaporlariYukle`).
- **Zorunlu Filigran:** Tüm ekranlarda sağ üstte `Berat - 26253049` ve `Egemen - 25253023` görünür.

---

## 4. Kurulum ve Derleme Ortamı

- **Derleyici & raylib:** `C:\raylib\w64devkit` (MinGW-w64 GCC) ve `C:\raylib\raylib` (raylib 5.5, `libraylib.a` derlenmiş).
- **VS Code `F5`:** Çalışıyor.
  - `.vscode/tasks.json` ana klasördeki `*.c` dosyalarını derleyip `oyun.exe` üretir.
  - `.vscode/launch.json` masaüstü klasöründeki Türkçe harfler yüzünden Windows 8.3 kısa yolunu (`C:/Users/LENOVO/Desktop/DNEMPR~1/CENG11~1`) kullanır.
- **Git Deposu:** `https://github.com/BAYBOZ91/RAYL-B-OYUN` (`origin` bu depoya bağlı).

---

## 5. Sunum Kılavuzu (`kilavuz.txt`)

Aseprite iptal edilip `assets/` klasörü ve tüm PNG yükleme kodları temizlendi. Projedeki tüm dosya/klasörlerin ağaç yapısı, `main.c` fonksiyon açıklamaları ve canlı kod değişikliği kopya kağıdı **`kilavuz.txt`** dosyasına yazıldı.

---

## 6. Yol Haritası ve Durum

- [x] Proje föyü okundu ve özetlendi
- [x] `C:\raylib` (w64devkit + raylib 5.5) kuruldu ve VS Code `F5` doğrulandı
- [x] Eski örnek dosyalar temizlendi, canlı `README.md` kuruldu
- [x] **Adım 1:** `bolum1.txt` (10×15), dosyadan okuma, harita çizimi, `KarakteriHareketEttir` pointer fonksiyonu
- [x] **Adım 2:** Tuzak (`2`), Altın (`3` + katalog + envanter), Anahtar (`4`), Kapı (`9`)
- [x] **Adım 3:** 3 farklı mimaride bölüm (`bolum1.txt`, `bolum2.txt`, `bolum3.txt`), düşmanlara 2 can, `10` hamle + `+9` Hamle Taşı (`6`), Mavi Anahtar + 2 Altın → Sarı Anahtar, bölüm başı `1` yeniden doğma hakkı
- [x] **Adım 4:** 3 oyun durumu ekranları (Başlık, Oynanıyor, Oyun Bitti / Kazandın)
- [x] **Adım 5:** `I` tuşu Envanter Paneli + **Bubble Sort** (`0` Ham, `1` Altın, `2` Ağırlık)
- [x] **Adım 6:** `maceraci_rapor.txt` yazma ve oyun açılışında okuyup gösterme (kalıcılık)
- [x] **Adım 7:** Aseprite iptal edildi; tüm PNG/doku kodları ve `assets/` temizlenip kod optimize edildi (`teslim/main.c` 424 satır, `main.c` 468 satır) ve **`kilavuz.txt`** sunum rehberi oluşturuldu
- [ ] **Adım 8 (Sıradaki):** `README.txt` içine soyadları eklemek, `.txt` değiştirme testi, 10–20 sn oynanış `.gif` kaydı ve `.zip` paketleme
- [ ] **Adım 9:** Berat ve Egemen için sözlü kod anlatımı ve 3–5 dakikalık canlı kod değişikliği provası

---

## 7. Yarın Kaldığımız Yerden Nasıl Devam Edeceğiz?

- **Son Çalışma Tarihi:** 14 Aralık 2026
- **En son:** **Aseprite kaldırıldı + kod sadeleştirildi + `kilavuz.txt` oluşturuldu!**
  - `assets/` klasörü ve tüm PNG/doku kodları kaldırıldı; `main.c` (açıklamalı) **468 satır**, `teslim/main.c` (yorumsuz) **424 satır** oldu. İkisi de sıfır hata/uyarı ile doğrulandı.
  - `kilavuz.txt` içine tüm klasör ağacı, dosya görevleri, fonksiyon özetleri ve canlı kod değişikliği kopya kağıdı yazıldı.
  - **Sıradaki iş:** `README.txt` (teslim için zorunlu), 10–20 sn `.gif` kaydı, `.zip` paketi ve savunma provası.
- **Yarın İlk Yapılacaklar:**
  1. **Aseprite çizimleri:** `assets/` altındaki `32x32` PNG dosyaları çizilip `F5` ile oyunda görsel kontrol yapılacak.
  2. **Oyun içi son rötuşlar:** Varsa görsel hizalama, harita dengesi veya efekt düzenlemeleri yapılacak.
  3. **Teslim paketi (Adım 8):** Föydeki tüm başlıkları içeren `README.txt` hazırlanacak, `.txt` değiştirerek test edilecek, 10–20 sn (max 15 MB) `.gif` kaydedilip `.zip` oluşturulacak.
  4. **Savunma provası (Adım 9):** İki ekip üyesiyle birlikte kod üzerinden sözlü soru-cevap ve canlı kod değişikliği pratiği yapılacak.
