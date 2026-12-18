/** Gezme modundaki görev zinciri. */
export interface Mission {
  landmarkId: string;
  title: string;
  /** Görev günlüğünde gösterilen kısa açıklama. */
  desc: string;
  doneMsg: string;
}

export const MISSIONS: Mission[] = [
  { landmarkId: 'demirhane', title: '1/7 · Bakırcılar Çarşısı’nda Deri Ustası ile buluş', desc: 'Direniş Kawa’nın örsünün başında başlıyor. Çarşıdaki Deri Ustası seni bekliyor.', doneMsg: 'Deri Ustası sana direnişin sancağı olacak deri önlüğü verdi.' },
  { landmarkId: 'kuyu', title: '2/7 · Urfa Kapı yakınındaki Şahmaran Kuyusu’nu incele', desc: 'Şahmaran’ın kuyusunun yeraltına açıldığı anlatılır. Kuyuya yaklaşıp dinle.', doneMsg: 'Şahmaran fısıldadı: “Ateşin kıvılcımı halkın birliğindedir.”' },
  { landmarkId: 'mardinKapi', title: '3/7 · Mardin Kapı’da toplanan halka haber ver', desc: 'Halk Mardin Kapı’da toplanıyor. Sancağı onlara göster ve yürüyüşe çağır.', doneMsg: 'Amed halkı meşalelerini yakıp yürüyüşe hazırlandı.' },
  { landmarkId: 'ickaleKapi', title: '4/7 · İçkale Kapısı’na (Artuklu Kemeri) yaklaşıp gözcülük yap', desc: 'Dehak’ın Dêw’leri İçkale Kapısı’nda nöbette. Yaklaş ama yakalanma.', doneMsg: 'Dêw nöbetçilerinin dikkati dağıldı. Şimdi Keçi Burcu zamanı!' },
  { landmarkId: 'keciBurcu', title: '5/7 · Keçi Burcu’nda Newroz ateşini yak', desc: 'Surların en eski burçlarından birine çık ve Newroz ateşini yak; ışık bütün Amed’e yayılsın.', doneMsg: 'Newroz ateşi yükseldi! Işık Sur İçi’nden Hevsel’e yayıldı.' },
  // Newroz'dan sonra: kaçan gençler ve İçkale
  { landmarkId: 'hevsel', title: '6/7 · Hevsel Bahçeleri’nde saklanan gençleri bul', desc: 'Dehak’ın yılanlarından kurtulan gençler Hevsel’in kavaklıklarında saklanıyor. Yeni Kapı’dan yamaçtan in ve onlara Newroz haberini ver.', doneMsg: 'Gençler Newroz ateşini görüp saklandıkları yerden çıktı; artık eve dönebilirler.' },
  { landmarkId: 'suleyman', title: '7/7 · İçkale’ye gizlice gir, Hz. Süleyman Camii’nin avlusuna ulaş', desc: 'Dêw’ler hâlâ İçkale’de. Nöbetçilere görünmeden Artuklu Kemeri’nden geç ve Hz. Süleyman Camii’nin avlusuna sığın; oradan Dehak’ın sarayı görülebiliyor.', doneMsg: 'Kimseye görünmeden İçkale’ye girdin. Avludan Dehak’ın sarayını gözetleyebilirsin.' },
];
