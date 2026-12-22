# Yazı tipleri

| Dosya | Yazı tipi | Lisans | Kaynak |
| --- | --- | --- | --- |
| `NotoSans-Regular.ttf` | Noto Sans | [SIL Open Font License 1.1](OFL.txt) | [notofonts/latin-greek-cyrillic](https://github.com/notofonts/latin-greek-cyrillic) |

Noto Sans; Türkçe (ç, ğ, ı, İ, ö, ş, ü) ve Kurmancî (ê, î, û, ç, ş) harflerinin hepsini içerir. OFL lisansı yazı tipinin oyunla birlikte dağıtılmasına izin verir.

## Unreal'da

- Haritadaki 3B yazılar (TextRender) `Content/Arayuz/Yazitipleri/Font_NotoSans_Etiket` yazı tipini kullanır. Bu varlık [`Araclar/yazitipi_kur.py`](../../Araclar/yazitipi_kur.py) ile bu dosyalardan üretilir.
- TextRender yalnızca dokuya çizilmiş (Offline) yazı tiplerini kullanabilir; bu yüzden yazı tipindeki harfler önceden seçilir. Listede olmayan bir harf boş görünür. Araç `Veri/*.json` içinde geçen bütün harfleri kendiliğinden ekler; yeni bir dilin harfleri gerekiyorsa `TEMEL` listesine ekleyip aracı yeniden çalıştır.
- Aracı çalıştırmadan önce `NotoSans-Regular.ttf` dosyasına çift tıklayıp **Yükle** de: Unreal yazı tipini Windows'un yazı tipi listesinden okur.
- Arayüz (UMG) yazıları için aynı `.ttf` dosyasından bir **Font Face** ve **Composite Font** yapılabilir; arayüz yazı tipleri dokuya çizilmeden çalışır, harf listesi gerekmez.

Örnek metin: `Rojbaş! Ez Kawayê Hesinger im.` · `Hasan Paşa Hanı` · `Dengbêj Evi`
