/**
 * Oyuncu ayarları: ses seviyeleri, fare, grafik kalitesi ve tuş atamaları.
 * localStorage'da saklanır; bozuk ya da eksik alanlar varsayılana döner.
 */
import type { Quality } from './Game';

/** Yeniden atanabilen oyun eylemleri (gezme modu). */
export type Action = 'ileri' | 'geri' | 'sol' | 'sag' | 'kos' | 'zipla' | 'yuvarlan' | 'etkilesim' | 'harita' | 'gunluk' | 'mod';

export const ACTIONS: { id: Action; label: string }[] = [
  { id: 'ileri', label: 'İleri' },
  { id: 'geri', label: 'Geri' },
  { id: 'sol', label: 'Sola' },
  { id: 'sag', label: 'Sağa' },
  { id: 'kos', label: 'Koş' },
  { id: 'zipla', label: 'Zıpla' },
  { id: 'yuvarlan', label: 'Yuvarlan' },
  { id: 'etkilesim', label: 'Etkileşim' },
  { id: 'harita', label: 'Harita' },
  { id: 'gunluk', label: 'Günlük' },
  { id: 'mod', label: 'Hikâye / Gezme' },
];

export const DEFAULT_KEYS: Record<Action, string> = {
  ileri: 'KeyW',
  geri: 'KeyS',
  sol: 'KeyA',
  sag: 'KeyD',
  kos: 'ShiftLeft',
  zipla: 'Space',
  yuvarlan: 'KeyQ',
  etkilesim: 'KeyE',
  harita: 'KeyM',
  gunluk: 'KeyJ',
  mod: 'KeyG',
};

/**
 * Atanamayan tuşlar: Esc menüyü açar, yön okları yürümeye sabit yedektir. Ctrl/Alt/Meta tarayıcı
 * kısayollarını tetikler (Ctrl+W sekmeyi kapatır), Caps Lock bazı sistemlerde bırakma olayı
 * göndermez, F tuşları tarayıcıya aittir (F5 yeniler).
 */
const RESERVED = new Set([
  'Escape', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Tab',
  'MetaLeft', 'MetaRight', 'OSLeft', 'OSRight', 'ControlLeft', 'ControlRight', 'AltLeft', 'AltRight',
  'CapsLock', 'NumLock', 'ScrollLock', 'ContextMenu', 'PrintScreen', 'Pause', 'Fn', 'FnLock',
]);
export function isReserved(code: string): boolean {
  return RESERVED.has(code) || /^F\d{1,2}$/.test(code);
}

/** Hikâye modunun sabit tuşları: Hikâye/Gezme geçişi bunlara atanırsa hikâye kontrolleri bozulur. */
export const STORY_KEYS = new Set(['Space', 'Enter', 'KeyA', 'KeyR']);

export interface Settings {
  v: 1;
  /** Ortam sesi (uğultu, ateş) 0..1 */
  ambient: number;
  /** Efekt sesi (çan, çekiç, darbe) 0..1 */
  sfx: number;
  /** Fare hassasiyeti çarpanı 0.25..2 */
  sens: number;
  invertY: boolean;
  quality: Quality;
  keys: Record<Action, string>;
}

const KEY = 'newroz-ayarlar';
const QUALITIES: Quality[] = ['yuksek', 'orta', 'dusuk'];

export function defaultSettings(): Settings {
  return { v: 1, ambient: 0.8, sfx: 0.8, sens: 1, invertY: false, quality: 'yuksek', keys: { ...DEFAULT_KEYS } };
}

const num = (x: unknown, lo: number, hi: number, d: number): number =>
  typeof x === 'number' && Number.isFinite(x) ? Math.min(hi, Math.max(lo, x)) : d;

/** Kayıtlı ayarları okur; okunamazsa varsayılanları döner. */
export function loadSettings(): Settings {
  const s = defaultSettings();
  let raw: unknown;
  try {
    raw = JSON.parse(localStorage.getItem(KEY) ?? 'null');
  } catch {
    return s;
  }
  if (!raw || typeof raw !== 'object' || (raw as { v?: unknown }).v !== 1) return s;
  const r = raw as Partial<Record<keyof Settings, unknown>>;
  s.ambient = num(r.ambient, 0, 1, s.ambient);
  s.sfx = num(r.sfx, 0, 1, s.sfx);
  s.sens = num(r.sens, 0.25, 2, s.sens);
  s.invertY = r.invertY === true;
  if (QUALITIES.includes(r.quality as Quality)) s.quality = r.quality as Quality;
  if (r.keys && typeof r.keys === 'object') {
    const k = r.keys as Record<string, unknown>;
    const used = new Set<string>();
    for (const { id } of ACTIONS) {
      const code = k[id];
      if (typeof code === 'string' && /^[A-Za-z0-9]{2,20}$/.test(code) && !isReserved(code) && !used.has(code)) s.keys[id] = code;
      used.add(s.keys[id]);
    }
    // Hikâye/Gezme bir hikâye tuşuna düşmüşse (elle düzenlenmiş kayıt) varsayılanına döner
    if (STORY_KEYS.has(s.keys.mod)) s.keys.mod = DEFAULT_KEYS.mod;
    // Elle bozulmuş kayıtta iki eylem aynı tuşa düşerse tümünü varsayılana al
    if (new Set(Object.values(s.keys)).size !== ACTIONS.length) s.keys = { ...DEFAULT_KEYS };
  }
  return s;
}

export function saveSettings(s: Settings): void {
  try {
    localStorage.setItem(KEY, JSON.stringify(s));
  } catch {
    // Gizli sekme / dolu depolama: ayar bu oturumda geçerli kalır
  }
}

// Klavye düzeni biliniyorsa (Chrome/Edge) tuşun üstündeki harf gösterilir: Türkçe Q'da Semicolon → Ş
let layout: Map<string, string> | null = null;
// Türkçe düzende i → İ, ı → I; diğer düzenlerde (ABD, Almanca...) i → I
let layoutTr = false;
export async function loadKeyLayout(): Promise<void> {
  const kb = (navigator as Navigator & { keyboard?: { getLayoutMap?: () => Promise<Map<string, string>> } }).keyboard;
  try {
    layout = (await kb?.getLayoutMap?.()) ?? null;
  } catch {
    layout = null;
  }
  layoutTr = !!layout && [...layout.values()].includes('ı');
}

const NAMES: Record<string, string> = {
  Space: 'Boşluk',
  ShiftLeft: 'Sol Shift',
  ShiftRight: 'Sağ Shift',
  ControlLeft: 'Sol Ctrl',
  ControlRight: 'Sağ Ctrl',
  AltLeft: 'Sol Alt',
  AltRight: 'Sağ Alt',
  Enter: 'Enter',
  Backspace: 'Geri Sil',
  CapsLock: 'Caps Lock',
  ArrowUp: 'Yukarı Ok',
  ArrowDown: 'Aşağı Ok',
  ArrowLeft: 'Sol Ok',
  ArrowRight: 'Sağ Ok',
  Escape: 'Esc',
  Tab: 'Tab',
};

/** Fiziksel tuş kodunu okunur ada çevirir (KeyW → W, ShiftLeft → Sol Shift). */
export function keyName(code: string): string {
  if (NAMES[code]) return NAMES[code];
  const ch = layout?.get(code);
  if (ch && ch.trim()) return layoutTr ? ch.toLocaleUpperCase('tr') : ch.toUpperCase();
  if (code.startsWith('Key')) return code.slice(3);
  if (code.startsWith('Digit')) return code.slice(5);
  if (code.startsWith('Numpad')) return 'Num ' + code.slice(6);
  return code;
}
