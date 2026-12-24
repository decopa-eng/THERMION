# THERMION — AJAN 01 | Sistematik araştırma ve kanıt kataloğu

**Tarih:** 24/12/2026 · **Kapsam:** BIGTREETECH yardımcı ürünleri, Bambu Lab, Klipper/Moonraker, Snapmaker, Prusa.  
**Belge:** THM-A01-RESEARCH · **Revizyon:** 03 · **Durum:** Hedefli kaynak keşfi tamamlandı.  
**Kaynak anlık görüntüsü:** `84f76e57816c180acc6a550666f0fc413a89d5f7` · **Hazırlayan:** AJAN 01.  
**Güncel durum denetimi:** `dd491d87842664669df505ace09aa6522bf5255f` · **Önceki sürüm:** [Revizyon 01](https://github.com/decopa-eng/THERMION/blob/d261a886497cc739eaf080c6f12f5bc947462756/research/agent01/CONSOLIDATED-RESEARCH.md).  
Bu dosya AJAN 01'in dağınık araştırma raporlarının kanonik okuma noktasıdır. 36 kaynak raporunun ve 84 ilgili JSON kanıt dosyasının kimliği birleştirme sırasında mevcut ağaçla karşılaştırılmıştır. Birleştirme yeni deney, yeniden tersine mühendislik veya üretici kodu aktarımı değildir. Her özgün raporun ve makine-okunabilir kanıtın sabitlenmiş bağlantısı en sonda korunur; orijinal dosyalar silinmez. AJAN 00/02'nin ayrı çalışma alanlarını devralmaz. İlk yardımcı araştırmalardaki ortak birincil cihaz referansları yalnızca tarihsel bağlam olarak belirtilir.

## Okuma kılavuzu

| Bölüm | İçerik | Kayıt ailesi |
|---|---|---|
| [1](#a01-section-1) | Durum, kapsam ve kanıt sınıfları | A01-STATUS |
| [2](#a01-section-2) | Ortak ve tekilleştirilmiş ilkeler | A01-ORTAK |
| [3](#a01-section-3) | BIGTREETECH yardımcı araştırmaları | A01-BTT |
| [4](#a01-section-4) | Bambu Lab | A01-BBL |
| [5](#a01-section-5) | Klipper / upstream Moonraker | A01-KLP |
| [6](#a01-section-6) | Snapmaker / U1 | A01-SMK |
| [7](#a01-section-7) | Prusa | A01-PRU |
| [8](#a01-section-8) | Test defteri ve çakışma çözümü | A01-VER |
| [9](#a01-section-9) | Gereksinim izi ve açık iş defteri | A01-GAP |
| [10](#a01-section-10) | Değişmeyen kaynak arşivi | A01-ARCH |

**Kayıt şablonu:** kalıcı kimlik · konu · kanıt sınıfı · ilişkili ortak ilke · birincil araştırma kaydı · bulgu ve sınır. Bir kayıt birden fazla ilgili gözlemi aynı teknik başlık altında gruplar; kayıt sayısı benzersiz hata sayısı değildir. Yeni kayıt eklenirse mevcut kimlikler yeniden numaralandırılmaz. Test sayıları yalnız §8'de kanonik toplam olarak değerlendirilir. Açık işlerin güncel sınıflandırması yalnız §9'dadır; tarihsel belgeler o tarihteki durumu korur.

<a id="a01-section-1"></a>

## 1. Son durum ve kanıt sınıfları

| Çalışma alanı | Hedefli kaynak araştırması | Gerçek uyumluluk |
|---|---|---|
| BIGTREETECH yardımcı ürünler | Tamamlandı (seçili kaynaklar) | Doğrulanmadı |
| Bambu Lab | Tamamlandı | Doğrulanmadı |
| Klipper/Moonraker | Tamamlandı | Doğrulanmadı |
| Snapmaker | Tamamlandı | Doğrulanmadı |
| Prusa | Tamamlandı (hedefli kaynak kapsamı) | Doğrulanmadı |

Kanıt türleri: **STATİK** = sabitlenmiş kaynak/metadata veya dosya kimliğinden gözlenen olgu; **SENTETİK** = bağımsız model/host deney sonucu; **BİLDİRİM** = üçüncü taraf hata kaydı; **ADAY** = kaynakta görülen ancak gerçek uygulamada yeniden üretilememiş hata olasılığı; **AÇIK** = eksik doğrulama. Depo adı, blob sayısı, hash eşleşmesi, sürüm etiketi, birleştirilmiş PR ve başarılı sentetik test birbirinden farklı kanıtlardır. Hiçbiri tek başına gerçek yazıcı desteği veya fiziksel güvenlik onayı değildir.

**Güncel doğrulanmış kayıt:** 22 sentetik model dosyasında 868/868 başarılı kayıt; ayrı Bambu host deneyinde 288 farklı vaka iki yapılandırmada da başarılı. Ara toplamlar üst üste toplanmaz. Ayrıntı §8. Mevcut işlerin başlıca açık noktaları §9. **GitHub yazma yeteneği çalışıyor; geçmiş Prusa 02 arşiv eksikliği ayrı kayıt olarak izlenir (A01-GAP-01).**

<a id="a01-section-2"></a>

## 2. Tekilleştirilmiş ortak teknik bulgular

Bu bölümde farklı ekosistemlerde tekrarlanan ilkeler bir kez yazılmıştır. Üreticiye özgü gözlemler §3–7'de korunur. Aşağıdaki A01-ORTAK kimlikleri yeni onaylanmış ürün gereksinimleri değil, araştırma sınıflandırmalarıdır.

| Kimlik | Ortak konu | Birleştirilmiş araştırma ilkesi |
|---|---|---|
| A01-ORTAK-01 | Kimlik ve sürüm | Üretici/model/ham firmware etiketi, sunucu veya köprü sürümü, gerçek cihaz kimliği, etkin araç ve modül ayrı tutulur; katalog ve keşif bilgisi yetkili cihaz bağlantısı değildir. |
| A01-ORTAK-02 | Gözlem geçerliliği | Eksik alan, açık null, geçersiz sayı, desteklenmeyen özellik, gerçek sıfır ve eskimiş veri ayrı anlamlardır. Ekran varsayılanları ölçüm değildir. |
| A01-ORTAK-03 | Zaman kökeni | Ağ alım zamanı, uzaktaki olay zamanı ve fiziksel örnek zamanı farklıdır. Kısmi güncelleme atlanan alanın yaşını yenilemez; sessizlik de geçerli ölçüm değildir. |
| A01-ORTAK-04 | Oturum ve bütünlük | Bağlantı dönemi, tam başlangıç durumu, yanıt korelasyonu, değişiklik bildirimi, kopma ve yeniden bağlantı ayrı olgulardır. Eksik/başarısız yanıt yayınlanmış geçerli veri sayılmaz. |
| A01-ORTAK-05 | Termal kaynak kimliği | Nozül, yatak bölgesi, kart, kurutucu, ortam ve gerçek kabin havası birbirine dönüştürülemez; hedef, tahmin ve ölçüm ayrıdır. Fan isteği, PWM, RPM ve gerçek hava akışı eşdeğer değildir. |
| A01-ORTAK-06 | Durum ve iş | İş, makine, kullanıcı arayüzü, bakım, yükseltme ve aksesuar durumları ayrı ad alanlarıdır. Bilinmeyen durum güvenli boşta veya ısıtma yetkisi değildir. |
| A01-ORTAK-07 | Kaynak maliyeti | Tampon, kuyruk, ayrıştırma derinliği, depolama ve zamanlama sınırları bağımsız ölçüm gerektirir; host deneyinden ESP32 RAM/CPU sonucu çıkarılmaz. |
| A01-ORTAK-08 | Yetki ve güvenlik | CRC/checksum, ulaşılabilirlik, port açılması veya bağlantı bayrağı kimlik doğrulaması değildir. Yalnızca yetkili salt-okuma gözlem; üretici erişim kontrolleri korunur. |
| A01-ORTAK-09 | Bağımsız güvenlik | Ağ telemetrisi bağlamdır; kalibre yerel algılama, bağımsız koruma ve fiziksel doğrulamanın yerine geçmez. Üretici kontrol katsayıları, GPIO eşlemeleri, güvenlik eşikleri veya kodu alınmaz. |
| A01-ORTAK-10 | Kanıt seviyesi | Katalog, kaynak, hata bildirimi, merge, yayımlanmış sürüm, yüklü cihaz ve ölçülen fiziksel davranış ayrı seviyelerdir. Aynı bulgunun çapraz doğrulanması yeni hata veya yeni test sayılmaz. |

Kaynak ve gereksinim izi: [research/agent01/traceability-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md) · [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md). Resmî taslak gereksinim ve P0 durumları değiştirilmemiştir.

<a id="a01-section-3"></a>

## 3. BIGTREETECH yardımcı ekosistemi

### 3.1 Arşiv, bütünlük ve kaynak kökeni

<a id="a01-btt-01"></a>

#### A01-BTT-01 — Organizasyon kapsamı

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-10 · **Başvuru:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

- Organizasyon kataloğu 195 farklı ad; bu sayı dosya düzeyi kapsam değildir. Ek tarama 38 seçili ağaç isteği (37 tamamlanmış ağaç, bir boş depo) ve ayrı KNOMI firmware dalı içerir.
<a id="a01-btt-02"></a>

#### A01-BTT-02 — İmaj bütünlüğü ve arşiv istisnası

**Kanıt:** STATİK / AÇIK · **Ortak ilke:** A01-ORTAK-10 · **Başvuru:** [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md).

- İlk 36 yardımcı uygulama imajı 53.160.624 bayttı; eksik 30 SHA-256 hesabı sonradan tamamlandı. 15 ek imajla ortak tarihsel arşiv 57 benzersiz uygulama ve 87.146.896 bayta ulaştı: 51 yardımcı, 6 birincil. XOR ve gömülü SHA-256 eşleşmesi 57/57, katı imaj bitiş sınırı 56/57. Altı birincil imaj AJAN 00 kapsamına aittir; toplamda tekrar sayılmaz.
- PandaSensePro 01.00.00.00 sonundaki 5.840 bayt açıklanmamış ek veri ayrı istisnadır. Önek digest eşleşir; dosya imza/yayıncı kimliği veya ek verinin amacı doğrulanmış değildir.
- İki birleşik kurtarma kapsayıcısı toplam 3.176.800 bayt; gömülü uygulamalar önceki arşivdeki uygulama veya doğrulanmış önekle eşleşir. Yeni uygulama sayılmaz. Bölüm tablosu fiziksel flash/rollback kanıtı değildir. Altı release-only paket metadata düzeyinde kalmıştır.
<a id="a01-btt-03"></a>

#### A01-BTT-03 — Yardımcı kod örtüşmesi

**Kanıt:** STATİK / çıkarım sınırı · **Ortak ilke:** A01-ORTAK-09, A01-ORTAK-10 · **Başvuru:** [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md).

- 64 baytlık yönlü örneklem karşılaştırması SDK kodunu da içerir: 13.855 uygun bloktan beş yardımcı referanstan herhangi biriyle 5.548 (%40,04), hiçbiriyle 8.307 (%59,96), beşinin tamamıyla 791 (%5,71) eşleşir. Son çoklu aday algoritması RGB 5.526, Jetpack 4.570, Lux 4.564, Lungs 1.285, Alarm 866 eşleşmesini verir; eski RGB 5.525/Jetpack 4.569 değerlerinin yerine geçer. Bu oranlar fonksiyon eşitliği veya üreticiye ait uygulama kodu oranı değildir.
- Aynı C3/IDF5.1.4 RGB Controller en güçlü gözlenen referans; Jetpack V2 ve Lux RGB onu izler. Cooler ve Aura varyantları daha düşük örtüşme gösterir. Bu sonuçlardan PCB eşlemesi ya da termal kontrol yetkisi çıkarılmaz.

### 3.2 Yararlı kaynaklar ve ayrımlar

<a id="a01-btt-04"></a>

#### A01-BTT-04 — Yardımcı ürünlerin işlevsel ayrımı

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-09 · **Başvuru:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

Vent, Lungs, Status ve Knomi ağ/OTA/UDP/MQTT izleri; Vent kılavuzunda UDP/SSDP keşfi. PandaPWR belgelerinde komut kimliği, tam/kısmi durum ve bütünlük bilgisi. Bifrost broker izleri broker zorunluluğu değildir. SensePro şema ve Moonraker sensör eşlemesi Breath donanımını kanıtlamaz. PandaTouch IDF/PlatformIO ekran geliştirme şablonları tam ticari firmware değildir. KNOMI Arduino firmware dalı gerçek açık kaynak olmakla birlikte güncel PandaKnomi imajlarının kaynağı olduğu doğrulanmamıştır; ayrı Moonraker, Wi-Fi, mDNS, OTA, EEPROM ve SHT4x işlevleri incelendi. Marlin/Klipper termal denetim, AsyncElegantOTA hata durumları ve Pop Station Mini yapılandırma tutarlılığı kavramsal referans; farklı donanım/otomatik yeniden başlatma davranışları taşınmaz.

<a id="a01-btt-05"></a>

#### A01-BTT-05 — Varlık sıkıştırması ve kaynak maliyeti

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-07 · **Başvuru:** [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md).

GZIP arayüzlerinin tarihsel hesapları: Status 283.033 B düz HTML ve 62.952 B sıkıştırılmış kaynak farkı 220.081 B; net imaj farkı 205.440 B. Birincil Breath 1.0.4→1.0.5 için 170.635 B kaynak farkı / 171.216 B imaj farkı (%99,66), yalnızca tarihsel bağlam. Akışlı önceden sıkıştırılmış bağımsız varlık yaklaşımı araştırılmıştır; ölçülen hedef heap/CPU değildir.

<a id="a01-btt-06"></a>

#### A01-BTT-06 — Upstream karşılaştırması

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-07, A01-ORTAK-09, A01-ORTAK-10 · **Başvuru:** [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md).

| Çatal (gözlem anı) | İleri | Geri | Araştırma sonucu |
|---|---:|---:|---|
| RepRapFirmware | 1 | 5379 | Seçili ısıtıcı modelleme ve bağımsız izleme kavramları |
| Moonraker | 0 | 953 | Protokol davranışı, çatal aktarımı yok |
| ESP-Protocols | 1 | 673 | Eski kapanış hatası yaması; daha yeni upstream düzeltmeleriyle problem alanı karşılaştırması, çalışma zamanı eşitliği yok |
| FluidNC | 0 | 914 | Akışlı varlık ve görev mimarisi; C3 kaynak ölçümü değil |

<a id="a01-btt-07"></a>

#### A01-BTT-07 — Saha bildirimleri ve bağımsız test modeli

**Kanıt:** BİLDİRİM / SENTETİK · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04, A01-ORTAK-07 · **Başvuru:** [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md).

Hata kayıtları: #31'de 1536 B çalışırken 1792 B başarısız olduğu bildiriliyor; kesin sınır doğrulanmadı. #32'de AP yeniden bağlantısı çalışmış bildirimi; #39 destek üzerinden geri alma bilgisi, gerçek paket/prosedür yok. 12 eşdeğer anlamlı 316–8192 B ASCII JSON test girdisi; 56/56 bağımsız model vakası. Gerçek WebSocket, cihaz ya da donanım testi yok.

<a id="a01-btt-08"></a>

#### A01-BTT-08 — Birincil protokol araştırmasının sınırı

**Kanıt:** STATİK / AÇIK · **Ortak ilke:** A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-09 · **Başvuru:** [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md).

Birincil protokol tarihsel referansı: önceki 1.x MQTT, HA entity ve Moonraker alan envanteri ile 04.x BLE/BIQU Hub farkları, fiziksel fault davranışını kanıtlamaz. Önceden önerilen S01–S20 doğrulama senaryoları çalıştırılmadı; bu 20 maddeyi test toplamına ekleme.

Kanıtlar: [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md) · [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md) · [research/expansion-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01.md) · [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md) · [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md) · [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md).

<a id="a01-section-4"></a>

## 4. Bambu Lab

### 4.1 Kapsam ve yetenek matrisi

<a id="a01-bbl-01"></a>

#### A01-BBL-01 — Katalog ve model yetenekleri

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-10 · **Başvuru:** [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md).

11 depo metadata, üç ağaç 13.327 blob (Studio 12.478, wiki 847, Handy 2). Wiki uygulama altyapısı ve Handy ağacının sınırları kaydedildi. Studio AGPL-3.0; kapalı isteğe bağlı ağ modülü incelenmedi. 18 model ID, 42 sürüm anahtarlı kayıt; taban yapılandırma 00.00.00.00. 13 kabin, 12 görüntüleme, 8 düzenleme bayrağı, N8 bilinmiyor. İki H2C kimliği ayrı.

| Model ID | Etiket | Kabin | Görüntüleme | Düzenleme | Kabin/Aux fan |
|---|---|---|---|---|---|
| BL-P001 | X1 Carbon | E | E | H | E/E |
| BL-P002 | X1 | E | E | H | E/E |
| C11 | P1P | H | H | H | E/E |
| C12 | P1S | E | H | H | E/E |
| C13 | X1E | E | E | E | E/E |
| N1 | A1 mini | H | H | H | H/H |
| N10 | H3C | E | E | E | E/E |
| N11 | P3C | E | E | H | E/E |
| N2S | A1 | H | H | H | H/H |
| N6 | X2D | E | E | E | E/E |
| N7 | P2S | E | E | H | E/E |
| N8 | N8 | ? | ? | ? | ?/? |
| N9 | A2L | H | H | H | H/H |
| O1C | H2C | E | E | E | E/E |
| O1C2 | H2C | E | E | E | E/E |
| O1D | H2D | E | E | E | E/E |
| O1E | H2D Pro | E | E | E | E/E |
| O1S | H2S | E | E | E | E/E |

E/H/? yalnızca seçili masaüstü kaynak metadata bayraklarıdır; pazar mevcudiyeti, minimum firmware veya fiziksel yetenek beyanı değildir. X1/X1C, P1 ve A serisinde sürüme bağlı MQTT/AMS bayrakları ayrı incelendi; ayrıntılı kayıtlar stage 02/03 kanıtlarında. X1 Carbon gerçek yetkili LAN gözlemi henüz yok.

### 4.2 Telemetri ve sürüm farkları

<a id="a01-bbl-02"></a>

#### A01-BBL-02 — Telemetri kaynakları ve durum şeması

**Kanıt:** STATİK / SENTETİK · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-05, A01-ORTAK-06 · **Başvuru:** [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md).

- Legacy kabin alanları ve yeni packed chamber/bed kaynakları birlikte incelendi; yeni alanların masaüstü uygulamasında önceliği gözlendi. Çelişkili aynı-frame ölçüm bağımsız modelde kabul edilmez. Nozül kimliği, kabin, yatak, fan gear/airduct, dryer ayrı. Fan gear fiziksel RPM değildir. HMS dört parçalı attr ve kod/seviye bilgisi ayrı ad alanı; bilinmeyen seviye bilinmiyor.
<a id="a01-bbl-03"></a>

#### A01-BBL-03 — Tam durum, delta ve oturum

**Kanıt:** STATİK / SENTETİK · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Başvuru:** [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md).

- push_status tam/delta başlangıç ve geri yükleme ayrımı; eksik alan eski snapshot'tan gelebilir. Geri yükleme hatası sayacı ve yeniden eşitleme davranışı kaynakta görülür; gerçek taşıma sıra garantisi varsayılmaz. Durum 0–11 ve eski metin etiketleri farklı; bitirme, hata, durdurma ve geçişler ayrı.
<a id="a01-bbl-04"></a>

#### A01-BBL-04 — Readiness ve alım zamanı

**Kanıt:** ADAY / izole aritmetik · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Başvuru:** [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md).

- **ADAY:** v01.10.02.64, v02.00.00.95 ve sabitlenmiş Studio kaynağında is_info_ready geçen süre farkı yönü ve mikro-saniye/mili-saniye karşılaştırması tutarsız; izole aritmetik doğrulandı, bütün uygulama kusuru yeniden üretilmedi. parse_json alım zamanını veri doğrulamasından önce güncelleyebilir. Ortak ilkeler 02–04 ile birleştirildi.
<a id="a01-bbl-05"></a>

#### A01-BBL-05 — Bağlantı ve yetkilendirme

**Kanıt:** STATİK / BİLDİRİM · **Ortak ilke:** A01-ORTAK-04, A01-ORTAK-08 · **Başvuru:** [research/bambulab-02-field-reports.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-field-reports.json).

- Tarihsel 30/15/3/5 saniye masaüstü bağlantı zamanlamaları fiziksel güvenlik süresi değildir; desteklenen normal izleme erişimi ve üretici izinleri korunur. Beş saha bildirimi aşama 02'de; keşif, yetkili bağlantı, veri başlangıcı ve video yeteneği ayrımı korunur.
<a id="a01-bbl-06"></a>

#### A01-BBL-06 — HMS kaynak envanteri

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-07 · **Başvuru:** [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md).

- HMS kaynak envanteri 378 dosya / 214.358.669 B (149 JSON, 228 PNG, 1 JPG); üç JSON şekil/metadata için okundu, sözlük içeriği alınmadı. Türkçe sözlük dahil masaüstü lokalizasyon kaynakları gömülü hedefe taşınmaz.

### 4.3 Host prototip

<a id="a01-bbl-07"></a>

#### A01-BBL-07 — C++23 host projeksiyon deneyi

**Kanıt:** SENTETİK / HOST · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-07 · **Başvuru:** [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json).

Bağımsız C++23 sınırlı ASCII tam tampon projeksiyonu; cJSON ve jsmn lisans/allocator/token kaynakları kavramsal incelendi, bağımlılık seçilmedi. Araştırma sınırları 32 KiB girdi, derinlik 12; genel JSON, Unicode, bilinmeyen mükerrer anahtar reddi, akışlı parser, packed yeni alan, MQTT/TLS veya güncellik uygulaması değildir. 288 ayrı vaka ASan/UBSan ve optimize GCC13.3 yapılarda 288/288; 6×10.000 host deneyi. Çıktı 24 B, parser 48 B, derleyici stack tahminleri 96/240/32/96 B farklı fonksiyonlar içindir; giriş tamponu/çağrı yığını dahil değildir. Hedef kaynak kazancı iddiası yok.

Kanıtlar: [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md) · [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md) · [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md) · [research/agent01/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/README.md) · [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json).

<a id="a01-section-5"></a>

## 5. Klipper ve Moonraker (upstream)

### 5.1 Kaynaklar ve sıcaklık mimarisi

<a id="a01-klp-01"></a>

#### A01-KLP-01 — Kaynak kökeni ve termal katmanlar

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-05, A01-ORTAK-09, A01-ORTAK-10 · **Başvuru:** [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md).

İki depo 7.987 listelenmiş blob; BIGTREETECH Klipper çatalı seçili karşılaştırmada upstream'e göre 797 geri, 0 ileri. 41 kaynak referansı / 36 ayrı yol pinned ağaçla doğrulandı; bütün içerik/semantik denetim değil. Host düzenleme, ısı yükselme/error gözetimi, MCU aralık kontrolü ve zamanlanmış çıkış davranışı ayrı katmanlardır. PID türev/entegral sınırlaması, Steinhart-Hart/beta ve ADC interpolasyonu kavramsal incelendi, fiziksel kalibrasyon veya katsayı taşınmadı. Watchdog görevi donanımsal termal kesici değildir.

<a id="a01-klp-02"></a>

#### A01-KLP-02 — Gözlem ve sayısal önkoşul adayları

**Kanıt:** ADAY · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05, A01-ORTAK-07 · **Başvuru:** [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md).

**Statik adaylar, tekilleştirilmiş:** (a) stale get_temp sıfır verirken get_status cached değeri sunabilir; heater_fan bu ayrımdan etkilenebilir; (b) truthiness tam sıfır agregasını atlayabilir; (c) ADC referans farkı/kalibrasyon eğimi sıfır bölme önkoşulu; (d) host temperature exception cached sıfır ve timer durması; (e) controller_fan callback sayısı ile geçen zaman farklı; (f) pulse/tachometer ve scheduled output kuyruğu yerel sınır/yaş belirsizliği; (g) PID kalibrasyonunun izole genlik/periyot aritmetik önkoşulları. Bunlar bütün uygulamada yeniden üretilmiş arızalar değildir. Referans: klipper-01–04.

### 5.2 Protokol ve zaman

<a id="a01-klp-03"></a>

#### A01-KLP-03 — Native API ve Moonraker aboneliği

**Kanıt:** STATİK / SENTETİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-03, A01-ORTAK-04 · **Başvuru:** [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md).

Native Klipper Unix socket ETX JSON çerçevesi, Moonraker WebSocket/HTTP nesne sorgusu ayrı. Request ID yanıtlar sıra dışı gelebilir; status değişiklik alanları, açık null ve tam sorgu farklı; olay zamanı remote monotonic, fiziksel örnek zamanı değildir. Güncel Moonraker belgesi persistent WebSocket/Unix subscription, yenisinin önceki aboneliği değiştirmesi ve boş nesne ile iptal davranışını belirtir; tarihsel HTTP-associated bağlantı notları güncel HTTP abonelik desteği değildir. Upstream seçili subscription path yeni sorgu alıp caller'a filtreler; cache exclusions caller sonucunu silmez. U1 farkı §6.3'te tek kez.

<a id="a01-klp-04"></a>

#### A01-KLP-04 — MCU zaman, örnek ve iş metadata

**Kanıt:** STATİK / SENTETİK · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-09 · **Başvuru:** [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md).

MCU scheduling/shutdown ve 32-bit clock/sequence wrap; half-range belirsizliği, reset ve rollover ayrımı. ADC batched sample time, count ve overflow, bulk queue session reset; komut ACK'si ters yöndeki kayıp örneği garanti etmez. Native regresyon harness sözlük/platform araçları gerektirir, çalıştırılmadı. Print_stats virtual_sdcard yapılandırmasına bağlı; idle_timeout çalışma durumu baskı işi değildir, layer alanları optional. Sensor extrema host başlangıcından itibaren, zaman penceresi değil. Normalized fan speed ve tachometer RPM ayrı, tachometer yoksa null. 190/190 sentetik kayıt; gerçek ağ/target testi yok.

Kanıtlar: [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md) · [research/agent01/klipper-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02.md) · [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md) · [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-6"></a>

## 6. Snapmaker

### 6.1 Model ve arayüz aileleri

<a id="a01-smk-01"></a>

#### A01-SMK-01 — Envanter ve model aileleri

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-06, A01-ORTAK-10 · **Başvuru:** [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md).

42 depo katalog; stage01 7 ağaç 11.256 blob; stage04 6 ek ağaç 8.602; stage05 U1 Fluidd 815; stage09 5 ek ağaç 2.335. Bunlar aşama envanterleri, benzersiz dosya içerik toplamı değildir. 65/65 önceki kaynak kaydı 63 ayrı sabitlenmiş yol / 14 snapshot ile eşleşti.

| Aile | Kaynakta görülen yol / başlık | Önemli ayrım |
|---|---|---|
| Original / Original extended Z | Legacy metin seri, tek nozül; lazer/CNC seçenekleri | Yetkili fiziksel erişim ve Original LAN desteği kanıtlanmadı |
| A150/A250/A350 | SM2 legacy ve modüle göre SACP | Tek/çift nozzle, lazer/CNC aktif başlığı ayrı |
| Artisan | SACP TCP/serial, dual zone, farklı çift nozül modülleri | Yatak ikinci bölge kabin havası değildir |
| J1 | SACP IDEX | İki nozzle ayrı; seçili enclosure fan/door alanı desteklenmiyor |
| U1 | Kendi Klipper/Moonraker/Fluidd türevleri | Upstream ile API adı aynı olsa da cache/alan davranışı farklı |
| Ray | Lazer kaynak metadata | FFF kapsamı değil |

### 6.2 SACP/SSTP ve modül gözlemleri

<a id="a01-smk-02"></a>

#### A01-SMK-02 — Protokol ve sıcaklık kaynağı ayrımı

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-08 · **Başvuru:** [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md).

SACP belge ve TS/Java alıcıları, J1/Artisan controller kayıtları karşılaştırıldı. 13 bayt SACP header ile eski 8 bayt SSTP header farklı; length/checksum ve bütünlük kontratları ayrı. SACP scaled integer sıcaklık ile signed/unsigned target farklılıkları ve zone/extruder kimlikleri kaynakta sabitlendi; gerçek paket/ABI doğrulaması yok. Internal SM2 bus yüksek bayt önce, tenths ölçüm; LAN protokolü değildir. J1 tek bed zone signed target, Artisan koşullu ikinci zone unsigned target ve mode suffix; J1 hotend aboneliğinde her nozzle ayrı kayıt. Enclosure ölçüm desteği yoksa placeholder sıfır ölçüm değildir. Drybox ve motherboard sıcaklığı farklı kaynaklardır.

<a id="a01-smk-03"></a>

#### A01-SMK-03 — Çerçeveleme ve sonuç işleme adayları

**Kanıt:** ADAY · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-04, A01-ORTAK-07, A01-ORTAK-08 · **Başvuru:** [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md).

**ADAY grupları:** TS/Java request sıra sınırı ve zero ID seçimi farklı; result gate öncesi decode, unmatched ACK, sınırlı süre/kapasite kanıtı ve pending temizliği belirsizlikleri. Java ekran alıcısında eksik minimum length guard adayı; Cura eklentisinde integrity kontrolü ve parçalı okuma, duplicate dispatch koşulu adayları. Bunlar test edilmemiş kaynak olasılıklarıdır, çalışır protokol kusuru veya güvenlik açığı iddiası değil. CRC yetkilendirme değildir. Ayrıntılı kaynak tanımlayıcıları ve veri biçimleri stage01/02/04/09 kanıtlarına bağlıdır.

<a id="a01-smk-04"></a>

#### A01-SMK-04 — Legacy modül ve ekran durumları

**Kanıt:** STATİK / ADAY · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-05, A01-ORTAK-06 · **Başvuru:** [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md).

SM2 screen coarse status 0 birçok durumu birleştirir, 3/4 work/pause bağlamı; upgrade sırasında yanıt bastırılabilir. İkinci nozzle alanı koşullu yazım adayı. Luban varsayılan extruder/IDEX ve ilk bed-zone seçimi, eksik sağ nozzle'ı sıfıra dönüştürme, module key/index karışımı ve tekrar eden modül dizileri statik adaylar. Ortak ID13 ve revizyon heuristiği cihaz yeteneği kanıtı değil. MotherBoardTemperatureInfo tekrar parse/ortak mutable referans adayı. Fan ve door ayrı; modül geri beslemesi/sentinel ve asimetrik door validation aralıkları incelendi, üretici fiziksel ayarları alınmadı.

### 6.3 U1 farkları (upstream ile birleşik)

<a id="a01-smk-05"></a>

#### A01-SMK-05 — U1 türevlerinin kapsamı

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-06, A01-ORTAK-10 · **Başvuru:** [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md).

161 seçili Klipper Python yolu: 24 aynı, 103 farklı blob, 34 karşılaştırma ağacında yok. 39 Moonraker yolu: 8 aynı, 26 farklı, 5 karşılaştırma ağacında yok. GitHub fork metadata false; soy ilişkisi ispatlanmadı. U1 machine_state 15 ayrı numeric durum, job/maintenance/action ayrımı; purifier preheat/cooling/hot-chamber ve optional external sensor/RPM ayrı; ADC current None/kalibrasyon metadata fiziksel güç doğrulaması değil. Stale sıcaklık/zero davranışı ortak ilke 02–03 altında, Klipper ile tekrar sayılmaz.

<a id="a01-smk-06"></a>

#### A01-SMK-06 — U1 cache ve eksik alan

**Kanıt:** STATİK / BİLDİRİM / ADAY · **Ortak ilke:** A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-04 · **Başvuru:** [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md).

**Birleştirilmiş tek cache bulgusu:** U1 covered subscription, cache'deki eski alanı son genel eventtime ile döndürebilir; config/settings exclusions alan eksikliğine yol açabilir. Upstream seçili kod yeni query alır. U1 #5 saha bildirimi koşullu mekanizmayı destekler, gerçek arıza yeniden üretilmedi. Stage03, stage06, moonraker-contract aynı bulgunun çapraz kanıtıdır. Job disconnect→error dönüşümü ve string identity karşılaştırması aday; exception system/motion namespace ayrı. Fluidd ordinary update coalescing yeni mesaj gelmezse son pending update'i bekletebilir; chart/default/monotonic ve wall-clock ayrımı. U1 docs RPM alanının olmaması çalışma zamanında RPM yokluğu değildir.

### 6.4 Original, saha ve sürüm metadata

<a id="a01-smk-07"></a>

#### A01-SMK-07 — Original bağlantı yolu ve saha kanıtı

**Kanıt:** STATİK / BİLDİRİM / ADAY · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-04, A01-ORTAK-08, A01-ORTAK-10 · **Başvuru:** [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md).

Luban 4.8.2→4.9.0 detector-path değişimi kesin; timeout binary fallback, kısa marker ve completion static adayları; #2435 regresyonunun nedenselliği kanıtlanmadı. Port open, protocol hint ve hazır uygulama farklı. Marlin text parser'da sayısal doğrulama adayı; startup/close komut dizileri taşınmadı. DHCP/ad ve model ilanı mutlak kimlik değil; 10 saha kaydı (#1824, #2382, #2435, #2467, #2189, J1 #1, Artisan #1, U1 Moonraker #5, U1 Klipper #15/#18). Preview ve live, ETA eksik ve sıfır, izin reddi ve geçici bağlantı hatası ayrımı. U1 control binary/PIN normal yetkilendirmesi korunur.

<a id="a01-smk-08"></a>

#### A01-SMK-08 — Release metadata ve belge sınırları

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-10 · **Başvuru:** [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md).

EN/CN metadata eşleşmesi: Artisan V2.8.1_20260626, SM2 V1.21.0_20260213, J1 V2.8.0_20251217. Yayın metadata, binary veya minimum destek kanıtı değil. Toolhead ve firmware metadata belgeleri, conditional temperature reporting incelendi. Luban-test 26 seçili yol, 9 aynı/17 farklı/0 yalnız. 333/333 sentetik model kaydı; gerçek ağ, serial, ABI ve cihaz doğrulaması yok.

Kanıtlar: [research/agent01/snapmaker-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01.md) · [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md) · [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md) · [research/agent01/snapmaker-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04.md) · [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md) · [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md) · [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md) · [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md) · [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md) · [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-7"></a>

## 7. Prusa

### 7.1 Sağlayıcı ayrımı ve kapsam

<a id="a01-pru-01"></a>

#### A01-PRU-01 — Katalog ve sağlayıcı ayrımı

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-10 · **Başvuru:** [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md).

86 depo adı tek katalog sayfasında; 5 öncelikli tree 22.082 blob, SDK/Connect 2 ağaç 7.533 blob, Slicer/FFF 2 ağaç 7.023 blob, MMU/SL1 2 ağaç 2.438 blob. Seçili kaynak kapsamı tamamlandı; bütün 86 depo içeriği audit edilmedi. Arşiv kapsamı ve tarihsel eksiklik A01-GAP-01 kaydında ayrı yönetilir.

| Sağlayıcı | Gözlenen bilgi | Sınır |
|---|---|---|
| Buddy firmware içi PrusaLink | Yerel HTTP status/info/job/storage, active nozzle/bed/fan RPM | Seçili status renderer'da kabin alanı yok; fiziksel sample age alanı yok |
| Python Prusa-Link | MK2.5/MK2.5S/MK3/MK3S/MK3S+; pinned README min firmware 3.14.0 | Köprüye özgü doküman; modern embedded Link için genellenemez |
| Self-hosted Prusa Connect | Sunucu/driver/device/tool metadata, state/events | Ayrı provider; embedded Link ile birleştirilmez |
| Home Assistant | Connect server entegrasyonu, per-head sensor ve durum | Aynı yazıcı iki entegrasyonda temsil edilebilir; UI entity ölçüm değil |
| PrusaSlicer / FFF presets | Host seçimi ve profil kataloğu | Preset ve bağlantı testi gerçek API/firmware desteği değil |
| MMU / SL1 | Ayrı aksesuar firmware / SLA sistem imajı | FFF kabin veri sağlayıcısı olarak sayılmaz |

### 7.2 API, kimlik ve iş durumu

<a id="a01-pru-02"></a>

#### A01-PRU-02 — Yerel API, sıcaklık ve sürüm semantiği

**Kanıt:** STATİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-05 · **Başvuru:** [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md).

v6.0.0, v6.2.0, v6.3.0, v6.4.0 ve pinned Buddy master: 20 path/blob kaydı, 18 ayrı path/blob çift; v6.2/v6.3 status renderer ve basic_gets aynı. Dört ayrı renderer'da temel alanlar korunur, flow kaynağı master'da seçili virtual tool, önceki sürümlerde active hotend. Optional job/time, geçersiz kalan süre alanı atlanır. Job yok 204 olabilir, hata yanıtı job yok değildir. Legacy tool0 fiziksel nozzle 0 iken status aktif nozzle; çoklu nozzle farklılığı doğaldır. Storage shape Buddy object vs bridge list. **Version server alanı** Buddy'de lwIP/network stack, Python bridge'de paket sürümü; aynı anahtar aynı semantik değil. Connect internal parametreleri (bazı chamber/filtration dahil) yerel Link erişimi anlamına gelmez; seçili path missing chamber değerini zero fallback ile sunabilir. Prusa-Link cache ve adaptive cadence, omitted values merge; alım zamanı fiziksel yaş değildir.

<a id="a01-pru-03"></a>

#### A01-PRU-03 — İş, tool ve server gözlem kimliği

**Kanıt:** STATİK / SENTETİK · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-02, A01-ORTAK-03, A01-ORTAK-06 · **Başvuru:** [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md).

Köprüde base/print/override state ve dışa verilen durum, iş kimliği başlangıç/recovery/ending ayrı; dış etiket her iç durumu göstermez. Firmware model sözcüğü, normalize profil ve alias ayrı; XLP/3.1.1→XL+ kaynak metadata. Eski flat tool modeli kısmen yerini head/feeder ağacına bırakmış; selected head ve loaded slot farklı. Connect SDK timestamp envelope fiziksel örnek zamanı değil. Home Assistant null patch path'i kaldırabilir, head-zero fallback fiziksel seçim değil. Telemetry notification replay offset içermez; durable state cursor ölçüm tamlığı değil. Printer status, job, accessory, optional storage ve UI fallback ayrı.

### 7.3 Saha ve sürüm kanıtı

<a id="a01-pru-04"></a>

#### A01-PRU-04 — Saha, release ve profil metadata

**Kanıt:** STATİK / BİLDİRİM · **Ortak ilke:** A01-ORTAK-01, A01-ORTAK-05, A01-ORTAK-10 · **Başvuru:** [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md).

Buddy #4459/#5313 kabin/filtration telemetrisi talebi; #5570 INDX per-tool identity bildirimi, #5555/#5193 uygulama bağlantısı kaybı. Link #1044 yönlendirilerek kapalı, #1032 gecikme/BUSY, #1024 eksik sıcaklık, #1036 aksesuar. 9 issue gövdesi, 6 thread'de 43 yorum döndü, seçili yorumlar incelendi. PR #5194 kabin status önerisi inceleme anında birleşmemiş. Link PR #1009 ve #1080 merge commit'leri pinned master geçmişinde fakat 0.8.1 etiket geçmişinde değil; 0.8.2/v0.8.2 çözülmedi. Merge, release, yüklü sürüm ve gerçek cihaz sonucu ayrılır. Prusa stage08: 59/59 önceki path/blob kaydı, 51 ayrı yol / 10 snapshot eşleşmesi. Stage09 yedi kaynak doğrulandı; preset index 413 sürüm satırı, 2.5.20 ilk listelenen profil, slicer min 2.9.6; firmware API min sürüm değildir. Slicer optional storage HTTP hata toleransı ve server list success, gözlem başarısı değildir. 124/124 sentetik model kaydı; cihaz yok.

Kanıtlar: [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md) · [research/agent01/prusa-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03.md) · [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md) · [research/agent01/prusa-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05.md) · [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md) · [research/agent01/prusa-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07.md) · [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md) · [research/agent01/prusa-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09.md) · [research/agent01/prusa-10.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10.md) · [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md).

<a id="a01-section-8"></a>

## 8. Doğrulama ve mükerrer kayıtların düzeltilmesi

### A01-VER-01 — Test sonuç defteri

| Alan | Test dosyası | Başarılı sentetik kayıt |
|---|---:|---:|
| BIGTREETECH yardımcı | 1 | 56 |
| Bambu Lab | 3 | 165 |
| Klipper | 4 | 190 |
| Snapmaker | 9 | 333 |
| Prusa | 5 | 124 |
| **Toplam** | **22** | **868/868** |

Son doğrulanmış birikimli CI: [51480056533](https://github.com/decopa-eng/THERMION/actions/runs/51480056533), 0 uyarı satırı. Stage04 Bambu ayrı host CI: [51467644201](https://github.com/decopa-eng/THERMION/actions/runs/51467644201), 288 farklı vaka iki yapılandırmada PASS. 288+288 olarak farklı vaka sayılmaz; 868 ile kapsam eşdeğerliği/dedup kanıtı olmadığından tek benzersiz test toplamı hesaplanmaz. Önceki 411/744/775/... ara CI sayıları kümülatiftir. Son ledger 22 dosyada test adı tekrarı olmadığını doğrular; farklı suite'ler arasında semantik benzersizlik iddiası yok.

### A01-VER-02 — Tekilleştirme ve düzeltme defteri

| Düzeltilen tekrar/çelişki | Birleşik karar |
|---|---|
| Yardımcı 36/42/57 imaj sayıları | Son corpus 57; ara toplamlar tarihsel, iki kurtarma kapsayıcısı yeni app değil |
| RGB/Jetpack eski örneklem sayıları | Son exact multi-reference sayıları §3.1'de; eski tek-aday hesabı geçersiz değil fakat son yöntem öncelikli |
| Bambu tazelik ve readiness, Klipper/U1 stale zero, Prusa cache | Ortak A01-ORTAK-02/03; provider-specific örnekler ayrı |
| U1 cache/eksik alan #5 | Tek bulgu; stage03/06 ve Moonraker kontrat çapraz kanıt |
| Provider identity ve alias, firmware/minimum/profile | Ortak A01-ORTAK-01/10; model listeleri runtime destek tablosu değil |
| Fan isteği ve RPM, ikinci bed/dryer/board/kabin | A01-ORTAK-05; isim benzerliği fiziksel ölçüm değil |
| Eski “Prusa'ya başlanmadı” / sonraki kapanış kayıtları | Önceki kapsam kısıtı kaldırıldı; hedefli kaynak keşfi tamamlandı. Arşiv eksikliği, araştırma kapanışından ayrı (A01-GAP-01). |
| ESP32 “hiç doğrulanmadı” | Önceki izole cross object ve MQTT component build kanıtları var, tam hedef uygulama/runtime yok |
| Kaynak kimlik sayıları | Klipper 41, Snapmaker 65, Prusa 59 gibi audit sayıları ayrı kapsamlar; sonraki çapraz kayıtlar ve aynı yol farklı ref çiftleri topluca benzersiz kaynak sayılmaz |

Kaynak: [research/agent01/traceability-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01-evidence.json) · [research/agent01/prusa-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-ci.json) · [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json) · [research/agent01/prusa-10-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10-evidence.json). Bu birleştirme sırasında testler yeniden çalıştırılmadı.

<a id="a01-section-9"></a>

## 9. Açık işler ve gereksinim izleri

### 9.1 Gereksinim izlenebilirliği

| Ortak kayıtlar | Taslak gereksinim / backlog | Kabul durumu |
|---|---|---|
| A01-ORTAK-01, 08, 10 | THM-SAF-007/011; THM-OPEN-008/010 | Açık: kimlik, sağlayıcı, yüklü build ve yetkili gerçek bağlantı |
| A01-ORTAK-02, 03, 05 | THM-SAF-004/005/007/011; THM-OPEN-003/008 | Açık: ölçüm kaynağı, kalibrasyon, örnek yaşı |
| A01-ORTAK-04, 06 | THM-SAF-007/011; THM-OPEN-008 | Açık: gerçek oturum ve durum geçişleri |
| A01-ORTAK-07 | THM-SAF-007/011; THM-OPEN-006/008/009 | Açık: hedef build, parser, kaynak ve çalışma zamanı ölçümü |
| A01-ORTAK-09 | THM-SAF-001–014; THM-OPEN-001–005 | Açık: fiziksel güvenlik, bağımsız koruma ve resmi inceleme |

Bu eşleştirme taslakların karşılandığı anlamına gelmez. Tüm 14 taslak SAF kimliği ve ilgili backlog kalemleri önceki [izlenebilirlik kanıtında](traceability-01-evidence.json) ayrıntılıdır.

### 9.2 Açık işlerin tekil durum defteri

| Kimlik | Konu | Durum | İş türü / bağımlılık |
|---|---|---|---|
| A01-GAP-01 | Prusa 02 tarihsel arşiv eksikliği | ARCHIVE-INCOMPLETE | Belge/kanıt bütünlüğü; yeni araştırmanın veya genel GitHub yazma yeteneğinin engeli olarak değerlendirilmez |
| A01-GAP-02 | Gerçek yazıcı uyumluluğu | UNVERIFIED | Yetkili model/firmware/provider gözlemi ve bağımsız inceleme |
| A01-GAP-03 | ESP32 hedef kanıtı | PARTIAL | AJAN 02 izole build kanıtı mevcut; tam ürün link/runtime ve kaynak ölçümü açık |
| A01-GAP-04 | Fiziksel güvenlik | OPEN-P0 | Mevcut THM-OPEN-001–005 dağıtım kapıları; fiziksel kanıt ve inceleme |
| A01-GAP-05 | Prusa 0.8.2 sürüm kökeni | PUBLIC-CHANNEL-CHECK-COMPLETE / PROVENANCE-UNRESOLVED | Three public distribution surfaces corroborate 0.8.1; 0.8.2 artifact provenance remains unverified. |
| A01-GAP-06 | Strict clean-room ve lisans kabulü | OPEN | THM-OPEN-010; mevcut proje kabul süreci |

<a id="a01-gap-01"></a>

#### A01-GAP-01 — GitHub yazma yeteneği ve Prusa 02 arşivi

**Ayrım:** Sonraki yazma hataları çözülmüş, yeni Prusa ve birleşik araştırma kayıtları GitHub'a başarıyla işlenmiştir. Bu nedenle aktif ve genel bir GitHub yazma engeli **yoktur**. Ancak tarihsel aşama 02'nin ilk yazma işlemi tamamlanmamıştır; `c74bcae705151c35646f10e6622163e110883028` ağacında ilgili `prusa-02` dosyası bulunmadı. Önceki [triage kaydı](blocker-triage-01-evidence.json) da aynı eksikliği belgelemektedir. Bu kayıt, yeni entegrasyon çalışmasının zorunlu önkoşulu olarak tanımlanmamıştır; arşivdeki tarihsel boşluk olarak korunur. Aşama 02'nin arşiv kurtarması ancak izinli, doğrulanmış kanıtla kapatılır. Engellenen içerik yeniden üretilmedi, güvenlik kontrolü aşılmadı, test sayısına eklenmedi. Hedefli Prusa kaynak keşfi tamamlanmış durumdadır.

#### A01-GAP-02 — Gerçek yazıcı desteği

Bambu X1C yetkili LAN; Klipper yapılandırılmış nesneler; Snapmaker Original seri ve diğer model/dialect doğrulamaları; Prusa yüklü sağlayıcı/firmware. Kabul kanıtı: gerçek, yetkili gözlemler ve bağımsız değerlendirme. Kaynak araştırması tek başına yeterli değil.

#### A01-GAP-03 — ESP32

Agent 02 R006 and R018 remain valid isolated target evidence. R019/R020 failures remain historical records, but the corrected R021 experiment completed successfully (run 51486524137, head `a2ec882a6baf489d139be006972425d6f730da93`, completion 2026-12-24T01:55:33Z; run metadata independently checked). [R022 report](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/libc-r022.md), blob `e285faf6c55f0a8da5d75513eb535efde8a26441`, documents explicit archive ET_REL results: Picolibc TEXT/DATA/BSS 378/0/4 B vs Newlib 813/0/0 B; unresolved Newlib `__getreent` and no executable mean these are not final application footprint or runtime measurements. [R026 report](https://github.com/decopa-eng/THERMION/blob/dd491d87842664669df505ace09aa6522bf5255f/research/agent02/components-r026.md), blob `e1c1ffec8a88313e04963d7ea6a7957f552ad4ec`, records successful isolated cJSON 1.7.19~2, WebSocket 1.9.0 and mDNS 1.16.0 builds under IDF 6.1.1/Picolibc/GNU C++23. Agent 02 retains ownership of those experiments; this is a status cross-reference, not additional Agent 01 tests. Full SDK application link, runtime, measured resource use and physical validation remain open; status PARTIAL.

#### A01-GAP-04 — Fiziksel güvenlik

PCB/çıktı davranışı, heater/fan koruması, NTC kalibrasyonu, bağımsız fiziksel koruma ve güvenli güncelleme/kurtarma. [Kanonik açık kapılar](../open-issues.md) ve [taslak gereksinimler](../../spec/requirements.md) yetkili kayıttır. P0 kapıları offline araştırmanın genel engeli değil, dağıtım engelidir. Hiçbir güvenlik kapısı kapatılmadı.

#### A01-GAP-05 ve 06 — Sürüm kökeni ve clean-room kabulü

**A01-GAP-05 — Distribution provenance follow-up (2026-12-24; static metadata, no artifact execution).** This follow-up complements the existing Prusa stage 08 ancestry record and does not reconstruct the missing stage 02.

| Distribution surface | Observed result |
|---|---|
| [Official GitHub releases API](https://api.github.com/repos/prusa3d/Prusa-Link/releases?per_page=100) | Seven release records returned; newest published stable release is 0.8.1 (2024-07-02T06:47:26Z); no 0.8.2 record in this response. |
| [Official Raspberry Pi Imager catalog](https://prusa3d.github.io/Prusa-Link/prusalink.json) | Both single- and multi-instance image URLs reference 0.8.1, dated 2024-06-28; both compressed download lengths match GitHub asset metadata. |
| [Official Python package listing](https://pypi.org/project/prusalink/) | Latest listed version 0.8.1, published 2024-06-28; two release files, no provenance attestation displayed. |
| [Official repository branches API](https://api.github.com/repos/prusa3d/Prusa-Link/branches?per_page=100) | 22 branches returned; master matches previously pinned `f9c30a56109688ed5669c430b9dd2a595d57adf9`. No branch named 0.8.2 in the response. Tags API request not accepted by connector; no independent claim of exhaustive tag inventory. |
| [Issue 1032](https://github.com/prusa3d/Prusa-Link/issues/1032) | Existing field-report evidence refers to a support-channel 0.8.2 prerelease; this is not public distribution or artifact identity evidence. |

Artifact metadata, not independently calculated hashes:

| Asset | GitHub ID | Compressed bytes | Extracted bytes | Catalog SHA-256 of extracted image |
|---|---:|---:|---:|---|
| prusalink-0.8.1.img.xz | 176501769 | 785930128 | 3448222208 | `cb1ce29d3f9c0363512a699fc414087419b187f917186a91d15fdd9a2720517d` |
| prusalink-multi-instance-0.8.1.img.xz | 176504450 | 789348620 | 3452211712 | `085d5e5f4f57e3878cf6b1b67ab34a782c195243e88169044cae481a8d8db621` |

GitHub asset digest fields were null; the catalog hashes are for the extracted images, not the compressed downloads. PyPI reports SHA-256 `7c27f097df2463cbd22f9a425686c9305061dc7b59f4f00e9f75596b223e32d9` for the 0.8.1 sdist and `49db6774bafbbaf159b56583903256813a15fb080a3c52e591e7faa5bc420659` for the wheel. None of these four payloads was downloaded or executed. Dates describe different publication channels and do not establish a source-to-binary mapping.

**Disposition:** public-channel check complete (three corroborating distribution surfaces; two of two image download-size matches); 0.8.2 provenance remains unresolved. Do not repeat broad searches unless new distribution evidence appears. Do not infer absence of a private prerelease, installed version, or inclusion of the two post-0.8.1 merges. Treat 0.8.2 as an unverified raw version label until an authorized artifact and build identity can be reviewed. No new test count or compatibility certification.

**A01-GAP-06:** Strict clean-room and license acceptance remains governed by THM-OPEN-010. No vendor implementation, UI, firmware, coefficients or calibration table transferred; no deployment.

### 9.3 Değişiklik kaydı

| Revizyon | İşlem | Doğrulama |
|---|---|---|
| 01 | 36 araştırma raporu ve 84 makine-okunabilir kayıt birleştirildi | 120/120 arşiv kimliği, mükerrer arşiv yolu yok |
| 02 | Sistematik kayıt kimliği, kanıt sınıfı, ortak ilke ve kaynak eşleştirmesi; açık işlerin ayrı durumları; desteklenmeyen model alias'larının kaldırılması | 31 teknik kayıt grubu, 10 ortak ilke, 6 açık iş kimliği, 120 arşiv yolu korunur; yeni deney yok |
| 03 | Targeted public distribution metadata cross-check; Agent 02 R022/R026 evidence status refresh | Existing A01-GAP-03/05 records updated, no new finding IDs or tests; 120 historical archive entries retained; no P0 closure. |

<a id="a01-section-10"></a>

## 10. Sabitlenmiş arşiv ve kaynak kanıt indeksi (A01-ARCH)

Aşağıdaki arşiv bağlantıları eski araştırma dosyalarını korur. Her satırdaki Git blob kimliği, birleştirme için kullanılan sabitlenmiş kaynağı tanımlar; içerik ve semantik tekrar denetimi iddiası değildir. Bu belge tek birleşik okuma noktasıdır; makine-okunabilir sonuçlar ve geçmiş kanıtlar arşiv olarak kalır.

### 10.1 Birleştirilen 36 rapor

| Rapor | Git blob |
|---|---|
| [research/related-products.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.md) | `8720f17b5bf827d35ef4523c8e6ecf0f9c1da010` |
| [research/related-integrity/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/README.md) | `a6d52ea8cba43b93248df5478cda3f963fcfe686` |
| [research/protocol-observations.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/protocol-observations.md) | `9bfd5a28adeaf5cbfd31362decfafb010cdc4689` |
| [research/expansion-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01.md) | `8192cbfc172503e53c0378d7946dab7ea999068d` |
| [research/expansion-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02.md) | `36052fc26423e0f1fbe79dbc7fd45c8dbc5f5526` |
| [research/auxiliary-final.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final.md) | `cf630cedc316d06d84b5ae0c265b7ea1a015ffef` |
| [research/bambulab-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01.md) | `3f72ed85c58c10f6ea3a9e8c2abe338ada6705de` |
| [research/bambulab-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02.md) | `c44c422cfe70e8d59c0f02b2815449573b082238` |
| [research/bambulab-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03.md) | `50d6e9296098b40db53ed025e5ba66851aefa48a` |
| [research/agent01/README.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/README.md) | `5a0d14e66ad0eebc9c1152a9fcdde510544b82fc` |
| [research/agent01/klipper-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01.md) | `7d15aac5fb1d5c8d1654e2ea997c7a0e6c4d4299` |
| [research/agent01/klipper-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02.md) | `84a21cab4a0a61b75c413560b7647c88efbd3cf8` |
| [research/agent01/klipper-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03.md) | `a8e9ff4ad63b105b6b8673327db45f9d9dfaea68` |
| [research/agent01/klipper-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04.md) | `d8e27eecb69789f9ffd7dab1326f24d94072a45d` |
| [research/agent01/snapmaker-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01.md) | `e27149e46bb64fce50ec95d24d14543b4058f5e4` |
| [research/agent01/snapmaker-02.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02.md) | `a137cfd86e2b398b774ac401b97a3ecbd741fc36` |
| [research/agent01/snapmaker-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03.md) | `1023f8f0a72736a627fc109b90faa5d6302c3ed3` |
| [research/agent01/snapmaker-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04.md) | `a94c8f3607c12ca14de56f86dea3676f9c43aee0` |
| [research/agent01/snapmaker-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05.md) | `1872e22f321bce2069b0b7c9b4290e3eff6d3ef6` |
| [research/agent01/snapmaker-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06.md) | `3fb7efd5b9193ac0cf0ca776c31655bb71f19dc2` |
| [research/agent01/snapmaker-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07.md) | `47e28eada88f86cf656c44036a612f8af2c2b4b8` |
| [research/agent01/snapmaker-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08.md) | `47cc139a289e3bfb96a88e177e2961d37e877f90` |
| [research/agent01/snapmaker-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09.md) | `9502c8879a768c50b68e0b2193484b3b792d3e07` |
| [research/agent01/prusa-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01.md) | `ed0d30d002d09a6eb7e94d49d09f9d83794d3805` |
| [research/agent01/prusa-03.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03.md) | `d8ecddc9d400c4f533d2b4ae36112dc746810630` |
| [research/agent01/prusa-04.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04.md) | `23556b9ede5e5e69ebbd481c7c4eb32c4860cc29` |
| [research/agent01/prusa-05.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05.md) | `b69e42a473d7f4ee791c43583b8b77067d4f2f2b` |
| [research/agent01/prusa-06.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06.md) | `bd36589098f780e2bebf50c7a27c4dded72d3281` |
| [research/agent01/prusa-07.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07.md) | `572ea2eed562bbfd07fbbf435e942a9636c4bcb8` |
| [research/agent01/prusa-08.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08.md) | `8cb3d2fdb76f63b3e65fedef3841d1da2fa8d2e1` |
| [research/agent01/prusa-09.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09.md) | `d5e046de0fc93ff4c3fe953e90bd655aa78d7af0` |
| [research/agent01/prusa-10.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10.md) | `e68ff5ba0b5b42438510caa63d4ad2ead2e79d81` |
| [research/agent01/traceability-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01.md) | `961d444fd11ef09c36c08d3116b2c95d2374ba8f` |
| [research/agent01/moonraker-contract-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01.md) | `72fe68e4a0adba37d252c574b0b3058cd86b8bf2` |
| [research/agent01/provider-metadata-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01.md) | `4be9360f87996cc0c77c8644b59eb61a1e74d1ea` |
| [research/agent01/blocker-triage-01.md](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/blocker-triage-01.md) | `9339c62ac5e1e7feef12224c01e179d0cd2c3844` |

### 10.2 84 makine-okunabilir kanıt / sonuç kaydı

| Kanıt | Git blob |
|---|---|
| [research/agent01/blocker-triage-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/blocker-triage-01-evidence.json) | `577ace00a13f02b0da43d859dbac1f1d28ae2c1c` |
| [research/agent01/ci-04.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/ci-04.json) | `34849dac0d076e2289b6e5dd8f8b0cb97526395d` |
| [research/agent01/klipper-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-ci.json) | `14baf677ba223d98e9f221d362ef3c1d69f90bbb` |
| [research/agent01/klipper-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-evidence.json) | `069962f079c447dd1f44578eb7728195b39f4559` |
| [research/agent01/klipper-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-01-tests.json) | `0f1ad8e04150c8106d12c0f55c619db34692ab40` |
| [research/agent01/klipper-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-ci.json) | `6c955314d7c86d56991d5509a40924b697ae14c8` |
| [research/agent01/klipper-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-evidence.json) | `8d6f917762712fe917e5149b6bf2dc2ef30b4b31` |
| [research/agent01/klipper-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-02-tests.json) | `9497cb8b5fa4300653aee89d9496b1b9fe7cbc06` |
| [research/agent01/klipper-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-ci.json) | `792bf2397da997d60c1bcfec8672a45342f02277` |
| [research/agent01/klipper-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-evidence.json) | `c4d8839c33388cf9c9a6b3b148fe9133d7170a44` |
| [research/agent01/klipper-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-03-tests.json) | `195dbc3d14ba18bd05f1829dc2333ed92fbc4989` |
| [research/agent01/klipper-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-ci.json) | `0ce9caa664d7ad77f38a1a48910d23ca9e272abc` |
| [research/agent01/klipper-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-evidence.json) | `981effa1f6b29c87b1c5dc72acda0acb7d09577e` |
| [research/agent01/klipper-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/klipper-04-tests.json) | `1cf63f37e9422795cff61fb44e68f1377da11d4b` |
| [research/agent01/moonraker-contract-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/moonraker-contract-01-evidence.json) | `8de298cde197f3bae60059698ec567583f367584` |
| [research/agent01/provider-metadata-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/provider-metadata-01-evidence.json) | `96a8d1ed59464df7ef0499660e5042314999dd14` |
| [research/agent01/prusa-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-ci.json) | `5fd76306a46a3293aee36c5adb9ec03b410fa173` |
| [research/agent01/prusa-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-evidence.json) | `f7272a831e29ebd65e30c64fbe15b3756de26801` |
| [research/agent01/prusa-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-01-tests.json) | `d3245596501350764a047d2875cb4deb734f1165` |
| [research/agent01/prusa-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-ci.json) | `6f22c6faf53c67099b0bb55fa185b851d5c9226e` |
| [research/agent01/prusa-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-evidence.json) | `0ccd507a904a4e3c757d7ddd5976680d6868fa95` |
| [research/agent01/prusa-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-03-tests.json) | `195aa17e0d7e121db029f162750d4a10ca314b0c` |
| [research/agent01/prusa-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-ci.json) | `1babcceda73b30a55d7f937b93360fca2687eb89` |
| [research/agent01/prusa-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-evidence.json) | `37e4e1868e282592704209403c29adccf73dcd8c` |
| [research/agent01/prusa-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-04-tests.json) | `643f144c7268c5ff75f1fd17dfb9383cc603d9d0` |
| [research/agent01/prusa-05-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-ci.json) | `a0fd193d3555cbb4ecd5b22b0a1849eb8e486b45` |
| [research/agent01/prusa-05-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-evidence.json) | `38c5eed930edbabf23a2575c6cf36ae76aec15ac` |
| [research/agent01/prusa-05-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-05-tests.json) | `e740ba7c992addab91a3b434b9617f9d1f848a3c` |
| [research/agent01/prusa-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-ci.json) | `41c954ca7e34f088309c44d884f8a85142266f09` |
| [research/agent01/prusa-06-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-evidence.json) | `aa415fe9f68b70be53d1bfb608bd83a8696fa5ce` |
| [research/agent01/prusa-06-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-06-tests.json) | `4de22007dab61b9faa922e59837ebf221d5bd636` |
| [research/agent01/prusa-07-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-07-evidence.json) | `caf24d0b8f5353a9af6306e7df103ae75ddedd70` |
| [research/agent01/prusa-08-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-08-evidence.json) | `9db6222ff969ebbfccc109329e3a962a36c8d7c1` |
| [research/agent01/prusa-09-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-09-evidence.json) | `45ab924152cfa74cc76e0804c53568322ab7a0af` |
| [research/agent01/prusa-10-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/prusa-10-evidence.json) | `c34137cbfe605978ca6a80745201a514a874ec15` |
| [research/agent01/snapmaker-01-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-ci.json) | `27ea875a1139ad3866f6779bd0da62567f7053aa` |
| [research/agent01/snapmaker-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-evidence.json) | `a3fbd7292dcec68ef15d7230947dabedbd149320` |
| [research/agent01/snapmaker-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-01-tests.json) | `2a014181015e488501e6a8cd9d62d368cf65d3e4` |
| [research/agent01/snapmaker-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-ci.json) | `67dde3a6334672e14dde9572c1fbe7f4c3a653c1` |
| [research/agent01/snapmaker-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-evidence.json) | `dd3f383afd852fd5947e5627ac1464f04fd0bac7` |
| [research/agent01/snapmaker-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-02-tests.json) | `81e33a0cd309a37b51fcb9df643d78ec486b88d9` |
| [research/agent01/snapmaker-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-ci.json) | `a9ed115d6874dbeff334b5c03fa3e83555edb0bf` |
| [research/agent01/snapmaker-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-evidence.json) | `ec5795bc198925ef6c878c45cc8aa68a3c9bb0ae` |
| [research/agent01/snapmaker-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-03-tests.json) | `e16d529f7756aca733e04b804d2a4e801890f248` |
| [research/agent01/snapmaker-04-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-ci.json) | `8c58706bcb8e72307e1ab5a2306798b30e7de830` |
| [research/agent01/snapmaker-04-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-evidence.json) | `a0acde10dc504227163809272569f6cfa784cc1e` |
| [research/agent01/snapmaker-04-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-04-tests.json) | `9ef2da8f17b08adc0ac2d2ab802168d3f9bcb3b8` |
| [research/agent01/snapmaker-05-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-ci.json) | `e9fd24ace099ff8476c3fbe3c2eea5a6e112fd96` |
| [research/agent01/snapmaker-05-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-evidence.json) | `0f7e8c2b709d0ee88336148540fc1d485f0ca85f` |
| [research/agent01/snapmaker-05-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-05-tests.json) | `a2ab41c8ccd479525169dd9bdd4852add0fb60cd` |
| [research/agent01/snapmaker-06-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-ci.json) | `f385d57be6ec62c7afe8069698a81fdfa8ab5079` |
| [research/agent01/snapmaker-06-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-evidence.json) | `12fdf0a3ff1c60f65762b87107e40bf9f6500a4e` |
| [research/agent01/snapmaker-06-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-06-tests.json) | `1cb66f879b11c72b87a0dfc94e49d38c5bb87df0` |
| [research/agent01/snapmaker-07-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-ci.json) | `c50e053e60215556780119461299d02f6120cc61` |
| [research/agent01/snapmaker-07-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-evidence.json) | `e153da0c4e8255554fb425844f4f1d88b6dff9d7` |
| [research/agent01/snapmaker-07-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-07-tests.json) | `3c647a2aee0402283f8a30e1d762398619796991` |
| [research/agent01/snapmaker-08-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-ci.json) | `1c9df70428e69c243d72de9c5fb5d9bd31e3bdbc` |
| [research/agent01/snapmaker-08-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-evidence.json) | `5054b724fe7997495a1116459f5ec37a6085968a` |
| [research/agent01/snapmaker-08-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-08-tests.json) | `c9030bab040cc945499ca42c336973921c0b0ab8` |
| [research/agent01/snapmaker-09-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-ci.json) | `e312967455ff0ef88155f63736d122098ee75c74` |
| [research/agent01/snapmaker-09-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-evidence.json) | `2cf9ce401fb3da94cd44453d19f166099c29b9cf` |
| [research/agent01/snapmaker-09-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/snapmaker-09-tests.json) | `2671d67b1c22a0dcaa8a20887cd59d4424706ab0` |
| [research/agent01/traceability-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/agent01/traceability-01-evidence.json) | `34988fe54338c590281e2457b25c2dda05f9cfa4` |
| [research/auxiliary-final-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final-evidence.json) | `85cf8ad5e3e5b6bb21f3a8a93523e4a9196a7e84` |
| [research/auxiliary-final-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/auxiliary-final-tests.json) | `0ac3fd8d5366c909ec2637ade92d1c75e733d368` |
| [research/bambulab-01-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01-evidence.json) | `8d3d0338827a8d2697dc4635a125666528ea3753` |
| [research/bambulab-01-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-01-tests.json) | `4700818a4d4e94ae5b83e8ceabc9eecc34b41b48` |
| [research/bambulab-02-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-ci.json) | `0c82cc814e5e678a0463d332987202841cd81801` |
| [research/bambulab-02-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-evidence.json) | `6d4e7554473e4451ee0a3d5714b33aae48365d18` |
| [research/bambulab-02-field-reports.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-field-reports.json) | `6969d85b54f5b26c8ba44d9df1158f8dfdfd670b` |
| [research/bambulab-02-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-02-tests.json) | `5210bee1a749cebc2cdd607e0111a80367bc4c6f` |
| [research/bambulab-03-ci.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-ci.json) | `80f5bfcf16b479feff199d43c3d57801d616f170` |
| [research/bambulab-03-evidence.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-evidence.json) | `f504c410a08f0aeaca057063edfa7da672ad2ca5` |
| [research/bambulab-03-tests.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bambulab-03-tests.json) | `62e307906a71951bfc25e8a6f7da04281d762ef5` |
| [research/bigtreetech-catalog.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/bigtreetech-catalog.json) | `ecc56df974c9370fa9593b4b786a85f43687d4fd` |
| [research/expansion-01-c3-comparison.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-c3-comparison.json) | `13ce1e3e13032a71a40972452ca2bb99ccb53c3b` |
| [research/expansion-01-images.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-images.json) | `a0bf26e481071f3b0c066ed13ed2b6b978ca12c0` |
| [research/expansion-01-screening.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-01-screening.json) | `f0227e5d0bb011c51cda094c9c5159ef2ec3a693` |
| [research/expansion-02-code-overlap.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-code-overlap.json) | `d1f7f3f82b3523082f7b03c0cefc6b927bf32cbf` |
| [research/expansion-02-issues.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-issues.json) | `3ebb58275d6e8454342e1b276ed7cad690793459` |
| [research/expansion-02-recovery.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/expansion-02-recovery.json) | `b310d3c7c007b2cfa34de10be616b4ed6717766a` |
| [research/fixtures/moonraker-response-lengths.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/fixtures/moonraker-response-lengths.json) | `c41ae221da228fbdd703ccaddbd61ca4dd191787` |
| [research/related-integrity/manifest.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-integrity/manifest.json) | `49bdfa998ae33060db1c902b6a97fe65afef6202` |
| [research/related-products.json](https://github.com/decopa-eng/THERMION/blob/84f76e57816c180acc6a550666f0fc413a89d5f7/research/related-products.json) | `afe9a160240a96a4f931f357faa3a818e5c3e662` |

### 10.3 Araştırma deneyleri ve CI

[Bağımsız host prototipi](telemetry_projection.cpp), [host oracle](test_projection.py), [sentetik CI workflow](../../.github/workflows/research-models.yml), [host deney workflow](../../.github/workflows/agent01-parser-research.yml), [geçmiş devir kayıtları](HANDOFF.md). Önceki özgün modeller ve test dosyaları değiştirilmemiştir. Kaynak sayısı, test sayısı ve başarım ölçüleri birbirine karıştırılmamıştır.

**Sonuç:** AJAN 01'in hedefli kaynak keşfi, tekrar eden araştırma bulguları ve teknik kanıtları bu tek dosyada konu bazında birleşmiştir. Uygulama ve gerçek cihaz doğrulama aşamaları ayrı ve açıktır.
