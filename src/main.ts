import * as THREE from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import './style.css';
import { AudioSys } from './audio/Audio';
import { Cast } from './characters/Cast';
import { ExploreMode } from './explore/ExploreMode';
import { Game } from './game/Game';
import { clearSave, loadSave } from './game/save';
import { CHAPTERS, LIGHT_DAY, stageExplore, wander } from './story/chapters';
import { LANDMARKS, landmark } from './story/landmarks';
import { MISSIONS } from './story/missions';
import { StoryDirector, type StoryContext } from './story/StoryDirector';
import { StoryPanel } from './ui/StoryPanel';
import { WorldLabels } from './ui/WorldLabels';
import { P } from './world/layout';
import { heightAt } from './world/Nature';
import { World } from './world/World';

const $ = (id: string) => document.getElementById(id)!;

// --- Kurulum ---
const game = new Game($('scene'));
const world = new World(game.renderer, game.scene, LIGHT_DAY);
const cast = new Cast(world.root);
game.camera.layers.enable(1);
world.sky.key.shadow.camera.layers.enable(1);
cast.all.forEach((a) => {
  if (a !== cast.sahmaran) a.ground = heightAt;
});
const audio = new AudioSys();
const panel = new StoryPanel(CHAPTERS.length);
const ctx: StoryContext = { world, cast, audio, battle: null, t: 0, vars: {}, shake: () => {} };
const director = new StoryDirector(game.camera, ctx, CHAPTERS, panel);
const explore = new ExploreMode(world, cast, game.camera, audio);
const labels = new WorldLabels(game.camera);
panel.onGoTo = (i) => director.goTo(i);

// Dünyadaki adlar
// Yer adları: kuşbakışında hepsi, yerdeyken sadece yakındakiler
for (const l of LANDMARKS) {
  labels.add(
    l.name,
    l.kind,
    () => l.pos.clone().setY(l.pos.y + l.labelY),
    () => game.camera.position.y > 70 || game.camera.position.distanceTo(l.pos) < l.r + 40,
    l.kind === 'yer' || l.kind === 'kapi' ? 650 : 1400,
  );
}
for (const [a, name, cls] of [
  [cast.kawa, 'Demirci Kawa', 'kahraman'],
  [cast.usta, 'Deri Ustası', 'kahraman'],
  [cast.dehak, 'Dehak', 'canavar'],
  [cast.sahmaran, 'Şahmaran', 'muttefik'],
] as const) {
  labels.add(name, cls, () => a.labelAnchor, () => a.root.visible && a.alive && a.position.y > -1, 45);
}

// --- Döngü ---
let splashOpen = true;
game.onUpdate((dt) => {
  if (explore.active) {
    explore.update(dt);
    // 3. görevden sonra halk Mardin Kapı'da toplu kalsın (wander onları evlerine geri yürütmesin)
    if (explore.completed < 3) wander(ctx, dt);
  } else director.update(dt);
  world.update(dt, explore.active ? explore.focus : director.focus);
  cast.update(dt, game.camera);
});
game.onAfterRender(() => labels.update());
director.goTo(0);
game.start();
requestAnimationFrame(() => {
  $('splash-status').textContent = 'HAZIR · THREE.JS';
});

// --- Modlar ---
function setExplore(on: boolean): void {
  if (on === explore.active) return;
  explore.releaseAll();
  if (on) {
    director.setAuto(false);
    stageExplore(ctx);
    explore.enter();
    // Hangi yoldan girilirse girilsin (düğme, üst çubuk, G) ilerleme geri yüklenir; böylece yeni
    // oturum eski kaydın üstüne yazmaz. Aynı oturumda dönülüyorsa bellekteki (en güncel) durum esas
    // alınır: kayıt yazılamamışsa bile ilerleme geri gitmez.
    const save = explore.lastState ?? loadSave();
    if (save) explore.restore(save);
  } else {
    explore.exit();
    updateContinueButton();
    director.goTo(Math.max(0, director.index));
  }
  $('btn-mode').textContent = on ? '📖 Hikâye' : '🧭 Gezme';
  $('btn-mode').classList.toggle('active', on);
}

function closeSplash(): void {
  splashOpen = false;
  $('splash').classList.add('hidden');
  document.body.classList.remove('splash');
}
$('btn-story').addEventListener('click', () => {
  closeSplash();
  director.goTo(0);
  director.setAuto(true);
});
let confirmReset = 0;
$('btn-roam').addEventListener('click', () => {
  // Kayıt varken bu düğme "Baştan Başla" olur: ikinci tıkta eski kaydı silip ilk görevden başlar
  if (loadSave()) {
    if (performance.now() - confirmReset > 4000) {
      confirmReset = performance.now();
      $('btn-roam').textContent = '⚠ Kayıt silinsin mi? Tekrar tıkla';
      setTimeout(() => {
        if (performance.now() - confirmReset >= 4000) updateContinueButton();
      }, 4000);
      return;
    }
    clearSave();
    explore.resetProgress();
  }
  confirmReset = 0;
  closeSplash();
  setExplore(true);
  updateContinueButton();
});

// --- Kayıt: gezme modunda kalınan yerden devam ---
function updateContinueButton(): void {
  const save = loadSave();
  const btn = $('btn-continue');
  btn.hidden = !save;
  // Kayıt varsa öne çıkan düğme Devam Et olsun
  $('btn-story').classList.toggle('primary', !save);
  $('btn-story').classList.toggle('secondary', !!save);
  if (save) btn.textContent = `▶ Devam Et · ${Math.min(save.mission, MISSIONS.length)}/${MISSIONS.length}`;
  $('btn-roam').textContent = save ? '🧭 Baştan Başla' : '🧭 Gezme Modu';
}
updateContinueButton();
$('btn-continue').addEventListener('click', () => {
  closeSplash();
  setExplore(true); // kaydı setExplore yükler
});
// Sayfa kapanırken ya da gizlenirken son durumu yaz
addEventListener('pagehide', () => explore.save());

// Görevler dünyayı değiştirir
// restoring: kayıttan devam ederken tamamlanmış görevlerin kalıcı etkileri sessizce yeniden kurulur
explore.onMissionDone = (i, restoring) => {
  if (i === 0) cast.kawa.setBanner(true);
  if (i === 1 && !restoring) {
    const s = cast.sahmaran;
    s.reset(P.kuyu.clone().setY(0.55), 0);
    s.faceTowards(cast.kawa.position);
    world.mystic = 1;
    setTimeout(() => {
      if (!explore.active) return; // bu arada hikâyeye geçildiyse sahneyi bozma
      s.root.visible = false;
      world.mystic = 0;
    }, 9000);
  }
  if (i === 2) {
    const g = landmark('mardinKapi').pos;
    cast.people.forEach((p, k) => {
      p.setTorch(k % 2 === 0);
      p.speedMul = 1;
      p.moveTo(new THREE.Vector3(g.x - 8 + (k % 6) * 3, 0, g.z - 10 - Math.floor(k / 6) * 2.5));
    });
  }
  if (i === 4) {
    world.sky.set(CHAPTERS[CHAPTERS.length - 1].lighting);
    // Kayıttan dönülünce ateşler hemen yanar; canlı efektte sırayla yanarken hikâyeye geçilirse durur
    world.newrozFires.forEach((f, k) =>
      restoring ? f.setLit(true, true) : setTimeout(() => explore.active && f.setLit(true), k * 150),
    );
    cast.people.forEach((p) => (p.cheer = 0.5));
    if (!restoring) audio.newroz();
    audio.setFire(1);
  }
};

// --- Düğmeler ---
$('btn-prev').addEventListener('click', () => director.prev());
$('btn-next').addEventListener('click', () => director.next());
$('btn-auto').addEventListener('click', () => director.setAuto(!director.autoPlay));
$('btn-cam').addEventListener('click', () => director.resetCamera());
$('btn-mode').addEventListener('click', () => {
  closeSplash();
  setExplore(!explore.active);
});
$('btn-audio').addEventListener('click', () => {
  const on = audio.toggle();
  $('btn-audio').textContent = on ? '🔊 Ses' : '🔇 Ses';
  $('btn-audio').classList.toggle('active', on);
});
$('btn-quality').addEventListener('click', () => {
  const q = game.quality === 'yuksek' ? 'orta' : 'yuksek';
  game.setQuality(q);
  world.water.visible = true;
  $('btn-quality').textContent = q === 'yuksek' ? '✨ Yüksek' : '⚡ Orta';
});
($('glb-upload') as HTMLInputElement).addEventListener('change', (e) => {
  const file = (e.target as HTMLInputElement).files?.[0];
  if (!file) return;
  const url = URL.createObjectURL(file);
  new GLTFLoader().load(url, (gltf) => {
    cast.kawa.useGLTF(gltf.scene, gltf.animations);
    URL.revokeObjectURL(url);
  });
});

// --- Klavye ---
addEventListener('keydown', (e) => {
  if (splashOpen) return;
  if (e.code === 'KeyG' && !e.repeat) return setExplore(!explore.active);
  if (explore.active) return explore.key(e, true);
  if (e.repeat) return;
  if (e.code === 'Space' || e.code === 'ArrowRight' || e.code === 'Enter') {
    e.preventDefault();
    director.advance();
  } else if (e.code === 'ArrowLeft') director.prev();
  else if (e.code === 'KeyA') director.setAuto(!director.autoPlay);
  else if (e.code === 'KeyR') director.resetCamera();
});
// Bırakma her zaman işlenir (mod değişse, harita açık olsa bile)
addEventListener('keyup', (e) => explore.key(e, false));
// Pencere odağı kaybolursa (Alt+Tab, sekme değişimi, sağ tık menüsü) tuşlar takılı kalmasın
addEventListener('blur', () => explore.releaseAll());
document.addEventListener('visibilitychange', () => {
  explore.releaseAll();
  if (document.hidden) explore.save();
});
addEventListener('contextmenu', () => explore.releaseAll());

// --- Fare: sürükle = kamerayı çevir, tekerlek = yakınlaştır ---
let dragging = false;
$('scene').addEventListener('pointerdown', () => (dragging = true));
addEventListener('pointerup', () => (dragging = false));
addEventListener('pointermove', (e) => {
  if (!dragging || splashOpen) return;
  if (explore.active) explore.drag(e.movementX, e.movementY);
  else director.userOrbit(e.movementX, e.movementY);
});
$('scene').addEventListener(
  'wheel',
  (e) => {
    e.preventDefault();
    if (explore.active) explore.zoom(e.deltaY);
    else director.userZoom(e.deltaY);
  },
  { passive: false },
);

// Geliştirme modunda konsoldan: newroz.step(10), newroz.bolum(5)
if (import.meta.env.DEV) {
  Object.assign(window, {
    newroz: {
      step: (s: number) => game.step(s),
      bolum: (n: number) => {
        closeSplash();
        setExplore(false);
        director.goTo(n - 1);
      },
      gez: () => {
        closeSplash();
        setExplore(true);
      },
      game,
      world,
      cast,
      director,
      explore,
    },
  });
}
