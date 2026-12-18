import * as THREE from 'three';
import { sstep } from '../util';
import { StaticBatch } from './batch';
import type { Colliders } from './Colliders';
import type { Materials } from './materials';

/**
 * El-Cezerî'nin Fil Saati. El-Cezerî, Artuklu sarayında (Amid / Diyarbakır) çalıştı ve
 * makineler kitabını 1206'da burada tamamladı; Fil Saati o kitaptaki en ünlü düzenektir.
 *
 * Oyundaki düzenek kitaptaki çizimden esinlenmiş stilize bir modeldir:
 * fil, sırtında köşk, köşkte dönen kâtip (dakika göstergesi), tepede kuşlar,
 * iki yanda yılanlar (ejderhalar), fil boynunda sürücü. Her yarım saatte (oyunda 30 sn'de)
 * tepedeki kuşun gagasından bir bilye düşer, yılanın ağzına girer; yılan eğilip bilyeyi
 * kaba bırakır, zil çalar, sürücü tokmağını vurur ve tepedeki kuş döner. Ön yüzdeki
 * on iki yuvarlak her çalışta biri yanarak geçen saatleri gösterir.
 */

/** Oyundaki bir "yarım saat" (saniye). */
const PERIOD = 30;
/** Bir çalışın süresi (bilye düşüşü → yılan → zil → geri dönüş). */
const CYCLE = 3.6;
/** Zil sesinin duyulduğu en uzak mesafe (m). */
const HEAR = 120;

interface Serpent {
  pivot: THREE.Group;
  /** Pivot'a göre ağız konumu (yerel). */
  mouth: THREE.Vector3;
}

export class FilSaati {
  readonly group = new THREE.Group();
  /** Zil çaldığında çağrılır; vol: yakınlığa göre 0..1. */
  onChime: ((vol: number) => void) | null = null;

  private readonly scribe = new THREE.Group();
  private readonly bird = new THREE.Group();
  private readonly mahoutArm = new THREE.Group();
  private readonly serpents: Serpent[] = [];
  private readonly ball: THREE.Mesh;
  private readonly falcons: THREE.Vector3[] = [];
  private readonly vases: THREE.Vector3[] = [];
  private readonly roundels: THREE.MeshStandardMaterial[] = [];
  private t = 0;
  private cycle = -1;
  private side = 0;
  private chimed = false;
  private hours = 0;

  constructor(M: Materials, col: Colliders, at: THREE.Vector3, rotY: number) {
    const b = new StaticBatch();
    const fil = new THREE.MeshStandardMaterial({ color: 0x6e6964, roughness: 0.8 });
    const kirmizi = new THREE.MeshStandardMaterial({ color: 0x9b2d24, roughness: 0.7 });
    const lacivert = new THREE.MeshStandardMaterial({ color: 0x1f3a6b, roughness: 0.6 });
    const bronz = new THREE.MeshStandardMaterial({ color: 0xb08440, roughness: 0.35, metalness: 0.8 });
    const ten = new THREE.MeshStandardMaterial({ color: 0xa8774f, roughness: 0.8 });
    const beyaz = new THREE.MeshStandardMaterial({ color: 0xece4d4, roughness: 0.8 });

    const s = (geo: THREE.BufferGeometry, mat: THREE.Material, x: number, y: number, z: number, o: { rot?: THREE.Euler; scale?: [number, number, number] } = {}) =>
      b.add(geo, mat, { pos: [x, y, z], rot: o.rot, scale: o.scale, uv: null });

    // --- Kaide ---
    const P = 0.9;
    s(new THREE.BoxGeometry(7.4, P + 1.5, 4.2), M.bazalt, 0, (P - 1.5) / 2, 0);
    s(new THREE.BoxGeometry(7.6, 0.25, 4.4), M.kirectasi, 0, P, 0);

    // --- Fil (başı +x yönünde) ---
    s(new THREE.SphereGeometry(1, 24, 16), fil, 0, P + 2.35, 0, { scale: [2.05, 1.3, 1.2] });
    for (const lx of [-1.15, 1.1]) for (const lz of [-0.62, 0.62]) s(new THREE.CylinderGeometry(0.4, 0.44, 1.75, 12), fil, lx, P + 0.87, lz);
    for (const lx of [-1.15, 1.1]) for (const lz of [-0.62, 0.62]) s(new THREE.CylinderGeometry(0.47, 0.47, 0.12, 12), beyaz, lx, P + 0.06, lz);
    s(new THREE.SphereGeometry(0.88, 20, 14), fil, 2.05, P + 2.9, 0);
    for (const sz of [-1, 1]) {
      s(new THREE.SphereGeometry(1, 16, 10), fil, 1.75, P + 2.95, sz * 0.78, { scale: [0.12, 0.8, 0.72], rot: new THREE.Euler(sz * 0.25, 0, 0) });
      s(new THREE.ConeGeometry(0.09, 0.85, 8), beyaz, 2.65, P + 2.3, sz * 0.32, { rot: new THREE.Euler(0, 0, -2.2) });
    }
    const trunk = new THREE.CatmullRomCurve3([
      new THREE.Vector3(2.75, P + 2.75, 0),
      new THREE.Vector3(3.15, P + 2.0, 0),
      new THREE.Vector3(3.12, P + 1.1, 0),
      new THREE.Vector3(3.4, P + 0.75, 0),
    ]);
    s(new THREE.TubeGeometry(trunk, 20, 0.2, 10), fil, 0, 0, 0);
    s(new THREE.CylinderGeometry(0.05, 0.08, 1.1, 6), fil, -2.15, P + 2.0, 0, { rot: new THREE.Euler(0, 0, -0.35) });
    // Çul (eğer örtüsü) ve altın kenarı
    s(new THREE.CylinderGeometry(1.42, 1.42, 2.3, 24, 1, true, Math.PI * 0.18, Math.PI * 0.64), kirmizi, 0, P + 3.05, 0, { rot: new THREE.Euler(0, 0, Math.PI / 2) });
    s(new THREE.BoxGeometry(2.4, 0.12, 2.55), M.altin, 0, P + 3.55, 0);

    // --- Köşk (fil sırtında) ---
    const K = P + 3.6;
    s(new THREE.BoxGeometry(2.6, 0.3, 2.0), lacivert, 0, K + 0.15, 0);
    for (const cx of [-1.1, 1.1]) for (const cz of [-0.8, 0.8]) s(new THREE.CylinderGeometry(0.09, 0.09, 2.3, 8), M.altin, cx, K + 1.45, cz);
    s(new THREE.BoxGeometry(2.8, 0.35, 2.2), kirmizi, 0, K + 2.75, 0);
    s(new THREE.BoxGeometry(2.9, 0.1, 2.3), M.altin, 0, K + 2.95, 0);
    // Üst kat: on iki yuvarlaklı saat yüzü ve kubbe
    s(new THREE.BoxGeometry(2.2, 1.3, 1.7), lacivert, 0, K + 3.65, 0);
    s(new THREE.CylinderGeometry(0.75, 0.8, 0.3, 20), M.altin, 0, K + 4.45, 0);
    s(new THREE.SphereGeometry(0.78, 20, 12, 0, Math.PI * 2, 0, Math.PI / 2), M.altin, 0, K + 4.6, 0);
    const disc = new THREE.CircleGeometry(0.13, 16);
    for (let i = 0; i < 12; i++) {
      const a = Math.PI * (0.08 + (i / 11) * 0.84);
      const mat = new THREE.MeshStandardMaterial({ color: 0xf1e6cf, roughness: 0.5, emissive: 0xffb347, emissiveIntensity: 0 });
      this.roundels.push(mat);
      for (const fz of [-1, 1]) {
        const m = new THREE.Mesh(disc, mat);
        m.position.set(-Math.cos(a) * 0.85, K + 3.35 + Math.sin(a) * 0.55, fz * 0.86);
        if (fz < 0) m.rotation.y = Math.PI;
        this.group.add(m);
      }
    }

    // --- Dönen kâtip (köşkün içinde, kalemi dakikaları gösterir) ---
    this.scribe.position.set(0, K + 0.3, 0);
    const seat = new THREE.Mesh(new THREE.CylinderGeometry(0.55, 0.55, 0.08, 20), M.altin);
    const sBody = new THREE.Mesh(new THREE.CylinderGeometry(0.2, 0.32, 0.8, 10), beyaz);
    sBody.position.y = 0.45;
    const sHead = new THREE.Mesh(new THREE.SphereGeometry(0.17, 12, 10), ten);
    sHead.position.y = 1.0;
    const sTurban = new THREE.Mesh(new THREE.SphereGeometry(0.2, 12, 8, 0, Math.PI * 2, 0, Math.PI / 2), beyaz);
    sTurban.position.y = 1.06;
    const pen = new THREE.Mesh(new THREE.CylinderGeometry(0.02, 0.02, 0.6, 5), bronz);
    pen.rotation.z = Math.PI / 2;
    pen.position.set(0.45, 0.55, 0);
    this.scribe.add(seat, sBody, sHead, sTurban, pen);
    this.group.add(this.scribe);

    // --- Sürücü (fil boynunda) ---
    const mh = new THREE.Group();
    mh.position.set(1.55, P + 3.55, 0);
    const mBody = new THREE.Mesh(new THREE.CylinderGeometry(0.2, 0.28, 0.75, 10), kirmizi);
    mBody.position.y = 0.38;
    const mHead = new THREE.Mesh(new THREE.SphereGeometry(0.17, 12, 10), ten);
    mHead.position.y = 0.92;
    const mTurban = new THREE.Mesh(new THREE.SphereGeometry(0.2, 12, 8, 0, Math.PI * 2, 0, Math.PI / 2), beyaz);
    mTurban.position.y = 0.98;
    this.mahoutArm.position.set(0, 0.62, 0.25);
    const arm = new THREE.Mesh(new THREE.CylinderGeometry(0.06, 0.06, 0.5, 6), kirmizi);
    arm.position.set(0.18, 0, 0);
    arm.rotation.z = Math.PI / 2;
    const mallet = new THREE.Mesh(new THREE.CylinderGeometry(0.03, 0.03, 0.55, 6), M.ahsap);
    mallet.position.set(0.42, 0.22, 0);
    const malletHead = new THREE.Mesh(new THREE.BoxGeometry(0.18, 0.12, 0.12), bronz);
    malletHead.position.set(0.42, 0.5, 0);
    this.mahoutArm.add(arm, mallet, malletHead);
    mh.add(mBody, mHead, mTurban, this.mahoutArm);
    this.group.add(mh);

    // --- Tepedeki kuş (Anka) ---
    this.bird.position.set(0, K + 5.45, 0);
    const bBody = new THREE.Mesh(new THREE.SphereGeometry(0.22, 12, 10), M.altin);
    bBody.scale.set(1.6, 1, 1);
    const bHead = new THREE.Mesh(new THREE.SphereGeometry(0.12, 10, 8), M.altin);
    bHead.position.set(0.32, 0.15, 0);
    const bTail = new THREE.Mesh(new THREE.ConeGeometry(0.12, 0.5, 6), M.altin);
    bTail.position.set(-0.4, 0.1, 0);
    bTail.rotation.z = Math.PI / 2 + 0.4;
    this.bird.add(bBody, bHead, bTail);
    for (const wz of [-1, 1]) {
      const w = new THREE.Mesh(new THREE.BoxGeometry(0.35, 0.03, 0.5), M.altin);
      w.position.set(0, 0.12, wz * 0.3);
      w.rotation.x = wz * 0.5;
      this.bird.add(w);
    }
    s(new THREE.CylinderGeometry(0.04, 0.04, 0.4, 6), M.altin, 0, K + 5.15, 0);
    this.group.add(this.bird);

    // --- Şahinler (bilye bırakan), yılanlar ve kaplar (iki yanda) ---
    for (const sz of [-1, 1]) {
      const fz = sz * 0.95;
      const falcon = new THREE.Vector3(0.75, K + 3.05, fz);
      s(new THREE.SphereGeometry(0.16, 10, 8), M.altin, falcon.x - 0.05, falcon.y + 0.12, fz, { scale: [1.5, 1, 1] });
      s(new THREE.ConeGeometry(0.05, 0.16, 6), M.altin, falcon.x + 0.2, falcon.y + 0.08, fz, { rot: new THREE.Euler(0, 0, -Math.PI / 2) });
      this.falcons.push(falcon.clone().add(new THREE.Vector3(0.22, 0, 0)));

      // Yılan: kuyruğu köşk saçağında, başı aşağıda; kuyruk ucundan eğilir
      const pivot = new THREE.Group();
      pivot.position.set(1.15, K + 2.6, sz * 1.25);
      const body = new THREE.CatmullRomCurve3([
        new THREE.Vector3(0, 0, 0),
        new THREE.Vector3(0.35, -0.5, sz * 0.15),
        new THREE.Vector3(0.1, -1.1, sz * 0.25),
        new THREE.Vector3(0.45, -1.55, sz * 0.2),
      ]);
      const tube = new THREE.Mesh(new THREE.TubeGeometry(body, 24, 0.09, 8), lacivert);
      const head = new THREE.Mesh(new THREE.ConeGeometry(0.15, 0.4, 8), M.altin);
      head.position.set(0.6, -1.6, sz * 0.2);
      head.rotation.z = -Math.PI / 2 - 0.4;
      pivot.add(tube, head);
      this.group.add(pivot);
      this.serpents.push({ pivot, mouth: new THREE.Vector3(0.78, -1.62, sz * 0.2) });

      // Bilyenin düştüğü kap (çulun yanında)
      const vase = new THREE.Vector3(1.55, P + 2.2, sz * 1.45);
      s(new THREE.CylinderGeometry(0.22, 0.13, 0.35, 14, 1, true), bronz, vase.x, vase.y, vase.z);
      s(new THREE.TorusGeometry(0.22, 0.03, 6, 16), bronz, vase.x, vase.y + 0.17, vase.z, { rot: new THREE.Euler(Math.PI / 2, 0, 0) });
      s(new THREE.CylinderGeometry(0.03, 0.03, 0.9, 6), bronz, vase.x - 0.25, vase.y + 0.35, vase.z, { rot: new THREE.Euler(0, 0, 0.6) });
      this.vases.push(vase.clone().add(new THREE.Vector3(0, 0.1, 0)));
    }

    this.ball = new THREE.Mesh(new THREE.SphereGeometry(0.075, 12, 8), bronz);
    this.ball.visible = false;
    this.group.add(this.ball);

    // Sabit gövde tek mesh'te birleşir ve gölge atar; küçük hareketli parçalar gölge hesabına girmez
    b.build(this.group);
    this.group.position.copy(at);
    this.group.rotation.y = rotY;
    // Kaide ekseni dünya eksenlerine paralel olduğunda kutu çarpışması yeterli
    col.addBox(at.x, at.z, Math.abs(Math.cos(rotY)) * 7.4 + Math.abs(Math.sin(rotY)) * 4.2, Math.abs(Math.sin(rotY)) * 7.4 + Math.abs(Math.cos(rotY)) * 4.2);
  }

  /** Bir dahaki çalışa kalan süre (sn). */
  get nextChimeIn(): number {
    return PERIOD - (this.t % PERIOD);
  }

  update(dt: number, listener: THREE.Vector3): void {
    this.t += dt;
    // Kâtip saatte bir tur döner (oyunda 2 × PERIOD saniyede)
    this.scribe.rotation.y = -((this.t / (PERIOD * 2)) % 1) * Math.PI * 2;

    const n = Math.floor(this.t / PERIOD);
    const c = this.t - n * PERIOD;
    if (n !== this.cycle) {
      this.cycle = n;
      this.side = n % 2;
      this.chimed = false;
    }
    const sp = this.serpents[this.side];
    // 0–0.7: bilye şahinden yılanın ağzına düşer, 0.7–1.6: yılan eğilir,
    // 1.6–2.0: bilye kaba düşer (zil), 2.0–3.6: yılan geri kalkar
    const tilt = c < 0.7 ? 0 : c < 1.6 ? sstep(0.7, 1.6, c) : c < 2.0 ? 1 : 1 - sstep(2.0, CYCLE, c);
    this.serpents.forEach((s, i) => (s.pivot.rotation.z = i === this.side ? -tilt * 0.55 : 0));
    sp.pivot.updateMatrix();
    const mouth = sp.mouth.clone().applyMatrix4(sp.pivot.matrix);

    this.ball.visible = n > 0 && c < 2.0;
    if (c < 0.7) {
      const k = c / 0.7;
      this.ball.position.lerpVectors(this.falcons[this.side], mouth, k);
      // Yatayda düzgün, düşeyde serbest düşüş gibi hızlanarak
      this.ball.position.y = THREE.MathUtils.lerp(this.falcons[this.side].y, mouth.y, k * k);
    } else if (c < 1.6) {
      this.ball.position.copy(mouth);
    } else if (c < 2.0) {
      const k = (c - 1.6) / 0.4;
      this.ball.position.lerpVectors(mouth, this.vases[this.side], k);
      this.ball.position.y = THREE.MathUtils.lerp(mouth.y, this.vases[this.side].y, k * k);
    }

    if (n > 0 && !this.chimed && c >= 2.0) {
      this.chimed = true;
      this.hours = (this.hours % 12) + 1;
      this.roundels.forEach((m, i) => (m.emissiveIntensity = i < this.hours ? 1.4 : 0));
      const d = listener.distanceTo(this.group.position);
      if (d < HEAR) this.onChime?.(1 - d / HEAR);
    }
    // Zilde sürücü tokmağını vurur, tepedeki kuş bir tur döner
    const hit = c >= 2.0 && c < 2.6 ? Math.sin(((c - 2.0) / 0.6) * Math.PI) : 0;
    this.mahoutArm.rotation.z = -hit * 0.9;
    this.bird.rotation.y = c >= 2.0 && c < 3.2 ? sstep(2.0, 3.2, c) * Math.PI * 2 : 0;
  }
}
