import * as THREE from 'three';
import { closestOnSegment, seededRandom } from '../util';
import { StaticBatch } from './batch';
import { BRIDGE_Z, gatePos, P } from './layout';
import type { Materials } from './materials';

/**
 * Hevsel Bahçeleri: surlarla Dicle arasındaki vadi tabanında parsel parsel bostanlar,
 * aralarından akan sulama arkları ve Yeni Kapı'dan On Gözlü Köprü'ye inen toprak yol.
 */

interface Ground {
  heightAt: (x: number, z: number) => number;
  riverDist: (x: number, z: number) => number;
}

interface Parcel {
  x: number;
  z: number;
  w: number;
  d: number;
  /** 0: sebze sıraları, 1: yeni sürülmüş (boş), 2: uzun fideler */
  kind: number;
}

const PARCEL_W = 15;
const PARCEL_D = 11;
const GAP = 2;
/** Vadi tabanından köprü sırtına çıkan setin uzunluğu */
const RAMP_RUN = 24;

export interface HevselPlan {
  parcels: Parcel[];
  road: THREE.Vector2[];
  /** Ağaç bu noktaya dikilebilir mi? (bostan ya da yol üstünde değilse) */
  free: (x: number, z: number) => boolean;
}

function distToPolyline(x: number, z: number, pts: THREE.Vector2[]): number {
  let best = Infinity;
  for (let i = 0; i < pts.length - 1; i++) {
    best = Math.min(best, closestOnSegment(x, z, pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y).d);
  }
  return best;
}

/** Yolun ve bostanların yerleşimi (ağaçlar dikilmeden önce hesaplanır). */
export function planHevsel(g: Ground, bridgeX: number, bridgeSpan: number): HevselPlan {
  const rand = seededRandom(31);
  const gate = gatePos('yeniKapi');
  const bridgeWest = bridgeX - bridgeSpan / 2;
  // Yeni Kapı → yamaçtan iniş → vadi tabanı boyunca güneye → köprünün batı ayağı
  const curve = new THREE.CatmullRomCurve3(
    [
      [gate.x + 6, gate.z + 1],
      [gate.x + 45, gate.z + 4],
      [gate.x + 92, gate.z + 22],
      [gate.x + 106, gate.z + 110],
      [gate.x + 104, 250],
      [gate.x + 106, 355],
      [bridgeWest - RAMP_RUN - 12, BRIDGE_Z - 6],
      [bridgeWest - RAMP_RUN + 1, BRIDGE_Z],
    ].map(([x, z]) => new THREE.Vector3(x, 0, z)),
    false,
    'centripetal',
  );
  const road = curve.getSpacedPoints(160).map((p) => new THREE.Vector2(p.x, p.z));

  const parcels: Parcel[] = [];
  for (let z = -300; z < 390; z += PARCEL_D + GAP) {
    for (let x = 240; x < 380; x += PARCEL_W + GAP) {
      const cx = x + PARCEL_W / 2;
      const cz = z + PARCEL_D / 2;
      const corners = [
        [x, z],
        [x + PARCEL_W, z],
        [x, z + PARCEL_D],
        [x + PARCEL_W, z + PARCEL_D],
      ];
      const ok = corners.every(([px, pz]) => {
        const d = g.riverDist(px, pz);
        return d > 38 && d < 104 && g.heightAt(px, pz) < -12.6;
      });
      if (!ok) continue;
      if (distToPolyline(cx, cz, road) < PARCEL_W / 2 + 5) continue;
      if (Math.hypot(cx - P.gaziKosku.x, cz - P.gaziKosku.z) < 34) continue;
      if (Math.abs(cz - BRIDGE_Z) < 18) continue;
      // Bazı parseller dut ve kavak bahçesi olarak kalsın
      if (rand() < 0.22) continue;
      const r = rand();
      parcels.push({ x: cx, z: cz, w: PARCEL_W, d: PARCEL_D, kind: r < 0.6 ? 0 : r < 0.8 ? 1 : 2 });
    }
  }

  const free = (x: number, z: number) => {
    if (distToPolyline(x, z, road) < 5) return false;
    for (const p of parcels) {
      if (Math.abs(x - p.x) < p.w / 2 + 1.5 && Math.abs(z - p.z) < p.d / 2 + 1.5) return false;
    }
    return true;
  };
  return { parcels, road, free };
}

/** Araziye oturan şerit (yol, ark). Noktalar boyunca her ~2 m'de bir kesit alır. */
function ribbon(g: Ground, pts: THREE.Vector2[], width: number, lift: number): THREE.BufferGeometry {
  const pos: number[] = [];
  const uv: number[] = [];
  const idx: number[] = [];
  let len = 0;
  for (let i = 0; i < pts.length; i++) {
    const a = pts[Math.max(0, i - 1)];
    const b = pts[Math.min(pts.length - 1, i + 1)];
    const t = new THREE.Vector2(b.x - a.x, b.y - a.y).normalize();
    const n = new THREE.Vector2(-t.y, t.x);
    if (i > 0) len += pts[i].distanceTo(pts[i - 1]);
    for (const s of [-1, 1]) {
      const x = pts[i].x + n.x * s * width * 0.5;
      const z = pts[i].y + n.y * s * width * 0.5;
      pos.push(x, g.heightAt(x, z) + lift, z);
      uv.push(s < 0 ? 0 : 1, len / width);
    }
    if (i > 0) {
      const k = i * 2;
      idx.push(k - 2, k, k - 1, k - 1, k, k + 1);
    }
  }
  const geo = new THREE.BufferGeometry();
  geo.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  geo.setAttribute('uv', new THREE.Float32BufferAttribute(uv, 2));
  geo.setIndex(idx);
  geo.computeVertexNormals();
  // Yüzün yukarı baktığından emin ol
  const nrm = geo.getAttribute('normal');
  if (nrm.count && nrm.getY(0) < 0) {
    for (let i = 0; i < idx.length; i += 3) [idx[i + 1], idx[i + 2]] = [idx[i + 2], idx[i + 1]];
    geo.setIndex(idx);
    geo.computeVertexNormals();
  }
  return geo;
}

/** Düz bir çizgiyi ~2 m aralıklı noktalara böler. */
function line(ax: number, az: number, bx: number, bz: number): THREE.Vector2[] {
  const n = Math.max(1, Math.ceil(Math.hypot(bx - ax, bz - az) / 2));
  return Array.from({ length: n + 1 }, (_, i) => new THREE.Vector2(ax + ((bx - ax) * i) / n, az + ((bz - az) * i) / n));
}

/** Parsel toprağı: araziye oturan, hafif kabarık sürülmüş yüzey. */
function plot(g: Ground, p: Parcel): THREE.BufferGeometry {
  const geo = new THREE.PlaneGeometry(p.w, p.d, 6, 4).rotateX(-Math.PI / 2);
  const pos = geo.getAttribute('position');
  for (let i = 0; i < pos.count; i++) {
    const x = pos.getX(i) + p.x;
    const z = pos.getZ(i) + p.z;
    pos.setXYZ(i, x, g.heightAt(x, z) + 0.1, z);
  }
  geo.computeVertexNormals();
  return geo;
}

export function buildHevsel(
  root: THREE.Object3D,
  M: Materials,
  g: Ground,
  plan: HevselPlan,
  bridgeWestX: number,
  bridgeDeckY: number,
): void {
  const rand = seededRandom(32);
  const batch = new StaticBatch();

  const soil = new THREE.MeshStandardMaterial({ color: 0x5c4330, roughness: 1, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2 });
  const soilFresh = new THREE.MeshStandardMaterial({ color: 0x4a3526, roughness: 1, polygonOffset: true, polygonOffsetFactor: -2, polygonOffsetUnits: -2 });
  const roadMat = new THREE.MeshStandardMaterial({ color: 0xb09670, roughness: 1, polygonOffset: true, polygonOffsetFactor: -3, polygonOffsetUnits: -3 });
  const ark = M.su.clone();
  ark.polygonOffset = true;
  ark.polygonOffsetFactor = -4;
  ark.polygonOffsetUnits = -4;

  // --- Yol ---
  batch.add(ribbon(g, plan.road, 4.6, 0.12), roadMat, { uv: null, cast: false });
  // Köprünün batı ayağına çıkan bazalt set (vadi tabanından köprü sırtına)
  const footX = bridgeWestX - RAMP_RUN;
  const groundY = Math.min(g.heightAt(footX, BRIDGE_Z), g.heightAt(bridgeWestX, BRIDGE_Z));
  const rise = bridgeDeckY - groundY;
  const wedge = new THREE.Shape([
    new THREE.Vector2(0, -1.5),
    new THREE.Vector2(RAMP_RUN + 1, -1.5),
    new THREE.Vector2(RAMP_RUN + 1, rise),
    new THREE.Vector2(0, 0),
  ]);
  const setGeo = new THREE.ExtrudeGeometry(wedge, { depth: 6.4, bevelEnabled: false }).translate(0, 0, -3.2);
  batch.add(setGeo, M.bazalt, { pos: [footX, groundY, BRIDGE_Z], uv: 6 });
  const slope = Math.atan2(rise, RAMP_RUN);
  batch.add(new THREE.BoxGeometry(Math.hypot(RAMP_RUN, rise), 0.2, 4.6), roadMat, {
    pos: [footX + RAMP_RUN / 2, groundY + rise / 2 + 0.12, BRIDGE_Z],
    rot: new THREE.Euler(0, 0, slope),
    uv: null,
    cast: false,
  });

  // --- Bostanlar ve arklar ---
  const plants: { m: THREE.Matrix4; c: THREE.Color }[] = [];
  const m4 = new THREE.Matrix4();
  const q = new THREE.Quaternion();
  for (const p of plan.parcels) {
    batch.add(plot(g, p), p.kind === 1 ? soilFresh : soil, { uv: null, cast: false });
    // Parselin kuzey kenarından geçen ark
    const zA = p.z - p.d / 2 - GAP / 2;
    batch.add(ribbon(g, line(p.x - p.w / 2 - GAP / 2, zA, p.x + p.w / 2 + GAP / 2, zA), 0.8, 0.14), ark, { uv: null, cast: false });
    if (p.kind === 1) continue;
    // Sebze sıraları (doğu-batı yönünde, arktan su alacak şekilde)
    const tall = p.kind === 2;
    const hue = tall ? 0.24 : 0.27 + rand() * 0.06;
    for (let rz = -p.d / 2 + 0.9; rz < p.d / 2 - 0.5; rz += tall ? 1.6 : 1.1) {
      for (let rx = -p.w / 2 + 0.6; rx < p.w / 2 - 0.4; rx += tall ? 0.7 : 0.85) {
        const x = p.x + rx + (rand() - 0.5) * 0.15;
        const z = p.z + rz + (rand() - 0.5) * 0.15;
        const s = (tall ? 0.9 : 0.55) * (0.75 + rand() * 0.5);
        q.setFromAxisAngle(new THREE.Vector3(0, 1, 0), rand() * Math.PI);
        const sc = tall ? new THREE.Vector3(0.35 * s, 1.6 * s, 0.35 * s) : new THREE.Vector3(s, 0.6 * s, s);
        m4.compose(new THREE.Vector3(x, g.heightAt(x, z) + 0.1 + sc.y * 0.5, z), q, sc);
        plants.push({ m: m4.clone(), c: new THREE.Color().setHSL(hue + (rand() - 0.5) * 0.03, 0.45 + rand() * 0.2, 0.2 + rand() * 0.1) });
      }
    }
  }

  // Ana ark: yamacın eteğinden kuzeyden güneye akar, yan arkları besler
  if (plan.parcels.length) {
    const xs = plan.parcels.map((p) => p.x - p.w / 2);
    const zs = plan.parcels.map((p) => p.z);
    const zMin = Math.min(...zs) - PARCEL_D;
    const zMax = Math.max(...zs) + PARCEL_D;
    const pts: THREE.Vector2[] = [];
    for (let z = zMin; z <= zMax; z += 2) {
      // O enlemdeki en batıdaki parselin önünden geçsin
      let west = Infinity;
      plan.parcels.forEach((p, i) => {
        if (Math.abs(p.z - z) < PARCEL_D) west = Math.min(west, xs[i]);
      });
      if (west === Infinity) {
        // Bostan olmayan yerde ark kesilir
        if (pts.length > 1) batch.add(ribbon(g, pts, 1.2, 0.15), ark, { uv: null, cast: false });
        pts.length = 0;
        continue;
      }
      pts.push(new THREE.Vector2(west - GAP / 2, z));
    }
    if (pts.length > 1) batch.add(ribbon(g, pts, 1.2, 0.15), ark, { uv: null, cast: false });
  }

  batch.build(root);

  const plantGeo = new THREE.IcosahedronGeometry(0.5, 0);
  const plantMat = new THREE.MeshStandardMaterial({ color: 0xffffff, roughness: 0.9, flatShading: true });
  const inst = new THREE.InstancedMesh(plantGeo, plantMat, plants.length);
  plants.forEach((p, i) => {
    inst.setMatrixAt(i, p.m);
    inst.setColorAt(i, p.c);
  });
  inst.receiveShadow = true;
  root.add(inst);
}
