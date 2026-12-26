# PSP Health Check

PSP'nin donanımını kontrol eden küçük bir homebrew programı. Çekmeceden çıkan eski bir PSP için ya da ikinci el alırken işe yarar. Dil (İngilizce / Türkçe) ilk ekranda seçilir. [English](README.md)

## Neleri kontrol eder

| Test | Ne yapar |
|---|---|
| **Pil** | Doluluk, voltaj, sıcaklık, yeni pile göre bildirilen kapasite, zamana göre voltaj grafiği; şarj aleti takılınca şarj olup olmadığı |
| **İşlemci ve bellek** | 333 MHz'de 1 dakika tam sayı, FPU ve VFPU hesabı; ardından boş ana bellekte ve görüntü belleğinin kullanılmayan kısmında 4 desen |
| **Hafıza kartı** | 32 MB'lık kendi dosyasını yazar, iki kez okuyup karşılaştırır, siler; hızları gösterir |
| **Kartın tam kapasitesi** | İsteğe bağlı, hafıza kartı sayfasında: boş alanı doldurur, geri okur, siler. Söylediğinden küçük olan sahte kartları bulur |
| **UMD sürücüsü** | Diske yayılmış 48 yeri iki kez okuyup karşılaştırır, hataları ve hızı gösterir. Diskten hiçbir şey kaydetmez |
| **Wi-Fi** | Çevredeki 2,4 GHz ağları sayar, en güçlüsünün sinyalini gösterir |
| **Mikrofon** | 3 saniye kaydeder ve geri çalar |
| **Tuşlar ve analog** | Bütün tuşlar, analogun boştaki kayması ve ulaştığı uçlar |
| **Ekran** | Ölü piksel, çizgi ve leke aramak için 6 düz renk ve bir renk geçişi |
| **Ses** | Solda, sağda ya da ikisinde düz bir ses; kulaklık girişinin fişi algılayıp algılamadığı |

**Durum raporu** (△) her sonucu aynı modelin sağlam değeriyle yan yana gösterir ve sorun varsa ne yapılacağını söyler. Model otomatik okunur, okunamazsa program sorar. Referansların kaynakları: [docs/REFERENCES.md](docs/REFERENCES.md).

## Gizlilik

Hiçbir veri toplanmaz ya da gönderilmez. Wi-Fi testi yalnızca çevreyi dinler: hiçbir ağa bağlanmaz, ağ adı ya da adres okumaz. Mikrofon kaydı bellekte kalır ve sayfa kapanınca silinir. Program kullanıcı adı, hesap ya da seri numarası okumaz. Ölçümler yalnızca programın klasöründeki `health.txt` dosyasına yazılır ve hafıza kartında kalır, istediğin zaman silebilirsin.

## Kurulum

Homebrew çalıştırabilen bir PSP gerekir. `EBOOT.PBP` dosyasını karta `PSP/GAME/PSPHealthCheck/EBOOT.PBP` olacak şekilde kopyala ve Oyun menüsünden başlat.

## Bilmen gerekenler

- **Tam kapasite testinden önce kartını PC'ye yedekle.** Sahte bir kart gerçek boyutundan fazlası yazılınca veri kaybeder; bu, oyunlarını ve kayıtlarını da bozabilir. Test saatler sürebilir, şarj aletini tak. PSP ortada kapanırsa programı yeniden aç, kalan dosyaları siler.
- **Kapasite, pilin kendi bildirdiği değerdir**, ölçüm değildir. Gerçek durum için pil sayfasını şarj aleti takılı değilken 1 saat açık bırak.
- Bellek testi programlara ayrılan boş belleği, normal kart testi ise yalnızca bir örneği kapsar.
- "Hata yok" bu denemede hata bulunmadığı anlamına gelir, garanti değildir.
- Hafıza kartı testi sürerken kartı çıkarma.
- PSP-3000 (6.61) üzerinde UMD ve tam kapasite dışındaki bütün testler denendi. Bu ikisi şimdiye kadar yalnızca PPSSPP'de çalıştırıldı.

Lisans: [MIT](LICENSE). Sony ile bir bağlantısı yoktur.

## Katkıda bulunanlar

- [Gokhawk](https://github.com/Gokhawk): fikir, tasarım kararları ve gerçek PSP'deki testler
- [Claude](https://claude.com/claude-code) (Anthropic): kod, çizimler ve belgeler

Bu proje **yapay zekâ desteğiyle** geliştirildi: kod, Claude Code ile yazıldı.
