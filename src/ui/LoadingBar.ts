import * as THREE from 'three';

const $ = (id: string) => document.getElementById(id)!;

/**
 * Açılış ekranındaki yükleme çubuğu. İlerleme = (biten kurulum adımları +
 * yüklenen dosyalar) / (tüm adımlar + tüm dosyalar). Dosyalar
 * THREE.DefaultLoadingManager üzerinden sayılır.
 */
export class LoadingBar {
  private stepsDone = 0;
  private files = { loaded: 0, total: 0 };
  private label = 'YÜKLENİYOR';
  /** Yeni dosyalar sayılınca oran düşebilir; çubuk geri gitmesin. */
  private shown = 0;
  private filesWaiters: (() => void)[] = [];
  /** finish() çağrıldı mı (düğmeler açık). */
  private done = false;

  constructor(private readonly totalSteps: number) {
    const m = THREE.DefaultLoadingManager;
    m.onStart = (_url, loaded, total) => this.setFiles(loaded, total);
    m.onProgress = (_url, loaded, total) => this.setFiles(loaded, total);
    m.onError = (url) => console.warn(`Dosya yüklenemedi: ${url}`);
    // Kurulum bir hatayla yarıda kalırsa ekran sessizce takılı kalmasın
    const fail = () => this.fail();
    addEventListener('error', fail);
    addEventListener('unhandledrejection', fail);
    this.render();
  }

  /** Sıradaki adımı yazar ve tarayıcıya çizim fırsatı verir. */
  async step(label: string): Promise<void> {
    this.label = label;
    this.render();
    await nextFrame();
  }

  /** Bir adım bitti. */
  stepDone(): void {
    this.stepsDone = Math.min(this.stepsDone + 1, this.totalSteps);
    this.render();
  }

  /** Bütün dosyalar yüklenene kadar bekler (en fazla timeoutMs; süre dolarsa dokular arkada yüklenmeye devam eder). */
  waitForFiles(timeoutMs = 20000): Promise<void> {
    if (this.files.loaded >= this.files.total) return Promise.resolve();
    this.label = 'Dokular';
    this.render();
    return new Promise((resolve) => {
      this.filesWaiters.push(resolve);
      setTimeout(resolve, timeoutMs);
    });
  }

  /** Kurulum bitti: düğmeleri aç. Dokular hâlâ iniyorsa çubuk onları göstermeyi sürdürür. */
  finish(): void {
    this.stepsDone = this.totalSteps;
    this.done = true;
    $('splash-status').setAttribute('aria-label', 'Hazır');
    this.render();
    document.querySelectorAll<HTMLButtonElement>('#splash .actions button').forEach((b) => (b.disabled = false));
  }

  private fail(): void {
    if (this.done) return;
    $('splash-label').textContent = 'YÜKLENEMEDİ · SAYFAYI YENİLEYİN';
    $('splash-status').setAttribute('aria-label', 'Yüklenemedi');
  }

  private setFiles(loaded: number, total: number): void {
    this.files = { loaded, total };
    this.render();
    if (loaded >= total) {
      this.filesWaiters.splice(0).forEach((r) => r());
    }
  }

  private get ratio(): number {
    const total = this.totalSteps + this.files.total;
    return total ? (this.stepsDone + this.files.loaded) / total : 0;
  }

  private render(): void {
    const pct = (this.shown = Math.max(this.shown, Math.round(this.ratio * 100)));
    const pending = this.files.loaded < this.files.total;
    if (this.done) {
      $('splash-label').textContent = pending ? `HAZIR · DOKULAR ${pct}%` : 'HAZIR · THREE.JS';
      $('splash').classList.toggle('ready', !pending);
    } else $('splash-label').textContent = pct >= 100 ? this.label : `${this.label}… ${pct}%`;
    ($('splash-fill') as HTMLElement).style.width = `${pct}%`;
    $('splash-status').setAttribute('aria-valuenow', String(pct));
  }
}

/** Bir kare bekler (sekme gizliyse requestAnimationFrame durur, o yüzden süre sınırı var). */
function nextFrame(): Promise<void> {
  return new Promise((resolve) => {
    requestAnimationFrame(() => setTimeout(resolve, 0));
    setTimeout(resolve, 100);
  });
}
