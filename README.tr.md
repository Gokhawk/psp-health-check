# PSP Health Check

PSP'nin donanımını kontrol eden küçük bir homebrew programı. Çekmeceden çıkan eski bir PSP için ya da ikinci el alırken işe yarar. Dil (İngilizce / Türkçe) ilk ekranda seçilir. [English](README.md)

**[Son sürümü indir](https://github.com/Gokhawk/psp-health-check/releases/latest)**: "Assets" altındaki zip'i indir, içindeki `PSP` klasörünü hafıza kartının ana dizinine kopyala.

PSP-3000'den gerçek ekranlar (L + R + SELECT ile alındı), aynı denemenin metin raporu: [docs/sample-health.txt](docs/sample-health.txt). Rapordaki 53 dakikalık oyun yükü daha ağır olan önceki sahneyle, 20 kare/sn hızda çalıştı; yayımlanan sürüm 30 kare/sn çalışır

| | |
|---|---|
| ![Durum raporu](docs/real-report.png) | ![53 dakikalık oyun yükünden sonra pil](docs/real-battery.png) |
| ![Hafıza kartı testi](docs/real-card.png) | ![Oyun yükü](docs/real-load.png) |
| ![Bozulan bir kartın tam kapasite testi](docs/real-fault.png) | Eski bir 4 GB Memory Stick: kısa test hata bulmadı, tam kapasite testi 256 KB'lık 366 hatalı blok buldu |

## Neleri kontrol eder

| Test | Ne yapar |
|---|---|
| **Pil** | Doluluk, voltaj, sıcaklık, yeni pile göre bildirilen kapasite, zamana göre voltaj grafiği; şarj aleti takılınca şarj olup olmadığı ve voltajın yüzdeye uyup uymadığı (gösterge %100 derken şarj erken bitmiş, %28 derken de pil bitmek üzere olabilir) ve yüzdenin birden düşüp düşmediği. İsteğe bağlı **oyun yükü** (△): 3D sahne, 333 MHz'de meşgul işlemci ve hafif sesle pilin oyunda ne kadar dayanacağını gösterir; grafik işlemcisini de hep aynı çıkması gereken bir kareyle denetler |
| **İşlemci ve bellek** | 333 MHz'de 1 dakika tam sayı, FPU ve VFPU hesabı; ardından boş ana bellekte ve görüntü belleğinin kullanılmayan kısmında 4 desen |
| **Hafıza kartı** | 32 MB'lık kendi dosyasını yazar, iki kez okuyup karşılaştırır, siler; hızları gösterir. Ardından 4 KB ve 64 KB'lık parçaları rastgele sırayla okur: oyunlardaki gibi küçük bir okumanın kaç ms sürdüğü. Bunlar için henüz referans yok, bu yüzden yorumsuz gösterilir |
| **Kartın tam kapasitesi** | İsteğe bağlı, hafıza kartı sayfasında: boş alanı doldurur, geri okur, siler. Söylediğinden küçük olan sahte kartları bulur |
| **UMD sürücüsü** | Diske yayılmış 48 yeri iki kez okuyup karşılaştırır, hataları ve hızı gösterir. Diskten hiçbir şey kaydetmez |
| **Wi-Fi** | Çevredeki 2,4 GHz ağları sayar, en güçlüsünün sinyalini gösterir |
| **Mikrofon** | 3 saniye kaydeder ve geri çalar |
| **Tuşlar ve analog** | Bütün tuşlar, analogun boştaki kayması ve ulaştığı uçlar |
| **Ekran** | Ölü piksel, çizgi ve leke aramak için 6 düz renk ve bir renk geçişi |
| **Ses** | Solda, sağda ya da ikisinde düz bir ses; kulaklık girişinin fişi algılayıp algılamadığı |

**Bilgi** (□; menüde seçili bölüm için ve çoğu test sayfasında): işlemci ve bellek dışındaki her bölüm için kısa açıklama. Örneğin pil yüzdesi neden yanılır, sahte kart nasıl davranır, PSP yeni Wi-Fi ağlarına neden bağlanamaz. Durum raporundan da açılır.

**Durum raporu** (△) her sonucu aynı modelin sağlam değeriyle yan yana gösterir ve sorun varsa ne yapılacağını söyler. Model otomatik okunur, okunamazsa program sorar. Referansların kaynakları: [docs/REFERENCES.md](docs/REFERENCES.md).

## Gizlilik

Hiçbir veri toplanmaz ya da gönderilmez. Wi-Fi testi yalnızca çevreyi dinler: hiçbir ağa bağlanmaz, ağ adı ya da adres okumaz. Mikrofon kaydı bellekte kalır ve sayfa kapanınca silinir. Program kullanıcı adı, hesap ya da seri numarası okumaz. Ölçümler yalnızca programın klasöründeki `health.txt` dosyasına, pil sayfası ve oyun yükü sırasında 10 saniyede bir `battery.csv` dosyasına (PC'de grafik için) yazılır; hafıza kartında kalır, istediğin zaman silebilirsin. L + R + SELECT ekranın resmini aynı klasöre kaydeder.

## Kurulum

Homebrew çalıştırabilen bir PSP gerekir. `EBOOT.PBP` dosyasını karta `PSP/GAME/PSPHealthCheck/EBOOT.PBP` olacak şekilde kopyala ve Oyun menüsünden başlat.

## PC'de pil grafiği

`tools/plot_battery.py`, `battery.csv` dosyasını resme çevirir. Ölçüm yazılan her program açılışı için ayrı bir resim çıkar: voltaj, yüzde, kalan mAh, sıcaklık ve oyun yükünün hızı. 10 dakikadan uzun ölçümlerde saatlik tüketimi ve dolu pilin ne kadar dayanacağını da hesaplar. Python 3 ve [Matplotlib](https://matplotlib.org/) gerekir.

    python3 tools/plot_battery.py battery.csv

PNG dosyaları CSV'nin yanına kaydedilir. Dosya adından sonra `--show` yazarsan pencerede açar. [Örnek grafik](docs/plot.png)

## Bilmen gerekenler

- **Tam kapasite testinden önce kartını PC'ye yedekle.** Sahte bir kart gerçek boyutundan fazlası yazılınca veri kaybeder; bu, oyunlarını ve kayıtlarını da bozabilir. Test saatler sürebilir, şarj aletini tak (pille çalışırken en az %20 ve 3,55 V gerekir). PSP ortada kapanırsa programı yeniden aç, kalan dosyaları siler.
- **Kapasite, pilin kendi bildirdiği değerdir**, ölçüm değildir. Gerçek durum için pil sayfasını şarj aleti takılı değilken 1 saat açık bırak ya da oyun yükünü en az 30 dakika çalıştır. Her oyun farklıdır, sonuç bir tahmindir. Oyun yükü 3,50 V'ta kendiliğinden durur: gösterge ne derse desin pil o noktada bitmek üzeredir.
- **Yanlış gösterge düzeltilebilir.** Bir PSP-3000'de yüzde 11 saniyede 10'dan 0'a düşüyordu. Pil bir kez sonuna kadar bitirilip PSP kapalıyken tam doldurulunca düzgün indi: pil sayfası açıkken %20'den 0'a 31 dakikada. Bu, kaybolan kapasiteyi geri getirmez ve sıfıra inmek pili yıpratır; yalnızca yüzde yanlışsa yap.
- Bellek testi programlara ayrılan boş belleği, normal kart testi ise yalnızca bir örneği kapsar.
- "Hata yok" bu denemede hata bulunmadığı anlamına gelir, garanti değildir.
- Hafıza kartı testi sürerken kartı çıkarma.
- PSP-3000 (6.61) üzerinde UMD dışındaki bütün testler denendi; UMD testi şimdiye kadar yalnızca PPSSPP'de çalıştırıldı. Tam kapasite testi gerçekten bozulmakta olan bir kartı buldu.

Copyright (C) 2026 Gokhawk. Lisans: [GNU GPL, sürüm 3 veya sonrası](LICENSE). V1.2.1 ve önceki sürümler MIT lisansıyla yayınlandı. Sony ile bir bağlantısı yoktur.

## Katkıda bulunanlar

- [Gokhawk](https://github.com/Gokhawk): proje yöneticisi: fikir, özellik ve tasarım kararları, pil grafiği betiği, gerçek PSP'de test ve hata bulma, sürümlerin yayımlanması
- [Claude](https://claude.com/claude-code) (Anthropic): PSP programının kodu, grafik betiğindeki düzeltmeler, çizimler ve belgeler

Bu proje **yapay zekâ desteğiyle** geliştirildi: PSP programı Claude Code ile yazıldı.
