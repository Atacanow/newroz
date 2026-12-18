/**
 * Gezme modu kaydı (localStorage). Biçim değişirse SAVE_VERSION artırılır;
 * eski sürümdeki kayıtlar yok sayılır, oyun bozulmaz.
 */
export const SAVE_KEY = 'newroz-kayit';
export const SAVE_VERSION = 1;

export interface ExploreSave {
  v: typeof SAVE_VERSION;
  /** Sıradaki görevin indisi (tamamlanan görev sayısı). */
  mission: number;
  /** Haritadan elle seçilen hedef (yoksa null). */
  manual: string | null;
  /** Kawa'nın konumu [x, y, z]. */
  pos: [number, number, number];
  /** Kawa'nın baktığı yön (radyan). */
  yaw: number;
  /** Kameranın yatay açısı (radyan). */
  camAz: number;
  /** Kaydın zamanı (ms). */
  time: number;
}

const isNum = (n: unknown): n is number => typeof n === 'number' && Number.isFinite(n);

/** Kaydı okur; yoksa, bozuksa ya da sürümü eskiyse null döner. */
export function loadSave(): ExploreSave | null {
  try {
    const raw = localStorage.getItem(SAVE_KEY);
    if (!raw) return null;
    const d = JSON.parse(raw) as Partial<ExploreSave>;
    if (d.v !== SAVE_VERSION) return null;
    if (!isNum(d.mission) || d.mission < 0) return null;
    if (!Array.isArray(d.pos) || d.pos.length !== 3 || !d.pos.every(isNum)) return null;
    if (!isNum(d.yaw) || !isNum(d.camAz)) return null;
    return {
      v: SAVE_VERSION,
      mission: Math.floor(d.mission),
      manual: typeof d.manual === 'string' ? d.manual : null,
      pos: d.pos as [number, number, number],
      yaw: d.yaw,
      camAz: d.camAz,
      time: isNum(d.time) ? d.time : 0,
    };
  } catch {
    return null;
  }
}

export function writeSave(data: ExploreSave): void {
  try {
    localStorage.setItem(SAVE_KEY, JSON.stringify(data));
  } catch {
    // Gizli sekme ya da dolu depolama: kayıt olmadan oynamaya devam
  }
}

export function clearSave(): void {
  try {
    localStorage.removeItem(SAVE_KEY);
  } catch {
    // yok say
  }
}
