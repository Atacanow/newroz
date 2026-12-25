# Newroz

Türkçe · [Kurmancî](README.kmr.md)

**Newroz**, [Happy Hacking Space](https://github.com/HappyHackingSpace) topluluğunun bilgisayar ve telefon için açık kaynak 3D oyunudur.
Oyun Mezopotamya'da, **Diyarbakır Sur İçi**'nde, kara bazalt surların içinde geçer ve **Demirci Kawa ile zalim Dehak** efsanesini anlatır.
Hikâye, mekân ve karakterler: [docs/HIKAYE.md](docs/HIKAYE.md) ([yaşayan belge #70](https://github.com/HappyHackingSpace/newroz/issues/70)) · Oyunun vizyonu: [docs/NOTLAR.md](docs/NOTLAR.md) · Katkı için görevler: [docs/GOREVLER.md](docs/GOREVLER.md)

<p align="center">
  <img src="docs/gorseller/tanitim.webp" width="800" alt="Oyundan kısa görüntüler: Dicle, surlar, sur kapısı, demirhanenin önünde yürüyen Kawa, çarşıda bir satıcı ve eşeği, sancak ve Newroz ateşi">
</p>

## Oyundan görüntüler

<table>
  <tr>
    <td width="50%"><img src="docs/gorseller/surlar.webp" alt="Gün batımında surlar ve ardında Sur İçi"><br>Gün batımında surlar</td>
    <td width="50%"><img src="docs/gorseller/dicle.webp" alt="Sabah güneşinde parlayan Dicle ve uzakta surlar"><br>Sabah Dicle</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/gorseller/demirhane.webp" alt="Demirhanenin önünde yürüyen Kawa"><br>Kawa, demirhanenin önünde</td>
    <td width="50%"><img src="docs/gorseller/sancak.webp" alt="Sancağı sırtında taşıyan Kawa"><br>Kawa sancağı taşıyor</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/gorseller/carsi.webp" alt="Çarşıda yüklü eşeğini çeken satıcı"><br>Çarşıda satıcı ve eşeği</td>
    <td width="50%"><img src="docs/gorseller/newroz-atesi.webp" alt="Keçi Burcu'nda yanan ateşin çevresinde toplanan halk"><br>Keçi Burcu'nda Newroz ateşi</td>
  </tr>
</table>

<sub>Görüntüler oyunun yapım aşamasındaki sürümünden. Sancak ile satıcı ve eşeği henüz incelemede, `main`'i açtığında göremeyebilirsin.</sub>

## Oyunda neler var?

- **Sur İçi:** Bazalt surlar, burçlar ve kapılar gerçek kentin planından, ölçeği küçültülerek yerleştirildi. İçinde avlulu evler, çarşı tezgâhları ve gezilebilen Ulu Cami, dışarıda akan Dicle, bahar çayırları, ufukta Karacadağ ve Toroslar var.
- **Yedi görev:** Bakırcılar Çarşısı'nda Deri Ustası'yla buluşmaktan Keçi Burcu'nda Newroz ateşini yakmaya, oradan Hevsel'e ve İçkale'ye.
- **Dövüş ve son savaş:** İçkale'nin önünde nöbet tutan dêw'lere çekiçle hafif ve ağır vuruş, savunma, yuvarlanma. Yanında seninle dövüşen bir yoldaş var, sonunda Dehak'la karşılaşıyorsun.
- **Newroz ateşi ve halay:** Ateşi yakınca halk çevresinde toplanıp halaya duruyor, sen de katılabiliyorsun.
- **Dört Yol'da şenlik:** Yemek tezgâhları, davulcu ve üstünden atlanan küçük Newroz ateşleri.
- **Tavla:** Halktan biriyle masaya oturup tam kurallı tavla oynayabiliyorsun.
- **Yaşayan sokaklar:** Dolaşan ve konuşan halk, yaklaşınca havalanan güvercinler, değişen hava.
- **Sinematikler:** Mezopotamya'dan Amed'e inen açılış uçuşu, Kawa'nın oğullarını anlatan geri dönüş bölümü ve bitiş jeneriği.
- **Fotoğraf modu:** Zamanı durdur, kamerayı serbest bırak, filtre seç, çek.
- **Telefonda dokunmatik kontroller:** Ekran düğmeleri ve sürükleyerek bakma.

Şu an Kawa'yı oynuyoruz. Hikâyenin ileride nereye gideceği [docs/HIKAYE.md](docs/HIKAYE.md)'de.

> 🔁 **Unreal Engine'e geçtik.** Oyun artık Unreal Engine 5 ile yapılıyor. İlk sürüm Three.js ile tarayıcıda çalışan bir prototipti; o sürümün kodu [`web-surum`](https://github.com/HappyHackingSpace/newroz/tree/web-surum) dalında ve [`web-son-surum`](https://github.com/HappyHackingSpace/newroz/releases/tag/web-son-surum) etiketinde duruyor.

> 🚧 Unreal sürümü yeni başladı. Harita planı, arazi ve hikâye metinleri web sürümünden [`Veri/`](Veri/) klasörüne taşındı; Sur İçi Unreal'da bu planla yeniden kuruluyor.

## Gereksinimler

| | En az | Önerilen |
| --- | --- | --- |
| İşletim sistemi | Windows 10/11 64 bit | Windows 11 |
| Unreal Engine | 5.x (sürüm `Newroz.uproject` içinde yazar) | |
| Visual Studio | 2022, **"Game development with C++"** iş yükü | |
| RAM | 16 GB | 32 GB |
| Ekran kartı | DirectX 12 destekli, 6 GB | 8 GB ve üstü |
| Disk | ~100 GB boş (motor + proje) | SSD |
| Git | [Git](https://git-scm.com/) + [Git LFS](https://git-lfs.com/) | |
| Android'e derlemek için | Launcher → Unreal 5.9 → Seçenekler → **Android** bileşeni, [Android Studio](https://developer.android.com/studio) ve Unreal'ın istediği SDK/NDK | |

Oyun **bilgisayar (Windows) ve telefon (Android)** için yapılıyor. Telefonda Nanite, Lumen ve sanal gölgeler çalışmadığı için her şey düşük ayarda da güzel görünecek şekilde yapılmalı: modellere LOD, dokulara makul boyut, ışıkta ucuz çözümler.

## Kontroller

| | Klavye ve fare | Oyun kolu | Telefon |
| --- | --- | --- | --- |
| Yürü | `W A S D` / ok tuşları | Sol çubuk | Ekrandaki sol joystick |
| Bak | Fare | Sağ çubuk | Ekrandaki sağ joystick |
| Koş | `Shift` | Sol çubuğa bas | |
| Zıpla | `Boşluk` | A / ✕ | |
| Yuvarlan | `Q` | B / ○ | |
| Çekiçle vur | Sol tık | X / □ | |
| Etkileşim (konuş, kullan) | `E` | Y / △ | |
| Halay çek | `H` | Yön tuşu yukarı | |
| Görev listesi | `J` | Yön tuşu aşağı | Görev kutusuna dokun |
| Fotoğraf modu | `P` | Görünüm (Geri) tuşu | |

### Fotoğraf modu

`P` ile zaman durur, arayüz kalkar ve kamera serbest kalır. Çekilen fotoğraf ekranın iki katı çözünürlükte (en çok 4K) PNG olarak `Saved/Screenshots/` klasörüne kaydedilir.

| | Klavye ve fare | Oyun kolu |
| --- | --- | --- |
| Gez / yukarı-aşağı | `W A S D`, `E` / `Q` (`Shift` hızlı) | Sol çubuk, tetikler |
| Bak | Fare | Sağ çubuk |
| Fotoğraf çek | `Boşluk`, `Enter` ya da sol tık | A / ✕ |
| Görüş açısı (yakınlaş) | Fare tekeri | Omuz tuşları |
| Pozlama | `1` / `2` | Yön tuşu aşağı / yukarı |
| Yatırma | `Z` / `C` | |
| Filtre (canlı, sıcak, soğuk, siyah-beyaz, sepya, eski film) | `F` | Yön tuşu sağ |
| Alan derinliği (ortadaki şeye odaklanır) | `O` | Sağ çubuğa bas |
| Vinyet | `V` | Yön tuşu sol |
| Kawa'yı gizle | `K` | Y / △ |
| Zamanı akıt / durdur | `T` | |
| Paneli gizle | `H` | X / □ |
| Sıfırla | `R` | |
| Çık | `P` ya da `Esc` | B / ○ |

## Başlarken

1. **Unreal Engine'i kur:** [Epic Games Launcher](https://store.epicgames.com/download) → Unreal Engine → Kitaplık → Motor Sürümleri → **+**. `Newroz.uproject` içindeki sürümü seç.
2. **Visual Studio 2022'yi kur:** Kurulumda **"Game development with C++"** ve **"Desktop development with C++"** iş yüklerini işaretle.
3. **Git LFS'i aç ve repoyu klonla:**

   ```bash
   git lfs install
   git clone https://github.com/HappyHackingSpace/newroz.git
   ```

   Unreal varlıkları (`.uasset`, `.umap`) büyük dosyalar olduğu için **Git LFS** ile saklanıyor. LFS kurulu değilse haritalar bozuk açılır.
4. **Projeyi aç:** `Newroz.uproject` dosyasına çift tıkla. İlk açılışta "modülleri derleyelim mi?" diye sorarsa **Evet** de; ilk derleme ve shader hazırlığı birkaç dakika sürer.

## Proje yapısı

```
newroz/
├── Newroz.uproject     # Unreal projesi
├── Config/             # Proje ayarları (.ini)
├── Content/            # Haritalar, modeller, malzemeler (Git LFS)
├── Source/             # C++ kodu
├── Veri/               # Web sürümünden taşınan harita, arazi ve hikâye verisi
├── Kaynaklar/          # Ham kaynak dosyalar (dokular vb.) ve lisansları
└── docs/               # Hikâye, vizyon, görevler
```

## Git ile çalışırken

- **Bir haritayı ya da varlığı düzenlemeden önce kilitle:** `.uasset` ve `.umap` dosyaları birleştirilemez. İki kişi aynı haritayı aynı anda değiştirirse birinin işi kaybolur.

  ```bash
  git lfs lock Content/Haritalar/SurIci.umap
  # işin bitince
  git lfs unlock Content/Haritalar/SurIci.umap
  ```

- `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/` klasörleri her bilgisayarda yeniden oluşur, repoya eklenmez.
- Büyük dosya eklerken `git lfs ls-files` ile LFS'e girdiğini kontrol et.

## Katkıda Bulunma

**Görevler kimseye atanmadı. İsteyen istediğini alabilir.**

👉 **[Proje panosu](https://github.com/orgs/HappyHackingSpace/projects/21)**: Yapılacak · Yapılıyor · İncelemede · Bitti.

1. Bir görev seç. İlk katkınsa [`good first issue`](https://github.com/HappyHackingSpace/newroz/labels/good%20first%20issue) etiketlilerden başla.
2. Issue'ya **"Bunu alıyorum"** yaz; görev otomatik olarak sana atanır. Vazgeçersen **"Bunu bırakıyorum"** yaz.
3. Fork'la, dal aç, Unreal'da çalış.
4. PR aç, açıklamaya `Closes #numara` yaz.

Kurallar: [CONTRIBUTING.md](CONTRIBUTING.md)

## Lisans

Kod: [MIT](LICENSE) © Happy Hacking Space. Dokuların kaynağı: [Kaynaklar/Dokular/KAYNAK.md](Kaynaklar/Dokular/KAYNAK.md)

Unreal Engine, Epic Games'in [Unreal Engine EULA](https://www.unrealengine.com/eula)'sı ile kullanılır; motorun kendisi bu repoda yer almaz. Fab, Megascans ya da Marketplace'ten alınan varlıkların çoğu açık kaynak bir repoda yeniden dağıtılamaz: bir varlık eklemeden önce lisansının buna izin verdiğini kontrol et ve kaynağını PR'a yaz.
