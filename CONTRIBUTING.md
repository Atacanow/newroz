# Katkı Rehberi

Newroz'a katkıda bulunmak istediğin için teşekkürler!

Ne yapabileceğine bakmak için: [proje panosu](https://github.com/orgs/HappyHackingSpace/projects/21). Kurulum: [README.md](README.md#başlarken).

## Nasıl katkı veririm?

1. Repoyu fork'la ve klonla (`git lfs install` unutma).
2. Yeni bir dal aç: `git switch -c ozellik/kisa-aciklama`
3. Değişikliklerini Unreal'da yap. Proje hatasız açılmalı ve derlenmeli; Output Log'da kırmızı hata kalmamalı.
4. Anlamlı bir commit mesajı yaz (aşağıya bak).
5. Pull request aç; neyi neden değiştirdiğini anlat ve ekran görüntüsü ekle.

## Dal isimleri

- `ozellik/...` — yeni özellik
- `duzeltme/...` — hata düzeltmesi
- `varlik/...` — model, ses, doku gibi varlıklar
- `harita/...` — seviye ve harita düzenlemeleri
- `belge/...` — dokümantasyon

## Commit mesajları

[Conventional Commits](https://www.conventionalcommits.org/) tarzını tercih ediyoruz:

```
feat: Mardin Kapı'ya meşaleler eklendi
fix: Kawa duvarın içinden geçiyordu
docs: README'ye kurulum adımları eklendi
```

## Haritalar ve varlıklar

- `.uasset` ve `.umap` dosyaları **birleştirilemez**. Düzenlemeden önce `git lfs lock <dosya>` ile kilitle, işin bitince `git lfs unlock <dosya>`.
- Bir PR'da mümkün olduğunca az haritaya dokun. Büyük değişiklikleri parçala.
- İsimlendirme: `SM_` statik model, `SK_` iskeletli model, `M_` malzeme, `MI_` malzeme örneği, `T_` doku, `BP_` Blueprint, `ABP_` animasyon Blueprint'i, `S_` ses.
- Klasörler: `Content/Haritalar`, `Content/Modeller`, `Content/Malzemeler`, `Content/Karakterler`, `Content/Blueprintler`, `Content/Sesler`.
- **Lisans:** Yalnızca açık kaynağa uygun (CC0, CC-BY vb.) varlıkları ekle ve kaynağını PR açıklamasına yaz. Fab / Megascans / Marketplace varlıklarının çoğu bu repoda yeniden dağıtılamaz.
- Ham kaynak dosyaları (Blender, yüksek çözünürlüklü doku) `Kaynaklar/` altına, lisans notuyla koy.

## Hikâye ve mekân

Yeni bir karakter, yer ya da olay eklerken [docs/HIKAYE.md](docs/HIKAYE.md) dosyasına kaynağını ve uyarlama olup olmadığını yaz.
Sur İçi'nin planı [`Veri/harita.json`](Veri/harita.json) içinde: sur köşeleri, kapılar, caddeler ve önemli yapıların konumları. Haritayı kurarken bu koordinatlara uy.

## Kod stili

- C++: Unreal'ın kodlama standardı (sekme girinti, `F`/`U`/`A` önekleri).
- Blueprint'lerde düğümleri yorum kutularıyla grupla, değişkenlere açıklama yaz.

Soruların için issue açabilir ya da toplulukta bize ulaşabilirsin. İyi hack'ler! 🚀
