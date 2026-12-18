/** Gezme modundaki görev zinciri. */
export interface Mission {
  landmarkId: string;
  title: string;
  /** Görev günlüğünde gösterilen kısa açıklama. */
  desc: string;
  doneMsg: string;
}

export const MISSIONS: Mission[] = [
  { landmarkId: 'demirhane', title: '1/5 · Bakırcılar Çarşısı’nda Deri Ustası ile buluş', desc: 'Direniş Kawa’nın örsünün başında başlıyor. Çarşıdaki Deri Ustası seni bekliyor.', doneMsg: 'Deri Ustası sana direnişin sancağı olacak deri önlüğü verdi.' },
  { landmarkId: 'kuyu', title: '2/5 · Urfa Kapı yakınındaki Şahmaran Kuyusu’nu incele', desc: 'Şahmaran’ın kuyusunun yeraltına açıldığı anlatılır. Kuyuya yaklaşıp dinle.', doneMsg: 'Şahmaran fısıldadı: “Ateşin kıvılcımı halkın birliğindedir.”' },
  { landmarkId: 'mardinKapi', title: '3/5 · Mardin Kapı’da toplanan halka haber ver', desc: 'Halk Mardin Kapı’da toplanıyor. Sancağı onlara göster ve yürüyüşe çağır.', doneMsg: 'Amed halkı meşalelerini yakıp yürüyüşe hazırlandı.' },
  { landmarkId: 'ickaleKapi', title: '4/5 · İçkale Kapısı’na (Artuklu Kemeri) yaklaşıp gözcülük yap', desc: 'Dehak’ın Dêw’leri İçkale Kapısı’nda nöbette. Yaklaş ama yakalanma.', doneMsg: 'Dêw nöbetçilerinin dikkati dağıldı. Şimdi Keçi Burcu zamanı!' },
  { landmarkId: 'keciBurcu', title: '5/5 · Keçi Burcu’nda Newroz ateşini yak', desc: 'Surların en eski burçlarından birine çık ve Newroz ateşini yak; ışık bütün Amed’e yayılsın.', doneMsg: 'Newroz ateşi yükseldi! Işık Sur İçi’nden Hevsel’e yayıldı.' },
];
