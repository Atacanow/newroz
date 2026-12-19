import type * as THREE from 'three';
import type { Cast } from '../characters/Cast';
import { pointInPolygon } from '../util';
import { OUTER_WALL } from '../world/layout';
import type { AudioSys } from './Audio';

/** Adımın duyulduğu en uzak mesafe (kameradan, m). */
const STEP_HEAR = 40;
/** Halkın uğultusunun duyulduğu en uzak mesafe (m). */
const CROWD_HEAR = 28;

/**
 * Kawa'nın adım seslerini ve halkın kalabalık uğultusunu bağlar.
 * Sur içi taş, dışarısı (Hevsel, ova) toprak sesi verir. Dönen fonksiyon her karede çağrılır.
 */
export function bindAmbience(audio: AudioSys, cast: Cast, listener: () => THREE.Vector3): (dt: number) => void {
  const kawa = cast.kawa;
  kawa.onStep = (speed) => {
    const p = kawa.position;
    const d = p.distanceTo(listener());
    if (d > STEP_HEAR) return;
    const zemin = pointInPolygon(p.x, p.z, OUTER_WALL) ? 'tas' : 'toprak';
    // Yürüyüş ~2.5 m/sn, koşu ~6 m/sn
    const run = Math.min(1, Math.max(0, (speed - 3) / 3));
    audio.step(zemin, 1 - d / STEP_HEAR, run);
  };

  let t = 0;
  return (dt) => {
    // Her karede değil, saniyede beş kez yeterli
    t += dt;
    if (t < 0.2) return;
    t = 0;
    const at = listener();
    let sum = 0;
    let cheer = 0;
    for (const p of cast.people) {
      if (!p.alive || !p.root.visible) continue;
      const d = p.position.distanceTo(at);
      if (d >= CROWD_HEAR) continue;
      const w = 1 - d / CROWD_HEAR;
      sum += w;
      cheer = Math.max(cheer, p.cheer * w);
    }
    // Üç dört kişi yakındaysa uğultu tam duyulur; Newroz sevincinde daha coşkulu
    audio.setCrowd(Math.min(1, sum / 3.5) * (1 + cheer * 0.6));
  };
}
