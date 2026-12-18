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
import { LoadingBar } from './ui/LoadingBar';
import { StoryPanel } from './ui/StoryPanel';
import { WorldLabels } from './ui/WorldLabels';
import { P } from './world/layout';
import { heightAt } from './world/Nature';
import { applyAtmosphere } from './world/Atmosphere';
import { World } from './world/World';

const $ = (id: string) => document.getElementById(id)!;

// --- Kurulum (adım adım; açılış ekranındaki çubuk ilerler) ---
const loading = new LoadingBar(World.BUILD_STEPS + 2);
const game = new Game($('scene'));
const world = new World(game.renderer, game.scene, LIGHT_DAY);
const building = world.build();
for (let r = building.next(); !r.done; ) {
  await loading.step(r.value as string);
  r = building.next();
  loading.stepDone();
}
await loading.step('Karakterler');
const cast = new Cast(world.root);
loading.stepDone();
game.camera.layers.enable(1);
world.sky.key.shadow.camera.layers.enable(1);
cast.all.forEach((a) => {
  if (a !== cast.sahmaran) a.ground = heightAt;
});
applyAtmosphere(game.scene);
const audio = new AudioSys();
// El-Cezerî'nin Fil Saati çaldığında yakındaysan zil sesi duyulur
world.filSaati.onChime = (vol) => {
  audio.chime(659.25, 0.08 * vol);
  setTimeout(() => audio.chime(987.77, 0.05 * vol), 180);
};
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
let dragging = false;
// Oyun saatine bağlı gecikmeli işler: duraklatınca setTimeout gibi akmaya devam etmez
const timers: { t: number; fn: () => void }[] = [];
function later(seconds: number, fn: () => void): void {
  timers.push({ t: seconds, fn });
}
game.onUpdate((dt) => {
  for (let i = timers.length - 1; i >= 0; i--) {
    if ((timers[i].t -= dt) > 0) continue;
    const { fn } = timers[i];
    timers.splice(i, 1);
    fn();
  }
});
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
// Gölgelendiricileri önceden derle: ilk karede takılma olmasın
await loading.step('Gölgelendiriciler');
await game.renderer.compileAsync(game.scene, game.camera).catch(() => {});
loading.stepDone();
game.start();
await loading.waitForFiles();
loading.finish();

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
// Ses ve grafik: üst düğmeler ile duraklatma menüsündeki ayarlar aynı durumu gösterir
function toggleAudio(): void {
  const on = audio.toggle();
  $('btn-audio').textContent = on ? '🔊 Ses' : '🔇 Ses';
  $('btn-audio').classList.toggle('active', on);
  $('set-audio-val').textContent = on ? 'Açık' : 'Kapalı';
}
function toggleQuality(): void {
  const q = game.quality === 'yuksek' ? 'orta' : 'yuksek';
  game.setQuality(q);
  world.water.visible = true;
  $('btn-quality').textContent = q === 'yuksek' ? '✨ Yüksek' : '⚡ Orta';
  $('set-quality-val').textContent = q === 'yuksek' ? 'Yüksek' : 'Orta';
}

// --- Duraklatma (Esc) ---
// Duraklatınca Game döngüsü güncellemeyi keser (çizim sürer), sesler askıya alınır.
let paused = false;
function setPaused(on: boolean): void {
  if (on === paused || (on && splashOpen)) return;
  paused = on;
  game.paused = on;
  audio.setPaused(on);
  explore.releaseAll();
  dragging = false;
  showSettings(false);
  $('pause-menu').classList.toggle('active', on);
  // Menü açıkken arkadaki düğmelere Tab ile gidilip basılamasın
  document.querySelectorAll<HTMLElement>('body > *:not(#pause-menu):not(script)').forEach((el) => (el.inert = on));
  $('btn-pause').classList.toggle('active', on);
  if (on) ($('btn-resume') as HTMLButtonElement).focus();
}
function showSettings(on: boolean): void {
  $('pause-main').hidden = on;
  $('pause-settings').hidden = !on;
  if (paused) ($(on ? 'set-audio' : 'btn-settings') as HTMLButtonElement).focus();
}
function openMainMenu(): void {
  setPaused(false);
  setExplore(false);
  director.setAuto(false);
  director.goTo(0);
  splashOpen = true;
  $('splash').classList.remove('hidden');
  document.body.classList.add('splash');
}
$('btn-resume').addEventListener('click', () => setPaused(false));
$('btn-settings').addEventListener('click', () => showSettings(true));
$('btn-settings-back').addEventListener('click', () => showSettings(false));
$('btn-main-menu').addEventListener('click', openMainMenu);
$('set-audio').addEventListener('click', toggleAudio);
$('set-quality').addEventListener('click', toggleQuality);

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
    later(9, () => {
      if (!explore.active) return; // bu arada hikâyeye geçildiyse sahneyi bozma
      s.root.visible = false;
      world.mystic = 0;
    });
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
      restoring ? f.setLit(true, true) : later(k * 0.15, () => explore.active && f.setLit(true)),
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
$('btn-audio').addEventListener('click', toggleAudio);
$('btn-quality').addEventListener('click', toggleQuality);
$('btn-pause').addEventListener('click', () => setPaused(true));
($('glb-upload') as HTMLInputElement).addEventListener('change', (e) => {
  const file = (e.target as HTMLInputElement).files?.[0];
  if (!file) return;
  const url = URL.createObjectURL(file);
  new GLTFLoader().load(url, (gltf) => {
    cast.kawa.useGLTF(gltf.scene, gltf.animations);
    applyAtmosphere(cast.kawa.root);
    URL.revokeObjectURL(url);
  });
});

// --- Klavye ---
addEventListener('keydown', (e) => {
  if (splashOpen) return;
  if (e.code === 'Escape') {
    if (e.repeat) return;
    // Önce açık pencere (harita ya da görev günlüğü) kapanır, menü sonraki Esc'te açılır
    if (!paused && explore.active && (explore.isMapOpen || explore.isJournalOpen)) {
      explore.setMap(false);
      explore.setJournal(false);
      return;
    }
    if (paused && !$('pause-settings').hidden) return showSettings(false);
    return setPaused(!paused);
  }
  // Duraklatmada oyun tuşları yok sayılır (menüde Enter/Boşluk düğmeleri çalıştırır)
  if (paused) return;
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
addEventListener('blur', () => {
  explore.releaseAll();
  // Başka pencereye geçilince (sekme görünür kalsa bile) oyun kendi kendine sürmesin
  setPaused(true);
});
document.addEventListener('visibilitychange', () => {
  explore.releaseAll();
  // Sekme gizlenince oyunu duraklat; dönünce menü açık bekler
  if (document.hidden) {
    explore.save();
    setPaused(true);
  }
});
addEventListener('contextmenu', () => explore.releaseAll());

// --- Fare: sürükle = kamerayı çevir, tekerlek = yakınlaştır ---
$('scene').addEventListener('pointerdown', () => (dragging = true));
// Görev yazısı tıklanabilir olduğu için oradan başlayan sürükleme de kamerayı çevirsin
$('mission-hud').addEventListener('pointerdown', () => (dragging = true));
addEventListener('pointerup', () => (dragging = false));
addEventListener('pointermove', (e) => {
  if (!dragging || splashOpen || paused) return;
  if (explore.active) explore.drag(e.movementX, e.movementY);
  else director.userOrbit(e.movementX, e.movementY);
});
$('scene').addEventListener(
  'wheel',
  (e) => {
    e.preventDefault();
    if (paused) return;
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
