/* Background pages: why a test looks the way it does and how to treat the part. Sources: docs/REFERENCES.md */
#include <string.h>
#include "app.h"

typedef struct { const char *head[2], *text[2]; } Topic; /* English, Turkish */
enum { SCREENS = 2, TOPICS = 2 };

static const Topic info[TESTS][SCREENS][TOPICS] = {
    [TEST_BATTERY] = {
        {{{"Why the percentage can be wrong", "Yüzde neden yanılabilir?"},
          {"The battery estimates its charge by counting the current that flows in and out. Small errors add up, above all after many partial charges. "
           "When the percentage and the voltage disagree, trust the voltage. A gauge that reads too high lets the PSP go off without a warning: save often.",
           "Pil, doluluğunu giren ve çıkan akımı sayarak tahmin eder. Küçük hatalar, özellikle çok sayıda yarım şarjdan sonra birikir. "
           "Yüzde ile voltaj uyuşmuyorsa voltaja güven. Gösterge fazla sayıyorsa PSP uyarmadan kapanabilir: sık kaydet."}},
         {{"Setting the gauge right", "Göstergeyi düzeltmek"},
          {"Save, let the PSP run until it goes to sleep by itself, then switch it off completely and charge until the orange light goes out. "
           "Do this only when the percentage is wrong: an empty battery wears faster. Still wrong afterwards? The battery is probably worn.",
           "Oyunu kaydet, PSP kendiliğinden uykuya geçene kadar kullan. Sonra tamamen kapat ve turuncu ışık sönene kadar şarj et. "
           "Bunu yalnızca yüzde yanlışsa yap: sıfıra inmek pili yıpratır. Sonra da yanlışsa pil büyük olasılıkla yıpranmıştır."}}},
        {{{"Making it last", "Pilin ömrünü uzatmak"},
          {"Heat and a long time at 100% wear a battery most. A few hours too long on the charger do little harm, weeks do. "
           "Charge at 10 to 30 °C. Not in use for long? Leave it about half full, cool and dry, and take it out of the PSP if your model allows that.",
           "Pili en çok sıcaklık ve uzun süre %100 dolu kalmak yıpratır. Şarjda birkaç saat fazla kalması pek zarar vermez, haftalarca kalması verir. "
           "10–30 °C arasında şarj et. Uzun süre kullanmayacaksan yarı dolu bırak, serin ve kuru yerde sakla; modelinde çıkabiliyorsa pili çıkar."}},
         {{"Stop using it when...", "Şu durumda kullanmayı bırak"},
          {"...it is swollen, leaks, or the battery cover no longer closes. Do not charge, press or open it. "
           "Take it to a battery collection point and use one made for your PSP model.",
           "Pil şişmişse, akıyorsa ya da pil kapağı artık kapanmıyorsa. Şarj etme, bastırma, açma. "
           "Atık pil toplama noktasına ver ve PSP modeline uygun bir pil al."}}},
    },
    [TEST_CARD] = {
        {{{"Cards that lie about their size", "Kapasitesi sahte kartlar"},
          {"A counterfeit card reports more space than it has. It works until its real size is full, then new files are damaged and old ones can be lost. The full capacity test finds this. Copy the card to a PC first, the test fills all of its free space.",
           "Sahte kart, olduğundan büyük görünür. Gerçek boyutu dolana kadar çalışır; sonra yeni dosyalar bozulur, eskiler de kaybolabilir. Tam kapasite testi bunu bulur. Önce kartı PC'ye yedekle, çünkü test bütün boş alanı doldurur."}},
         {{"Signs of a failing card", "Bozulan kartın belirtileri"},
          {"Saves that no longer load, files with odd names, games that stop at the same place. Stop writing to the card and copy it to a PC. Every new write can destroy more.",
           "Açılmayan kayıtlar, garip adlı dosyalar, hep aynı yerde duran oyunlar. Karta yazmayı bırak ve içindekileri PC'ye kopyala. Her yeni yazma daha fazlasını bozabilir."}}},
        {{{"Keeping your saves", "Kayıtlarını korumak"},
          {"Copy the folder PSP/SAVEDATA to a PC from time to time. It is small and holds the saves of all games. Never pull the card out while the orange card light flashes.",
           "PSP/SAVEDATA klasörünü ara sıra PC'ye kopyala. Küçüktür ve oyunların kayıtlarını içerir. Turuncu kart ışığı yanıp sönerken kartı asla çıkarma."}},
         {{"Card not found?", "Kart görünmüyor mu?"},
          {"Take it out and put it in again. With a microSD adapter, reseat the small card too and try another adapter: the card itself may be fine. Wipe the contacts with a soft dry cloth.",
           "Kartı çıkarıp yeniden tak. microSD adaptörü kullanıyorsan küçük kartı da çıkarıp tak ve başka adaptör dene; kart sağlam olabilir. Temas yerlerini yumuşak, kuru bir bezle sil."}}}},
    [TEST_CONTROLS] = {
        {{{"Why the stick drifts", "Analog neden kayar?"},
          {"Wear and dirt move the resting point away from the centre. Many games ignore a small offset (a dead zone), others do not: then the character walks by itself.",
           "Yıpranma ve kir, analogun durma noktasını ortadan kaydırır. Birçok oyun küçük kaymayı yok sayar (ölü bölge), bazıları saymaz: karakter kendi kendine yürür."}},
         {{"Try this first", "Önce bunu dene"},
          {"Open Settings, System Settings, System Information and turn the stick in full circles there. Sony gives this as the way to adjust its range. Then run this test again.",
           "PSP menüsünde Settings, System Settings, System Information ekranını aç ve analogu tam daireler çizerek çevir. Sony, hareket aralığını ayarlamak için bunu öneriyor. Sonra testi tekrarla."}}},
        {{{"If it keeps drifting", "Kayma sürüyorsa"},
          {"Never pull the stick out from the front, that breaks it. Inside, a small rubber piece connects it to the board; cleaning that has helped some owners. Otherwise the stick can be replaced.",
           "Analogu önden çekip çıkarma, kırılır. İçeride onu karta bağlayan küçük bir lastik parça vardır; bunu temizlemek bazı kullanıcılarda işe yaramış. Olmazsa analog değiştirilebilir."}},
         {{"Buttons that miss presses", "Basınca algılamayan tuşlar"},
          {"The likely cause is dirt under the button or a worn rubber pad. Wipe around it with a soft dry cloth and never pour liquid in. A new pad is a small part, but the PSP must be opened.",
           "Olası neden, tuşun altındaki kir ya da yıpranmış lastiktir. Çevresini yumuşak, kuru bezle sil, içine sıvı dökme. Yeni lastik küçük bir parçadır ama PSP'nin açılması gerekir."}}}},
    [TEST_SCREEN] = {
        {{{"Dead or stuck?", "Ölü mü, takılı mı?"},
          {"A dead pixel stays black, a stuck one always shines in one colour. A stuck pixel sometimes recovers, a dead one does not. Sony calls a very small number of both normal: they are no sign of a fault.",
           "Ölü piksel hep siyah kalır, takılı piksel hep aynı renkte yanar. Takılı piksel bazen düzelir, ölü piksel düzelmez. Sony, çok az sayıda olmalarını normal sayıyor: arıza belirtisi değildir."}},
         {{"Lines on a PSP-3000", "PSP-3000'deki çizgiler"},
          {"Faint horizontal lines during movement belong to this screen. Sony confirmed it in 2008: no update removes them. A single sharp line that never goes away is a fault.",
           "Hareket sırasında görülen silik yatay çizgiler bu ekranın özelliğidir. Sony 2008'de doğruladı: güncellemeyle geçmez. Hiç kaybolmayan tek ve keskin bir çizgi ise arızadır."}}},
        {{{"Looking after it", "Ekranı korumak"},
          {"The screen is glass: do not press on it or carry the PSP loose in a full bag. Keep it out of direct sun. Wipe it with a soft cloth, without solvents.",
           "Ekran camdır: üstüne bastırma, PSP'yi dolu çantada korumasız taşıma. Doğrudan güneşte bırakma. Yumuşak bezle sil, çözücü kullanma."}},
         {{"When to replace it", "Ne zaman değişmeli?"},
          {"A crack, a growing dark stain or lines after a fall do not heal. Flicker that changes when you press lightly on the case may come from a loose cable instead.",
           "Çatlak, büyüyen koyu leke ya da düşmeden sonra çıkan çizgiler düzelmez. Kasaya hafifçe basınca değişen titremenin olası nedeni ise gevşek bir kablodur."}}}},
    [TEST_UMD] = {
        {{{"Disc or lens?", "Disk mi, mercek mi?"},
          {"Try a second and a third disc. Errors on one disc only: that disc is dirty or scratched. Errors on all of them: the lens is dirty or the laser is worn.",
           "İkinci ve üçüncü bir disk dene. Hata yalnızca bir diskteyse o disk kirli ya da çiziktir. Hepsinde varsa mercek kirli ya da lazer yıpranmıştır."}},
         {{"Cleaning", "Temizlik"},
          {"Wipe the shiny side of the disc gently with a soft dry cloth, no chemicals. Sony warns against touching the lens in the drive. Blow dust off it without contact; more than that is a repair at your own risk.",
           "Diskin parlak yüzünü yumuşak, kuru bezle hafifçe sil, kimyasal kullanma. Sony, sürücüdeki merceğe dokunulmaması konusunda uyarır. Tozu değmeden üfleyerek al; ötesi, riski sana ait bir onarımdır."}}},
        {{{"No disc found at all?", "Disk hiç görünmüyor mu?"},
          {"Custom firmware can switch the UMD drive off to save power. Look for this in its settings first. Then check that the lid closes fully.",
           "Özel yazılımlar (CFW) pil için UMD sürücüsünü kapatabilir. Önce onun ayarlarına bak. Sonra kapağın tam kapandığını kontrol et."}},
         {{"From the cold into a warm room", "Soğuktan sıcak odaya"},
          {"Moisture can settle on the lens and the disc, and nothing is read. Take the disc out, switch the PSP off and wait until it has dried.",
           "Mercekte ve diskte buğu oluşabilir, o zaman hiçbir şey okunmaz. Diski çıkar, PSP'yi kapat ve kuruyana kadar bekle."}}}},
    [TEST_WIFI] = {
        {{{"Seen, but no connection?", "Ağ görünüyor ama bağlanmıyor mu?"},
          {"The PSP is from 2004: it knows only 2.4 GHz (802.11b) and encryption up to WPA. Networks with WPA2 or WPA3 only refuse it. That is not a fault of your PSP.",
           "PSP 2004'ten kalma: yalnızca 2,4 GHz (802.11b) ve en fazla WPA şifrelemesini bilir. Yalnızca WPA2 ya da WPA3 kullanan ağlara bağlanamaz. Bu, PSP'nin arızası değildir."}},
         {{"What can help", "Ne yardımcı olabilir?"},
          {"Some routers offer a mixed WPA/WPA2 mode and 802.11b support. WPA is weak: use a separate guest network for it, not your main one, and switch it off afterwards.",
           "Bazı modemlerde karma WPA/WPA2 modu ve 802.11b desteği vardır. WPA zayıftır: ana ağında değil, ayrı bir misafir ağında kullan ve işin bitince kapat."}}},
        {{{"No network at all?", "Hiç ağ yok mu?"},
          {"Check the WLAN switch of the PSP and that the router sends on 2.4 GHz, not only on 5 GHz. Go into the same room. If a phone sees the 2.4 GHz network there and the PSP does not, its antenna or Wi-Fi board may be at fault.",
           "PSP'nin WLAN anahtarına ve modemin yalnızca 5 GHz değil, 2,4 GHz yayın da yaptığına bak. Aynı odaya geç. Telefon oradaki 2,4 GHz ağı görüyor, PSP görmüyorsa anten ya da Wi-Fi kartı arızalı olabilir."}},
         {{"Saves battery", "Pil tasarrufu"},
          {"Turn the WLAN switch off when you do not play over Wi-Fi.",
           "Wi-Fi ile oynamıyorsan WLAN anahtarını kapat."}}}},
    [TEST_MIC] = {
        {{{"Which PSP has one?", "Hangi PSP'de mikrofon var?"},
          {"The PSP-3000 and the PSP Go have a built-in microphone. On the PSP-2000 a headset with a microphone is needed.",
           "PSP-3000 ve PSP Go'da yerleşik mikrofon vardır. PSP-2000'de mikrofonlu kulaklık gerekir."}},
         {{"Nothing recorded?", "Ses kaydedilmiyor mu?"},
          {"With a headset plugged in, the PSP listens to the headset and not to its own microphone. Unplug it and repeat. Then look whether dust or a case covers the small hole. Do not push a needle into it.",
           "Mikrofonlu kulaklık takılıyken PSP kendi mikrofonunu değil, kulaklığınkini dinler. Çıkarıp tekrarla. Sonra küçük deliği toz ya da kılıf kapatıyor mu diye bak. Deliğe iğne sokma."}}}},
    [TEST_SOUND] = {
        {{{"No sound?", "Ses yok mu?"},
          {"Turn the volume up and press the sound button (the note) on the front: it can mute the PSP. If the sound is only too quiet, look for AVLS in Sound Settings. It limits the highest volume.",
           "Sesi aç ve öndeki ses (nota) tuşuna bas: PSP'yi sessize alabilir. Ses yalnızca kısıksa Sound Settings menüsünde AVLS'ye bak. En yüksek sesi sınırlar."}},
         {{"Only the speakers are silent?", "Yalnızca hoparlör mü susuyor?"},
          {"The speakers are off while headphones are plugged in. A dirty or worn socket can keep the PSP in that state. Plug headphones in and out a few times and blow the dust out of the socket.",
           "Kulaklık takılıyken hoparlörler susar. Kirli ya da yıpranmış giriş, PSP'yi bu durumda bırakabilir. Kulaklığı birkaç kez takıp çıkar ve girişteki tozu üfle."}}},
        {{{"Crackling", "Cızırtı"},
          {"Compare speakers and headphones. Only the speakers crackle: a speaker is probably worn or dirty. Only the headphones: try another pair. If it changes when you move the plug, the socket may be worn or its solder joints cracked.",
           "Hoparlörle kulaklığı karşılaştır. Yalnızca hoparlör cızırdıyorsa hoparlör büyük olasılıkla yıpranmış ya da kirlidir. Yalnızca kulaklıktaysa başka kulaklık dene. Fişi oynatınca değişiyorsa giriş yıpranmış ya da lehimi çatlamış olabilir."}}}},
};

int has_info(int test) { return info[test][0][0].head[0] != NULL; }

/* The text broken into lines at its spaces; returns the y below it. */
static int paragraph(int x, int y, int w, const char *s)
{
    char line[200];
    while (*s) {
        int n = 0, fit = 0;
        for (;;) { /* one more word as long as it fits */
            int m = n;
            while (s[m] == ' ')
                m++;
            while (s[m] && s[m] != ' ')
                m++;
            if (m == n || m >= (int)sizeof line)
                break;
            memcpy(line, s, m);
            line[m] = 0;
            if (fit && gfx_width(F_BODY, line) > w)
                break;
            n = fit = m;
        }
        if (!fit)
            break;
        line[fit] = 0;
        gfx_text(F_BODY, x, y, C_TEXT, "%s", line);
        y += 16;
        s += fit;
        while (*s == ' ')
            s++;
    }
    return y;
}

void page_info(int test)
{
    int k = 0, screens = 0;
    char title[80];
    while (screens < SCREENS && info[test][screens][0].head[0])
        screens++;
    while (!quit && screens) {
        unsigned p = pressed();
        if (p & PSP_CTRL_CIRCLE)
            break;
        if (p & (PSP_CTRL_CROSS | PSP_CTRL_RIGHT))
            k = (k + 1) % screens;
        if (p & PSP_CTRL_LEFT)
            k = (k + screens - 1) % screens;
        if (test == TEST_BATTERY)
            battery_csv("light", 0); /* the measurement of the battery page goes on */
        snprintf(title, sizeof title, T("%s: good to know", "%s: bilgi"), test_name(test));
        header(title);
        if (screens > 1)
            gfx_text(F_BODY, 250, 8, C_DIM, T("page %d of %d", "sayfa %d / %d"), k + 1, screens);
        gfx_panel(12, 38, 456, 200, 8, C_PANEL, C_LINE);
        int y = 45;
        for (int i = 0; i < TOPICS && info[test][k][i].head[0]; i++) {
            const Topic *t = &info[test][k][i];
            gfx_text(F_BOLD, 24, y, C_ACCENT, "%s", t->head[turkish]);
            y = paragraph(24, y + 18, 432, t->text[turkish]) + 8;
        }
#ifdef AUTO
        if (y - 8 > 236)
            note("info: test %d screen %d is too long, ends at %d", test, k, y - 8);
#endif
        int x = hint(12, B_CIRCLE, T("Back", "Geri"));
        if (screens > 1)
            hint(x, B_CROSS, k + 1 < screens ? T("Next page", "Sonraki sayfa") : T("First page", "İlk sayfa"));
        show();
    }
}
