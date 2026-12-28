# Model kaynakları

Karakter modelleri ve animasyonlar [Quaternius](https://quaternius.com)'a ait ve [CC0](https://creativecommons.org/publicdomain/zero/1.0/) (kamu malı) lisanslı. Modelleri ve animasyonları Doğan Can Bakır seçip web sürümü için hazırladı ([#132](https://github.com/HappyHackingSpace/newroz/pull/132)); buradaki dosyalar onun hazırladığı dosyalardan Unreal için çevrildi.

| Paket | Ne için |
| --- | --- |
| [Universal Base Characters](https://quaternius.com/packs/universalbasecharacters.html) | Baş, göz, kaş, saç, sakal; köylü erkeğin önkolları ve elleri |
| [Modular Character Outfits - Fantasy](https://quaternius.com/packs/modularcharacteroutfitsfantasy.html) | Köylü (kadın ve erkek) ve Ranger kıyafetleri |
| [Universal Animation Library](https://quaternius.com/packs/universalanimationlibrary.html) | Bekleme, yürüme, koşma, depar, vuruşlar, ölüm, zıplama, yuvarlanma, meşale tutma, dans |

Üç paket de aynı iskeleti kullanıyor; her animasyon her kıyafette çalışıyor.

| Dosya | İçinde ne var |
| --- | --- |
| `kawa.glb` | Kawa: köylü kıyafeti (`man_peasant`), sakal ve 14 animasyon tek dosyada |
| `halk_erkek.glb` | Halk: köylü erkek (`man_peasant`), kısa saç |
| `halk_kadin.glb` | Halk: köylü kadın (`woman_peasant`), uzun saç |
| `halk_ranger.glb` | Halk: kapüşonlu ve sakallı yolcu (`man_ranger`) |
| `dehak.glb`, `dehak_yilani.glb` | Dehak ve omzundan çıkan yılan (14 kemikli zincir, ayrı çene kemiği) |
| `dew.glb` | Dêw: boynuzlu miğfer, yüz maskesi, örme zırh, gürz |
| `sahmaran.glb`, `sahmaran_kuyrugu.glb` | Şahmaran ve belden aşağısı (48 kemikli zincir) |
| `deri_ustasi.glb` | Deri Ustası: puşi, işlemeli yelek, kuşak, deri önlük, saraç bıçağı |

## Hikâye karakterleri

Dehak, Dêw, Şahmaran ve Deri Ustası yukarıdaki halk modellerinin gövdesi, başı, iskeleti ve animasyonları üstüne kuruldu. Giysi, zırh, saç, sakal, taç, yılan ve kuyruk bu depo için yapıldı: `Araclar/hikaye_karakterleri.py` hepsini, dokularıyla birlikte, sıfırdan üretiyor. Dışarıdan alınmış başka model ya da resim yok; depo lisansıyla kullanılabilirler.

```bash
pip install numpy opencv-python-headless
python Araclar/hikaye_karakterleri.py            # hepsi
python Araclar/hikaye_karakterleri.py dew        # yalnız biri
```

Unreal'a aktarmak için: `Araclar/hikaye_aktar.py`.

## Yeniden üretmek

Web sürümündeki `characters.glb` ve `animations.glb` (#132, `public/models/`) meshopt ile sıkıştırılmış ve WebP doku kullanıyor; Unreal bunları açamıyor. `Araclar/glb_cevir.mjs` sıkıştırmayı açıp dokuları PNG'ye çeviriyor ve seçilen kıyafeti animasyonlarla birleştiriyor. `Araclar/glb_tek_iskelet.mjs` de her parçanın ayrı bağlama duruşunu tek iskelete indiriyor; bunu yapmazsak Unreal modeli yamuk aktarıyor:

```bash
npm install @gltf-transform/core@4 @gltf-transform/extensions@4 @gltf-transform/functions@4 meshoptimizer sharp
node Araclar/glb_cevir.mjs man_peasant Hair_Beard cikti/kawa.glb   # kıyafet, giyilecekler, çıktı
node Araclar/glb_tek_iskelet.mjs cikti/kawa.glb kawa.glb     # bütün parçaları tek iskelete bağlar
```

Köylü erkeğin kıyafetinde kol, dirseğin biraz altında bitiyor. Önkolları ve elleri `Araclar/kol_ekle.py` ekliyor; ten modeli Universal Base Characters paketinin ücretsiz sürümünde, `Base Characters/Godot - UE/` klasöründe:

```bash
pip install numpy
python Araclar/kol_ekle.py Superhero_Male_FullBody.gltf Kaynaklar/Modeller/kawa.glb Kaynaklar/Modeller/halk_erkek.glb
```

Unreal'a aktarmak için: `Araclar/karakter_aktar.py`.
