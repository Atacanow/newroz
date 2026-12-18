import type { Quality } from '../game/Game';
import { ACTIONS, defaultSettings, isReserved, keyName, saveSettings, STORY_KEYS, type Action, type Settings } from '../game/settings';

const $ = (id: string) => document.getElementById(id)!;

export const QUALITY_LABEL: Record<Quality, string> = { yuksek: 'Yüksek', orta: 'Orta', dusuk: 'Düşük' };
const NEXT_QUALITY: Record<Quality, Quality> = { yuksek: 'orta', orta: 'dusuk', dusuk: 'yuksek' };

/**
 * Duraklatma menüsündeki Ayarlar ve Tuş atamaları panelleri. Her değişiklik
 * hemen uygulanır (onChange) ve localStorage'a yazılır.
 */
export class SettingsMenu {
  /** Yeni tuş beklenen eylem (null: beklenmiyor) */
  private listening: Action | null = null;
  /** Kaydırıcılar için ertelenmiş kayıt (sürüklerken her adımda localStorage'a yazılmasın) */
  private saveTimer = 0;

  /**
   * onChange: tam uygulama (kalite, tuşlar, ses). onLive: kaydırıcı sürüklenirken yalnızca
   * ucuz güncelleme (ses seviyeleri; hassasiyet her fare hareketinde s'den okunur).
   */
  constructor(
    readonly s: Settings,
    private readonly onChange: (s: Settings) => void,
    private readonly onLive: (s: Settings) => void = onChange,
  ) {
    const range = (id: string, get: () => number, set: (v: number) => void) => {
      const el = $(id) as HTMLInputElement;
      el.value = String(Math.round(get() * 100));
      el.addEventListener('input', () => {
        set(Number(el.value) / 100);
        this.renderValues();
        this.onLive(this.s);
        clearTimeout(this.saveTimer);
        this.saveTimer = window.setTimeout(() => this.flush(), 300);
      });
    };
    range('set-ambient', () => this.s.ambient, (v) => (this.s.ambient = v));
    range('set-sfx', () => this.s.sfx, (v) => (this.s.sfx = v));
    range('set-sens', () => this.s.sens, (v) => (this.s.sens = v));
    $('set-invert').addEventListener('click', () => {
      this.s.invertY = !this.s.invertY;
      this.commit();
    });
    $('btn-settings-reset').addEventListener('click', () => {
      Object.assign(this.s, defaultSettings());
      this.syncInputs();
      this.commit();
    });
    // Yeni tuş, oyunun kendi tuş işleyicilerinden önce yakalanır (Esc menüyü kapatmasın)
    addEventListener('keydown', (e) => this.capture(e), { capture: true });
    // Sayfa kapanırken bekleyen kaydırıcı kaydı kaybolmasın
    addEventListener('pagehide', () => {
      if (this.saveTimer) this.flush();
    });
    this.render();
  }

  /** Grafik kalitesini sıradakine geçirir (Yüksek → Orta → Düşük). */
  cycleQuality(): void {
    this.s.quality = NEXT_QUALITY[this.s.quality];
    this.commit();
  }

  /** Tuş beklemeyi bırakır (panel kapanırken). */
  cancelListening(): void {
    if (!this.listening) return;
    this.listening = null;
    this.renderKeys();
  }

  private commit(): void {
    this.flush();
    this.render();
    this.onChange(this.s);
  }

  private flush(): void {
    clearTimeout(this.saveTimer);
    this.saveTimer = 0;
    saveSettings(this.s);
  }

  private syncInputs(): void {
    ($('set-ambient') as HTMLInputElement).value = String(Math.round(this.s.ambient * 100));
    ($('set-sfx') as HTMLInputElement).value = String(Math.round(this.s.sfx * 100));
    ($('set-sens') as HTMLInputElement).value = String(Math.round(this.s.sens * 100));
  }

  private render(): void {
    this.renderValues();
    this.renderKeys();
  }

  private renderValues(): void {
    $('set-ambient-val').textContent = `${Math.round(this.s.ambient * 100)}%`;
    $('set-sfx-val').textContent = `${Math.round(this.s.sfx * 100)}%`;
    $('set-sens-val').textContent = `${this.s.sens.toFixed(2)}×`;
    $('set-invert-val').textContent = this.s.invertY ? 'Ters' : 'Normal';
    $('set-invert').setAttribute('aria-pressed', String(this.s.invertY));
    $('set-quality-val').textContent = QUALITY_LABEL[this.s.quality];
  }

  private renderKeys(): void {
    const list = $('keys-list');
    const focused = (document.activeElement as HTMLElement | null)?.dataset.action;
    list.replaceChildren(
      ...ACTIONS.map(({ id, label }) => {
        const b = document.createElement('button');
        b.type = 'button';
        b.className = 'pause-row';
        b.dataset.action = id;
        const name = document.createElement('span');
        name.textContent = label;
        const val = document.createElement('b');
        val.textContent = this.listening === id ? 'Bir tuşa bas… (Esc: vazgeç)' : keyName(this.s.keys[id]);
        b.classList.toggle('listening', this.listening === id);
        b.append(name, val);
        b.addEventListener('click', () => {
          this.listening = this.listening === id ? null : id;
          this.msg('');
          this.renderKeys();
        });
        return b;
      }),
    );
    // Yeniden çizimde odak kaybolmasın (klavyeyle gezen oyuncu yerini yitirmesin)
    if (focused) list.querySelector<HTMLElement>(`[data-action="${focused}"]`)?.focus();
  }

  private capture(e: KeyboardEvent): void {
    const act = this.listening;
    if (!act) return;
    e.preventDefault();
    e.stopPropagation();
    if (e.repeat) return;
    const code = e.code;
    if (code === 'Escape') {
      this.listening = null;
      this.msg('');
      return this.renderKeys();
    }
    if (!code || isReserved(code)) return this.msg(`${keyName(code || e.key)} atanamaz, başka bir tuş seç.`);
    if (act === 'mod' && STORY_KEYS.has(code)) return this.msg(`${keyName(code)} hikâye modunda kullanılıyor, başka bir tuş seç.`);
    const other = ACTIONS.find((a) => a.id !== act && this.s.keys[a.id] === code);
    if (other && other.id === 'mod' && STORY_KEYS.has(this.s.keys[act])) {
      return this.msg(`${keyName(code)} şu an "${other.label}" için; yer değiştirse hikâye tuşuyla çakışır.`);
    }
    const label = ACTIONS.find((a) => a.id === act)!.label;
    if (other) {
      // Çakışma: iki eylem aynı tuşa düşmesin, tuşlar yer değiştirir
      this.s.keys[other.id] = this.s.keys[act];
      this.msg(`⚠ ${keyName(code)} "${other.label}" için kullanılıyordu; "${other.label}" artık ${keyName(this.s.keys[other.id])}.`);
    } else this.msg(`"${label}" artık ${keyName(code)}.`);
    this.s.keys[act] = code;
    this.listening = null;
    this.commit();
  }

  private msg(t: string): void {
    $('keys-msg').textContent = t;
  }
}
