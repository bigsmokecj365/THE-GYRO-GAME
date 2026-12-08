# Plazma Kılıç — Droid Arenası

Bir elinde **ESP32-S3 XIAO + MPU6050** kabza (kılıç / silah), diğer elin **kamera ile takip edilir** (kuvvet hareketleri).
Oyun laptop ekranında, tarayıcıda (Three.js) çalışır.

```
plazma-kilic/
├── firmware/sabre_imu/sabre_imu.ino   ← ESP32'ye yüklenecek kod
└── web/index.html                     ← oyun (tek dosya)
```

## 0. En kolay yol: telefonu kumanda yap (ESP gerekmez)

Telefonun kendi jiroskobu kabzanın yerini tutar. Telefonu bir tabanca ya da kılıç kabzası gibi tutarsın: **üst kenarı namlu ya da kılıç ucu**, ekran sana bakar.

1. Oyunu **https** üzerinden aç. En kolayı GitHub Pages: depoda Settings → Pages → *Deploy from a branch* → `main` / `(root)` seç. Oyun `https://kullanıcıadın.github.io/plazma-kilic/web/index.html` adresinde açılır.
2. Bilgisayarda **📱 Telefonu Kumanda Yap** düğmesine bas. Ekranda bir QR kod ve 5 harfli bir kod çıkar.
3. QR'ı telefonun kamerasıyla okut. Açılan sayfada **BAĞLAN**'a bas. iPhone hareket izni sorarsa "İzin Ver" de.
4. Telefonu ekrana doğrult, **MERKEZ**'e bas ve oyna.

| Telefon tuşu | Ne yapar |
|---|---|
| **TETİK** (büyük) | ESP butonuyla aynı. Kılıçta kısa bas = aç/kapat, 1 sn basılı tut = merkezle. Tabancada ateş eder, basılı tutunca seri atış. Çift bas = silah değiştir. |
| **NİŞAN** | Aç/kapat. Görüş yakınlaşır ve **karakter nişanla birlikte döner**. |
| **ŞARJÖR** | Şarjör değiştirir. |
| **SİLAH** | Kılıç → tabanca → yumruk. |
| **MERKEZ** | Telefonun baktığı yönü "ekrana doğru" kabul eder. |

**Karakterin dönmesi:** Tabancayla nişan alırken karakter nişanın yönüne döner. NİŞAN kapalıyken nişan ekranın kenarına yaklaşınca yavaşça döner; NİŞAN açıkken bakış doğrudan nişanı takip eder. Böylece telefonu sağa sola çevirerek etrafına bakabilirsin. Bu özellik ESP kabzayla da çalışır.

Atış yapınca, darbe alınca ya da atış sektirince telefon titrer. Telefon ekranında silah, mermi ve can bilgisi görünür.

**Bağlantı nasıl çalışıyor:** Telefon ile bilgisayar WebRTC üzerinden doğrudan bağlanır; aynı Wi-Fi'deyseniz veri doğrudan aralarında gider. İlk tanışma için PeerJS'in ücretsiz sunucusu kullanılır, bu yüzden internet bağlantısı gerekir. Kendi PeerJS sunucunu kullanmak istersen iki sayfanın adresine de `?peer=sunucu:port` ekle.

Bilgisayardaki oyunu dosyadan (`file://`) açarsan telefon QR adresini açamaz. O durumda telefonda `.../web/kumanda.html` sayfasını https ile aç ve kodu elle yaz.

## 1. Donanım bağlantısı (ESP32 kabza — isteğe bağlı)

| MPU6050 (GY-521) | XIAO ESP32S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | D4 (GPIO5) |
| SCL | D5 (GPIO6) |
| AD0, INT | boş bırak |

**Tetik butonu:** D1 (GPIO2) ile GND arasına bir buton. Direnç gerekmez, dahili pull-up kullanılır. Harici buton takmazsan XIAO'nun üzerindeki küçük **BOOT** tuşu da tetik olarak çalışır. Bu tuşa yalnızca kart açıldıktan sonra bas; USB takılırken basılı tutarsan kart yükleme moduna girer.

* MPU6050'yi kabzanın içine **sıkıca ve kabza ekseninde** sabitle. Sallanırsa yön bozulur.
* Kablolu oynanır: USB-C kablo hem güç hem veri taşır.

## 2. Donanım yazılımını yükleme (Arduino IDE)

1. Boards Manager'dan **esp32 by Espressif** (3.x) paketini kur.
2. Kart olarak **XIAO_ESP32S3** seç, **USB CDC On Boot: Enabled** ayarını yap.
3. `sabre_imu.ino` dosyasını yükle. Açılışta kabzayı **1 saniye sabit tut** (jiroskop kalibrasyonu).
4. Seri monitörde (115200) `Q,...` satırları akıyorsa çalışıyor demektir. **Oyuna bağlanmadan önce seri monitörü kapat.**

## 3. Oyunu çalıştırma

```bash
cd plazma-kilic/web
python3 -m http.server 8000
```
Ardından **Chrome veya Edge** ile `http://localhost:8000` adresini aç. Web Serial ve kamera erişimi localhost gerektirir.
İlk açılışta internet gerekir (Three.js ve MediaPipe kütüphaneleri CDN'den yüklenir).

1. **USB ile Bağlan** → listeden ESP32'nin portunu seç.
2. Kabzayı ekrana doğru tut, butonu **1 sn basılı tut** (veya **R**) → merkezleme. Yön zamanla kayarsa tekrarla.
3. Kılıç ekrandaki elinle aynı yönü göstermiyorsa **Sensörde kabza ekseni** ayarını değiştir (+X, -Y gibi).
   Silahın kabzası aşağı bakmıyorsa **Kabza dönüş düzeltmesi**ni değiştir.
4. **Kamerayı Aç** → sol alttaki önizlemede kuvvet elinin üzerinde "• KUVVET" yazmalı.
   Yazmıyorsa **Kameradaki kuvvet eli** ayarını değiştir.

## 4. Kontroller

**Kabza butonu**

| Hareket | Kılıç modu | Silah modu | Yumruk modu |
|---|---|---|---|
| Kısa bas | Kılıcı aç/kapat | Ateş (basıldığı an) | — |
| Basılı tut | 1 sn: merkezle | Seri atış (2,5 sn: merkezle) | 2,5 sn: merkezle |
| Çift bas | Silaha geç | Yumruğa geç | Kılıca geç |

**Kılıç:** Uzaktaki droidlerin atışlarını kılıçla karşıla, atış onlara geri seker. Yakına gelen ağır (pas renkli) droidleri **hızlı savurarak** kes.
Coposuna kılıçla vurursan saldırıyı savuşturursun.

**Tabanca (Glock tarzı 9 mm):**
- **Nişan:** kabzayı hedefe doğrult. Ekrandaki nişangah merminin nereye gideceğini gösterir, hedefin üstündeyken kırmızı olur. Hafif bir nişan yardımı vardır.
- **İsabet:** mermi anında isabet eder. Ağır droidler 3 atışta düşer, kafadan vuruş tek atışta öldürür. Düşman atışlarını havada vurabilirsin.
- **Şarjör:** 17 mermilik. Boşalınca sürgü açık kalır. Kamera açık değilse şarjör otomatik değişir (yaklaşık 1,7 sn). Klavyede **T** tuşu da otomatik değiştirir.

**Elle şarjör değiştirme (kamera açıkken):**
Kameradaki serbest elin oyunda 3D eldiven olarak görünür ve parmakların eş zamanlı hareket eder. Elinde şarjör varken ya da tabanca boşken tabanca kendiliğinden yukarı kalkar, böylece şarjör yuvası ekranda görünür.

| Hareket | Ne olur |
|---|---|
| Elini tabancanın altına götür, yumruk yap | Şarjörü tabancadan çekersin |
| Elini sol alttaki **ŞARJÖR CEBİ** alanına götür, yumruk yap | Cepten dolu şarjör alırsın (sınırsız) |
| Şarjörlü eli tabancanın yuvasına götür (parlayan halka) | Şarjör takılır, sürgü kendiliğinden kapanır |
| Eli hızla bir droide doğru savurup aç | Şarjörü droide fırlatırsın (kafaya isabet tek vuruşta öldürür) |
| Eli hızla yukarı kaldırıp aç | Şarjörü havaya atarsın; tabancanın üstüne düşerken **havada takılır** (+400) |
| Eli yavaşça aç | Şarjörü yere bırakırsın |
| Yerdeki ya da havadaki bir şarjöre bakıp yumruk yap | Şarjör kuvvetle eline gelir |
- **Gerçekçilik:** sürgü her atışta geri gider ve boş kovanı fırlatır, boş şarjör yere düşer. Hızlı ateş ettikçe isabet dağılır.

**El hareketleri (kuvvet):**

| Hareket | Etki |
|---|---|
| Boşlukta **yumruk yap → eli hızlıca aç** | Kuvvet patlaması: o yöndeki droidleri parçalar, atışları geri çevirir. Yumruğu uzun tutarsan daha güçlü olur. |
| Bir droide doğru **yumruk yap** | Droidi havaya kaldırır (halka ile işaretlenir) |
| Yumruk kapalıyken **eli gezdir** | Tuttuğun droidi diğer droidlere çarpıp onları parçalarsın. Tuttuğun droid atışlara karşı kalkan da olur. |
| Eli kameraya **yaklaştır / uzaklaştır** | Droidi kendine çek / uzağa it |
| Eli savurup **aç** | Droidi fırlatır, savurduğun yöndeki droide yönlenir |
| Yüksekten **bırak** | Droid yere çakılıp dağılır |

Kuvvet çubuğu (mor) zamanla dolar.

**Yumruk ve iki el (kamera açıkken):**
Kamera iki elini birden izler. Kılıç ve silah modunda **boştaki elinle** yumruk ve aparkat atarsın. Butona çift basarak (ya da Q ile) geçtiğin **YUMRUK** modunda kılıç ve silah kalkar; **iki elin de** oyunda eldiven olarak görünür ve ikisi aynı anda kullanılır.

| Hareket | Ne olur | Mod |
|---|---|---|
| Yumruğunu ekrana doğru **hızla it** | **Yumruk.** Önündeki droid (≈4 m) parçalanır ya da geri savrulur. Brute 3 yumrukta düşer. Boşa atarsan kısa bir kuvvet darbesi gider. | Hepsi |
| Yumruğu aşağıdan yukarı **savur** | **Aparkat.** Droidi havaya uçurur. | Hepsi |
| Yumruğu yana hızla **savur** | **Kroşe.** Droidi yana fırlatır. | Yumruk |
| Açık elini ileri **it** | Kuvvetle itme, droidleri geri savurur. | Yumruk |
| **İki açık eli birlikte** ileri it | Çift el itme: büyük kuvvet patlaması. | Yumruk |
| İki elini hızla **çırp** | Alkış şok dalgası: çevredeki bütün droidleri savurur, atışları geri çevirir. | Yumruk |
| **İki yumruğu birlikte** aşağı indir | Yer sarsıntısı: yakındaki droidleri yerden fırlatır, hasar verir. | Yumruk |

**Droidi havada tutup parçalama (YUMRUK modu):** Açık elini bir droide doğrult ve **yavaşça** yumruk yap; droid havaya kalkar ve elini takip eder. Hızlı yumruk ise vuruş sayılır. Aparkatla havaya uçurduğun droidi düşerken de yakalayabilirsin; yumruk modunda aparkat droidi öldürmez, havaya fırlatır. Droid bir elindeyken **diğer elinle** yumrukla: her yumruk bir kolu, bacağı ya da kafayı koparır. Sağdan vurursan önce sağ taraf kopar. Normal droid 2 uzuvdan, brute 4 uzuvdan sonra gelen yumrukta tamamen dağılır (+400 / +700). Tutan elini açarsan droidi fırlatırsın; uzvu kopmuş droid yere düşünce dağılır. Kamera yoksa **G** basılı tutarak fare imlecindeki droidi tutar, **sol tıkla** yumruklarsın.

Yakına gelen atışları yumrukla geri sektirebilirsin. Yumrukla vurmak kuvvet çubuğunu doldurur. Kamera yoksa yumruk modunda **sol tık** sağ yumruğu, **F** sol yumruğu atar (fare imlecine doğru).

**Fare tuşları** (kabzayı havada tutup nişan alırken diğer elinle fareyi kullanabilirsin; kabza yoksa fare hem nişan alır hem ateş eder):

| Tuş | Ne yapar |
|---|---|
| Sol tık | Ateş (basılı tut = seri atış). Yumruk modunda sağ yumruk. |
| Sağ tık (basılı tut) | **Nişan al:** görüş yakınlaşır, tabanca ortaya gelir, gez-arpacık hizalanır. Kabzanın titremesi azalır, mermiler daha az dağılır. |
| Yan tuş — geri (başparmağa yakın olan) | Şarjör değiştir |
| Yan tuş — ileri | Silah değiştir (kılıç → tabanca → yumruk) |

Yan tuşlar oyun sırasında tarayıcının geri/ileri gitmesini tetiklemez.

**Klavye:** Boşluk (kılıç), Q (silah değiştir), F (ateş), T (şarjör), R (merkezle), C (jiroskop kalibrasyonu), P/Esc (duraklat).
Kamera yoksa **E** basılı tutup bırakınca kuvvet patlaması olur. **G** basılı tutarken fare imlecindeki droid tutulur, fareyi savurup bırakınca fırlatılır.

## 5. Düşmanlar, fizik ve hasar

**Droidler**
- **Avcı:** iskelet gövdeli, kambur yürür, kafasını yırtıcı gibi eğer, ani seğirmeler yapar. Bazen durup tıkırdar, sonra hamle eder. Ateş etmeden önce çenesi açılır ve gözleri parlar.
- **Pençeli avcı:** avcıların bir kısmı ateş etmez; üstüne koşar ve pençeyle saldırır (10 hasar). Pençeyi kılıçla karşılarsan sendeler.
- **Brute:** ağır adımlarla yer sarsar, egzozundan duman çıkar, kükrer ve tırtıklı satırla vurur (20 hasar).

**Fizik**
- **Enkaz:** her parçanın kütlesi var. Sekiyor, kayıyor, yuvarlanıyor, birbirine, kasalara ve duvara çarpıyor. Hızlı uçan ağır enkaz droidlere hasar verir, sana çarparsa seni yaralar. Kılıçla vurursan savrulur.
- **Çekirdek kritik:** ölen brute'un (bazen avcının da) reaktörü hızlanan bip sesiyle yanıp söner ve patlar. Parçayı kuvvetle uzağa itersen patlama da onunla gider.
- **Patlamalar:** yakındaki droidleri parçalar, uzaktakileri savurur (yere düşer, sonra kalkarlar) ve zincirleme patlamalar başlatabilir. Sana yakınsa seni yaralar, kulağını çınlatır.
- **Telekinetik ezme:** tuttuğun droid yaklaşık 3 saniyede ezilir ve içe çöker. Ondan önce elini açarsan fırlatırsın.
- **Fırlatma:** fırlatılan droid çarptığı droidi ezer. Duvara ya da yere sert çarparsa parçalanır.

**Hasar geri bildirimi**
- Ekranda darbenin geldiği yön gösterilir ve kamera o yöne sarsılır.
- Canın 35'in altına düşünce renkler solar ve kalp atışı duyulur.

**Ses**
- Tüm sesler WebAudio ile anlık sentezlenir: HRTF 3D konum, hangar yankısı, modal metal çınlaması ve katmanlı patlamalar.
- Kulaklıkla oynarsan droidlerin hangi yönden geldiğini duyarsın.

## 6. Telefon oyunu: Çatı Baskını (`web/telefon.html`)

Ayrı bir oyun. ESP32'ye ya da kameraya gerek yok; yalnızca telefonun kendi jiroskobu ve dokunmatik ekranı kullanılır.

**Oyun:** Gece, yıkık bir şehirde bir çatının ortasındasın. Telefonu bir pencere gibi tutup kendi etrafında 360° dönerek nişan alırsın. Ekranın ortasındaki nişangah, telefonun baktığı yeri gösterir.

**Düşmanlar:**

| Düşman | Davranış |
|---|---|
| Nişancı droid | Korkuluğu tutup çatıya tırmanır, yürüyerek yaklaşır, yan adım atar, kolundaki namludan ateş eder. **Kafa vuruşu 3 kat hasar** verir. |
| Brute (paslı, iri) | Koşarak üstüne gelir ve iki pençesiyle vurur. |
| Avcı dron | Etrafında döner ve ateş eder. Vurulunca kontrolünü kaybeder, dönerek düşer ve patlar. |
| Kamikaze dron | Hızlanan bip sesiyle üstüne dalar. Yakına gelmeden vurmalısın. |
| Ağır taşıyıcı | 4 dalgada bir gelir. Güdümlü füze atar; füzeler havada vurulabilir. |

**Kontroller:**

| Kontrol | Ne yapar |
|---|---|
| Telefonu döndür | Etrafına bakarsın (jiroskop). |
| Ekrana dokun veya basılı tut | Otomatik ateş. |
| **ŞARJ.** | Şarjör değiştirir. |
| **EMP** veya telefonu sertçe sallamak | Yakındaki her şeyi düşüren şok dalgası (dolması gerekir). |
| ⟲ | Şu an baktığın yönü "ileri" kabul eder. |

Sol üstteki radar ve ekran kenarındaki kırmızı oklar, arkandaki düşmanları gösterir. Vuruşlarda telefon titrer. Sesler 3 boyutludur, kulaklıkla nereden geldiklerini duyarsın.

**Önemli — jiroskop HTTPS ister.** Tarayıcılar hareket sensörünü yalnızca güvenli sayfalarda (https:// ya da localhost) açar. Sayfayı telefonda `http://192.168.x.x` ile açarsan sensör çalışmaz; oyun bu durumda "sol yarıyı sürükleyerek bak, sağ yarıya dokunarak ateş et" moduna geçer. Seçenekler:

1. **GitHub Pages ya da Netlify (en kolay):** `web/` klasörünü yükle, verilen https adresini telefonda aç.
2. **Android + USB:** Telefonda USB hata ayıklamayı aç. Bilgisayarda `cd web && python -m http.server 8000` çalıştır. Chrome'da `chrome://inspect` → *Port forwarding* bölümüne `8000 → localhost:8000` ekle. Telefonda `http://localhost:8000/telefon.html` adresini aç.
3. **Tünel:** `python -m http.server 8000` çalıştır, ardından `npx localtunnel --port 8000` ya da `cloudflared tunnel --url http://localhost:8000` ile verilen https adresini aç.

iPhone'da **BAŞLA**'ya bastığında hareket sensörü izni sorulur; "İzin Ver" demelisin. En iyi deneyim için telefonu yatay tut ve sesi aç. Bilgisayarda test etmek için: fareyle sürükleyerek bak, tıklayarak ateş et, E = EMP, R = şarjör.

## Sorun giderme

* **Port listede yok veya meşgul:** Arduino seri monitörünü kapat, kabloyu değiştir (veri taşıyan kablo olmalı).
* **"MPU6050 bulunamadı":** SDA/SCL yerlerini ve 3V3 beslemesini kontrol et.
* **Kılıç yavaşça sağa/sola kayıyor:** MPU6050'de pusula (manyetometre) olmadığı için sağ/sol yönü zamanla biraz kayabilir. Donanım yazılımı bunu azaltır:
  * Açılışta kabza oynatılırsa kalibrasyonu reddeder ve tekrarlar; bu sırada LED hızlı yanıp söner.
  * Kabza her yarım saniye hareketsiz kaldığında jiroskop sapmasını yeniden öğrenir. Sensör ısındıkça oluşan kayma böylece kendiliğinden düzelir.
  * Sensör güç dalgalanmasıyla sıfırlanırsa (kayma birden çok büyür) bunu fark edip ayarları yeniden yazar. Seri monitörde `#UYARI: MPU6050 sifirlanmis` görürsen kablo ya da lehim bağlantısını kontrol et.

  Yine de kayarsa: butonu 1 sn basılı tutarak merkezle, ya da kabza masada sabitken **C** ile yeniden kalibre et. Açılışta kabzayı 1–2 sn masaya bırakmak en iyi sonucu verir.
* **El algılanmıyor:** Ortamın aydınlık olsun. Elini kameradan 40–80 cm uzakta, avucun kameraya bakacak şekilde tut.
