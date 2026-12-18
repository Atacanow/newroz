import * as THREE from 'three';
import { seededRandom } from '../util';
import { heightToNormal } from './textures';

/**
 * Surlardaki taş kabartmalar ve kitabeler. Her desen bir canvas'a yükseklik haritası
 * (açık = kabarık) olarak çizilir; renk ve normal haritası buradan üretilir, böylece
 * güneş ışığında gerçek oyma gibi gölgelenir.
 *
 * Desenler stilizedir: Evli Beden ve Yedi Kardeş burçlarındaki kartal ve aslan
 * kabartmalarından esinlenilmiştir. Kitabe kuşakları kûfî tarzı bir süslemedir;
 * gerçek bir yazıtın metni değildir.
 */

type Draw = (ctx: CanvasRenderingContext2D, w: number, h: number) => void;

function reliefMaterial(w: number, h: number, draw: Draw, base: THREE.Color, strength: number, seed: number): THREE.MeshStandardMaterial {
  const hc = document.createElement('canvas');
  hc.width = w;
  hc.height = h;
  const hctx = hc.getContext('2d', { willReadFrequently: true })!;
  hctx.fillStyle = '#000';
  hctx.fillRect(0, 0, w, h);
  hctx.filter = 'blur(2px)';
  draw(hctx, w, h);
  hctx.filter = 'none';
  const height = hctx.getImageData(0, 0, w, h);

  // Renk: taşın kendi tonu + kabarık yerler hafif açık, oyuk yerler koyu, aşınma lekeleri
  const rnd = seededRandom(seed);
  const cc = document.createElement('canvas');
  cc.width = w;
  cc.height = h;
  const cctx = cc.getContext('2d')!;
  const col = cctx.createImageData(w, h);
  for (let i = 0; i < w * h; i++) {
    const v = height.data[i * 4] / 255;
    const grain = 0.9 + rnd() * 0.18;
    const k = (0.72 + v * 0.38) * grain;
    col.data[i * 4] = Math.min(255, base.r * 255 * k);
    col.data[i * 4 + 1] = Math.min(255, base.g * 255 * k);
    col.data[i * 4 + 2] = Math.min(255, base.b * 255 * k);
    col.data[i * 4 + 3] = 255;
  }
  cctx.putImageData(col, 0, 0);

  const nc = document.createElement('canvas');
  nc.width = w;
  nc.height = h;
  nc.getContext('2d')!.putImageData(heightToNormal(height, strength), 0, 0);

  const map = new THREE.CanvasTexture(cc);
  map.colorSpace = THREE.SRGBColorSpace;
  map.anisotropy = 8;
  const normalMap = new THREE.CanvasTexture(nc);
  normalMap.anisotropy = 8;
  return new THREE.MeshStandardMaterial({ map, normalMap, normalScale: new THREE.Vector2(1.6, 1.6), roughness: 0.9 });
}

function frame(ctx: CanvasRenderingContext2D, w: number, h: number): void {
  ctx.strokeStyle = '#bbb';
  ctx.lineWidth = Math.min(w, h) * 0.05;
  ctx.strokeRect(ctx.lineWidth, ctx.lineWidth, w - ctx.lineWidth * 2, h - ctx.lineWidth * 2);
}

/** Çift başlı kartal (Artuklu kabartmalarında sık görülen motif). */
const kartal: Draw = (ctx, w, h) => {
  frame(ctx, w, h);
  const cx = w / 2;
  ctx.fillStyle = '#fff';
  ctx.strokeStyle = '#fff';
  // Kanatlar: tüy dizileri
  for (const s of [-1, 1]) {
    for (let k = 0; k < 6; k++) {
      ctx.beginPath();
      const y0 = h * (0.34 + k * 0.07);
      ctx.moveTo(cx + s * w * 0.06, y0);
      ctx.quadraticCurveTo(cx + s * w * (0.22 + k * 0.02), y0 - h * 0.12, cx + s * w * (0.42 - k * 0.025), y0 + h * 0.02);
      ctx.lineTo(cx + s * w * (0.38 - k * 0.025), y0 + h * 0.06);
      ctx.quadraticCurveTo(cx + s * w * 0.2, y0 - h * 0.02, cx + s * w * 0.06, y0 + h * 0.05);
      ctx.closePath();
      ctx.globalAlpha = 0.75 + k * 0.04;
      ctx.fill();
    }
  }
  ctx.globalAlpha = 1;
  // Gövde ve kuyruk yelpazesi
  ctx.beginPath();
  ctx.ellipse(cx, h * 0.52, w * 0.07, h * 0.2, 0, 0, Math.PI * 2);
  ctx.fill();
  for (let k = -2; k <= 2; k++) {
    ctx.beginPath();
    ctx.moveTo(cx, h * 0.66);
    ctx.lineTo(cx + k * w * 0.04 - w * 0.02, h * 0.86);
    ctx.lineTo(cx + k * w * 0.04 + w * 0.02, h * 0.86);
    ctx.closePath();
    ctx.fill();
  }
  // İki boyun ve iki baş (gagalar dışa bakar)
  ctx.lineWidth = w * 0.035;
  ctx.lineCap = 'round';
  for (const s of [-1, 1]) {
    ctx.beginPath();
    ctx.moveTo(cx, h * 0.36);
    ctx.quadraticCurveTo(cx + s * w * 0.02, h * 0.2, cx + s * w * 0.09, h * 0.16);
    ctx.stroke();
    ctx.beginPath();
    ctx.arc(cx + s * w * 0.1, h * 0.15, w * 0.035, 0, Math.PI * 2);
    ctx.fill();
    ctx.beginPath();
    ctx.moveTo(cx + s * w * 0.13, h * 0.14);
    ctx.lineTo(cx + s * w * 0.17, h * 0.16);
    ctx.lineTo(cx + s * w * 0.13, h * 0.17);
    ctx.fill();
  }
  // Pençeler
  for (const s of [-1, 1]) {
    ctx.beginPath();
    ctx.moveTo(cx + s * w * 0.04, h * 0.68);
    ctx.lineTo(cx + s * w * 0.09, h * 0.78);
    ctx.stroke();
  }
};

/** Yürüyen aslan (profil). */
const aslan: Draw = (ctx, w, h) => {
  frame(ctx, w, h);
  ctx.fillStyle = '#fff';
  ctx.strokeStyle = '#fff';
  ctx.lineCap = 'round';
  // Gövde
  ctx.beginPath();
  ctx.ellipse(w * 0.5, h * 0.52, w * 0.24, h * 0.14, 0, 0, Math.PI * 2);
  ctx.fill();
  // Yele ve baş
  ctx.beginPath();
  ctx.arc(w * 0.27, h * 0.42, h * 0.15, 0, Math.PI * 2);
  ctx.fill();
  ctx.globalAlpha = 0.8;
  for (let k = 0; k < 9; k++) {
    const a = -Math.PI * 0.9 + k * 0.32;
    ctx.beginPath();
    ctx.moveTo(w * 0.27 + Math.cos(a) * h * 0.12, h * 0.42 + Math.sin(a) * h * 0.12);
    ctx.lineTo(w * 0.27 + Math.cos(a) * h * 0.21, h * 0.42 + Math.sin(a) * h * 0.21);
    ctx.lineWidth = h * 0.04;
    ctx.stroke();
  }
  ctx.globalAlpha = 1;
  ctx.beginPath();
  ctx.ellipse(w * 0.17, h * 0.45, w * 0.06, h * 0.07, 0, 0, Math.PI * 2);
  ctx.fill();
  // Bacaklar (yürüyüş adımı)
  ctx.lineWidth = w * 0.045;
  for (const [x, dx] of [[0.33, -0.03], [0.4, 0.03], [0.6, -0.02], [0.68, 0.04]]) {
    ctx.beginPath();
    ctx.moveTo(w * x, h * 0.58);
    ctx.lineTo(w * (x + dx), h * 0.82);
    ctx.stroke();
  }
  // Kuyruk (yukarı kıvrık, ucunda püskül)
  ctx.lineWidth = w * 0.02;
  ctx.beginPath();
  ctx.moveTo(w * 0.73, h * 0.48);
  ctx.bezierCurveTo(w * 0.86, h * 0.5, w * 0.84, h * 0.24, w * 0.78, h * 0.26);
  ctx.stroke();
  ctx.beginPath();
  ctx.arc(w * 0.78, h * 0.26, w * 0.025, 0, Math.PI * 2);
  ctx.fill();
};

/** Kûfî tarzı kitabe süslemesi (yatay tekrar eden kuşak). */
const kufi: Draw = (ctx, w, h) => {
  const r = seededRandom(77);
  ctx.fillStyle = '#fff';
  ctx.fillRect(0, h * 0.06, w, h * 0.05);
  ctx.fillRect(0, h * 0.89, w, h * 0.05);
  ctx.lineWidth = h * 0.07;
  ctx.strokeStyle = '#fff';
  ctx.lineCap = 'square';
  const base = h * 0.78;
  let x = w * 0.02;
  while (x < w * 0.98) {
    const kind = Math.floor(r() * 5);
    ctx.beginPath();
    if (kind === 0) {
      // Uzun dikey harf, tepesinde çatal (kûfî "elif" ve "lam" benzeri)
      ctx.moveTo(x, base);
      ctx.lineTo(x, h * 0.2);
      ctx.moveTo(x - h * 0.06, h * 0.24);
      ctx.lineTo(x + h * 0.06, h * 0.16);
      x += h * 0.18;
    } else if (kind === 1) {
      // Kısa dişli harf
      ctx.moveTo(x, base);
      ctx.lineTo(x, h * 0.55);
      ctx.lineTo(x + h * 0.14, h * 0.55);
      ctx.lineTo(x + h * 0.14, base);
      x += h * 0.24;
    } else if (kind === 2) {
      // Kapalı göz (mim, vav benzeri)
      ctx.rect(x, h * 0.5, h * 0.16, h * 0.16);
      x += h * 0.26;
    } else if (kind === 3) {
      // Örgülü uzantı (kûfî süslemenin düğümü)
      ctx.moveTo(x, base);
      ctx.lineTo(x, h * 0.3);
      ctx.lineTo(x + h * 0.2, h * 0.3);
      ctx.lineTo(x + h * 0.2, h * 0.5);
      ctx.lineTo(x + h * 0.08, h * 0.5);
      x += h * 0.3;
    } else {
      // Taban çizgisi uzaması
      ctx.moveTo(x, base);
      ctx.lineTo(x + h * 0.3, base);
      x += h * 0.36;
    }
    ctx.stroke();
  }
  ctx.fillRect(0, base, w, h * 0.06);
};

let cache: { kartal: THREE.MeshStandardMaterial; aslan: THREE.MeshStandardMaterial; kitabe: THREE.MeshStandardMaterial; kitabeKusak: THREE.MeshStandardMaterial } | null = null;

/** Kabartma ve kitabe malzemeleri (bir kez üretilir). */
export function kabartmaMalzemeleri() {
  if (cache) return cache;
  const bazalt = new THREE.Color(0x6e6a66);
  const kirec = new THREE.Color(0xe8dfcf);
  const kitabeKusak = reliefMaterial(1024, 128, kufi, kirec, 4, 3);
  kitabeKusak.map!.wrapS = kitabeKusak.normalMap!.wrapS = THREE.RepeatWrapping;
  cache = {
    kartal: reliefMaterial(512, 384, kartal, bazalt, 5, 1),
    aslan: reliefMaterial(512, 320, aslan, bazalt, 5, 2),
    kitabe: reliefMaterial(512, 128, kufi, kirec, 4, 4),
    kitabeKusak,
  };
  return cache;
}
