# THERMION USB Flasher — Türkçe Kullanım

## Başlatma
1. ZIP dosyasını açın.
2. THERMION_USB_Flasher.exe dosyasını çalıştırın. Python veya Tkinter kurulumu gerekmez.
3. Kartı USB ile bağlayın; COM portu otomatik listelenir.
4. Kart hedefini (ESP32-C3 varsayılan) ve baud hızını seçin.
5. Önce DETECT DEVICE ile bağlantıyı kontrol edin.

## Firmware yazma
1. ADD BIN ile bir veya birden fazla .bin dosyası ekleyin.
2. Her dosyanın FLASH ADDRESS hücresine yalnızca ilgili firmware'in gerçek partition tablosu veya üretici flash manifestinde bulunan adresi girin. Alan varsayılan olarak boştur.
3. Dosya listesi ve adresleri kontrol edin.
4. FLASH FIRMWARE düğmesine basın ve onay penceresini inceleyin.
5. İşlem bitene kadar USB kablosunu çıkarmayın.

## Adresler hakkında önemli uyarı
ESP-IDF projelerinde sık görülen örnekler:
- Bootloader: 0x0
- Partition table: 0x8000
- OTA data: 0xD000
- App slot: 0x10000

Bunlar evrensel sabitler değildir. Kullandığınız firmware'in partition-table.bin / CSV dosyasındaki gerçek offset'leri esas alın. Birleşik (merged) imajı 0x0 adresine yazın; birleşik imajla bootloader/partition/app dosyalarını aynı anda tekrar yazmayın.

## Koruma davranışı
- Program tüm flash'ı silmez.
- Yalnızca seçtiğiniz adres aralıkları için gereken sektörler yazma öncesi silinebilir.
- Adres hizası, dosya varlığı, boyut ve sektör çakışmaları yazma başlamadan kontrol edilir.
- Yanlış adres kartın açılmamasına veya verilerin üzerine yazılmasına neden olabilir.

## Sorun giderme
- COM port görünmüyorsa USB veri kablosu kullanın; Windows Aygıt Yöneticisi'nden CH340/CP210x sürücüsünü ve COM portunu kontrol edin.
- Bağlantı kurulamıyorsa kart üzerindeki BOOT tuşuna basılı tutup RESET'e basın; esptool bağlantı kurmaya çalışırken BOOT'u bırakın.
- Yüksek baud hızında hata olursa 230400 veya 115200 deneyin.
- Başka seri terminal/IDE aynı COM portunu kullanmamalıdır.

## Test sınırı
Windows x64 derlemesi ve paket içi yazılım self-test'i GitHub Windows runner üzerinde çalıştırılır. Fiziksel kartla USB/COM yazma testi ayrı olarak yapılmalıdır.
