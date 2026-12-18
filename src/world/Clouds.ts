import * as THREE from 'three';
import { seededRandom } from '../util';

const rand = seededRandom(4242);

/** Kabarık bir bulut dokusu: üst üste binen yumuşak daireler. */
function cloudTexture(seed: number): THREE.CanvasTexture {
  const r = seededRandom(seed);
  const w = 512;
  const h = 256;
  const c = document.createElement('canvas');
  c.width = w;
  c.height = h;
  const ctx = c.getContext('2d')!;
  const puffs = 14 + Math.floor(r() * 8);
  for (let i = 0; i < puffs; i++) {
    const t = i / (puffs - 1);
    const x = w * (0.18 + t * 0.64) + (r() - 0.5) * 60;
    // Ortası daha yüksek, kenarları alçak: kümülüs biçimi
    const y = h * (0.62 - Math.sin(t * Math.PI) * 0.22) + (r() - 0.5) * 20;
    const rad = 45 + Math.sin(t * Math.PI) * 55 + r() * 25;
    const g = ctx.createRadialGradient(x, y, rad * 0.1, x, y, rad);
    g.addColorStop(0, 'rgba(255,255,255,0.55)');
    g.addColorStop(0.6, 'rgba(245,245,248,0.28)');
    g.addColorStop(1, 'rgba(235,238,245,0)');
    ctx.fillStyle = g;
    ctx.beginPath();
    ctx.arc(x, y, rad, 0, Math.PI * 2);
    ctx.fill();
  }
  // Alt kenarı hafifçe gölgelendir (hacim hissi)
  const shade = ctx.createLinearGradient(0, h * 0.45, 0, h);
  shade.addColorStop(0, 'rgba(0,0,0,0)');
  shade.addColorStop(1, 'rgba(70,80,100,0.35)');
  ctx.globalCompositeOperation = 'source-atop';
  ctx.fillStyle = shade;
  ctx.fillRect(0, 0, w, h);
  const tex = new THREE.CanvasTexture(c);
  tex.colorSpace = THREE.SRGBColorSpace;
  return tex;
}

/**
 * Gökyüzündeki bulutlar: uzakta, rüzgârla yavaşça kayan billboard'lar.
 * Rengini güneşten alır: öğlen beyaz, gün doğumu ve batımında turuncu-pembe, gece koyu.
 */
export class Clouds {
  readonly group = new THREE.Group();
  private readonly mats: THREE.SpriteMaterial[] = [];
  private readonly color = new THREE.Color();
  private readonly white = new THREE.Color(0xffffff);
  private readonly nightColor = new THREE.Color(0x2a3042);

  constructor(count = 48) {
    const textures = [11, 23, 37, 41, 53].map(cloudTexture);
    for (let i = 0; i < count; i++) {
      const mat = new THREE.SpriteMaterial({ map: textures[i % textures.length], transparent: true, depthWrite: false, fog: false });
      const s = new THREE.Sprite(mat);
      const a = rand() * Math.PI * 2;
      const r = 1400 + rand() * 1900;
      const width = 500 + rand() * 700;
      s.position.set(Math.cos(a) * r, 380 + rand() * 520, Math.sin(a) * r);
      s.scale.set(width, width * (0.36 + rand() * 0.14), 1);
      s.renderOrder = -1;
      this.group.add(s);
      this.mats.push(mat);
    }
  }

  /** sunElevation: derece; keyColor: güneş/ay ışığının rengi. */
  update(dt: number, sunElevation: number, keyColor: number): void {
    // Rüzgâr: bulutlar çok yavaşça döner
    this.group.rotation.y += dt * 0.0035;

    const sunset = sunElevation > 0 ? THREE.MathUtils.clamp(1 - sunElevation / 14, 0, 1) : 1;
    const night = THREE.MathUtils.clamp(-sunElevation / 6, 0, 1);
    this.color.copy(this.white).lerp(new THREE.Color(keyColor), sunset * 0.65);
    this.color.lerp(this.nightColor, night);
    const opacity = THREE.MathUtils.lerp(0.9, 0.4, night);
    for (const m of this.mats) {
      m.color.copy(this.color);
      m.opacity = opacity;
    }
  }
}
