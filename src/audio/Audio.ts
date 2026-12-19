/**
 * Sentezlenmiş sesler (dosya gerektirmez): ortam uğultusu, çekiç, darbe, çan,
 * ateş çıtırtısı ve Newroz akoru. Tarayıcı kuralı gereği ilk tıklamadan sonra açılır.
 */
export class AudioSys {
  private ctx: AudioContext | null = null;
  private drone: GainNode | null = null;
  private fireGain: GainNode | null = null;
  /** Ortam (uğultu, ateş) ve efekt (çan, çekiç, darbe) kanalları; ayarlardaki ses seviyeleri */
  private ambientBus: GainNode | null = null;
  private sfxBus: GainNode | null = null;
  private ambientVol = 0.8;
  private sfxVol = 0.8;
  muted = true;
  private paused = false;

  private init(): void {
    if (this.ctx) return;
    const C = window.AudioContext;
    if (!C) return;
    const ctx = (this.ctx = new C());
    this.ambientBus = ctx.createGain();
    this.ambientBus.gain.value = this.ambientVol;
    this.ambientBus.connect(ctx.destination);
    this.sfxBus = ctx.createGain();
    this.sfxBus.gain.value = this.sfxVol;
    this.sfxBus.connect(ctx.destination);
    // Ortam: alçak, filtrelenmiş iki ton
    const o1 = ctx.createOscillator();
    const o2 = ctx.createOscillator();
    const f = ctx.createBiquadFilter();
    this.drone = ctx.createGain();
    o1.type = 'sawtooth';
    o1.frequency.value = 73.42;
    o2.type = 'triangle';
    o2.frequency.value = 110;
    f.type = 'lowpass';
    f.frequency.value = 190;
    this.drone.gain.value = 0;
    o1.connect(f);
    o2.connect(f);
    f.connect(this.drone).connect(this.ambientBus);
    o1.start();
    o2.start();
    // Ateş çıtırtısı: filtrelenmiş gürültü
    const buf = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate);
    const d = buf.getChannelData(0);
    for (let i = 0; i < d.length; i++) d[i] = (Math.random() * 2 - 1) * (Math.random() < 0.02 ? 1 : 0.15);
    const src = ctx.createBufferSource();
    src.buffer = buf;
    src.loop = true;
    const bp = ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.value = 1800;
    this.fireGain = ctx.createGain();
    this.fireGain.gain.value = 0;
    src.connect(bp).connect(this.fireGain).connect(this.ambientBus);
    src.start();
  }

  toggle(): boolean {
    this.init();
    if (!this.ctx) return false;
    this.muted = !this.muted;
    this.drone?.gain.setTargetAtTime(this.muted ? 0 : 0.035, this.ctx.currentTime, 0.3);
    if (this.muted || !this.paused) {
      this.syncState();
      if (!this.muted) this.chime(330, 0.1);
    } else {
      // Duraklatma menüsünden açılınca da duyulsun: kısa bir an çal, sonra yeniden askıya al
      const ctx = this.ctx;
      void ctx
        .resume()
        .then(() => {
          this.chime(330, 0.1);
          setTimeout(() => this.syncState(), 350);
        })
        .catch(() => {});
    }
    return !this.muted;
  }

  /** Ses seviyeleri (0..1). Bağlam henüz yoksa açılınca uygulanır. */
  setVolumes(ambient: number, sfx: number): void {
    this.ambientVol = ambient;
    this.sfxVol = sfx;
    if (!this.ctx) return;
    this.ambientBus?.gain.setTargetAtTime(ambient, this.ctx.currentTime, 0.05);
    this.sfxBus?.gain.setTargetAtTime(sfx, this.ctx.currentTime, 0.05);
  }

  /** Duraklatmada tüm sesleri dondurur; devam edince kaldığı yerden sürer. */
  setPaused(p: boolean): void {
    this.paused = p;
    this.syncState();
  }

  /**
   * suspend()/resume() eşzamansızdır: state değişmeden önce tersi istenebilir
   * (hızlı Esc-Esc). Bu yüzden durum okunmadan istenen hedef her seferinde
   * yeniden istenir ve iş bitince hâlâ doğru mu diye bir kez daha bakılır.
   */
  private syncState(): void {
    const ctx = this.ctx;
    if (!ctx || ctx.state === 'closed') return;
    const want = this.paused;
    const op = want ? ctx.suspend() : ctx.resume();
    void op
      .then(() => {
        if (this.paused !== want) this.syncState();
      })
      .catch(() => {});
  }

  /** Ateş sesinin gücü (0..1). */
  setFire(v: number): void {
    if (this.ctx && this.fireGain) this.fireGain.gain.setTargetAtTime(this.muted ? 0 : v * 0.05, this.ctx.currentTime, 0.4);
  }

  /** delay: ses saatine göre gecikme (sn); duraklatmada askıya alınan bağlamla birlikte durur. */
  chime(freq: number, vol = 0.06, delay = 0): void {
    if (this.muted || !this.ctx) return;
    const now = this.ctx.currentTime + delay;
    const o = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    o.type = 'sine';
    o.frequency.setValueAtTime(freq, now);
    g.gain.setValueAtTime(vol, now);
    g.gain.exponentialRampToValueAtTime(0.0001, now + 0.7);
    o.connect(g).connect(this.sfxBus!);
    o.start(now);
    o.stop(now + 0.75);
  }

  hammer(): void {
    if (this.muted || !this.ctx) return;
    const now = this.ctx.currentTime;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.08, now);
    g.gain.exponentialRampToValueAtTime(0.0001, now + 0.35);
    for (const [f0, f1, type] of [[1180, 300, 'triangle'], [2450, 620, 'square'], [3900, 1400, 'sine']] as const) {
      const o = this.ctx.createOscillator();
      o.type = type;
      o.frequency.setValueAtTime(f0, now);
      o.frequency.exponentialRampToValueAtTime(f1, now + 0.2);
      o.connect(g);
      o.start(now);
      o.stop(now + 0.36);
    }
    g.connect(this.sfxBus!);
  }

  impact(): void {
    if (this.muted || !this.ctx) return;
    const now = this.ctx.currentTime;
    const o = this.ctx.createOscillator();
    const g = this.ctx.createGain();
    o.type = 'sawtooth';
    o.frequency.setValueAtTime(150, now);
    o.frequency.exponentialRampToValueAtTime(30, now + 0.5);
    g.gain.setValueAtTime(0.25, now);
    g.gain.exponentialRampToValueAtTime(0.0001, now + 0.55);
    o.connect(g).connect(this.sfxBus!);
    o.start(now);
    o.stop(now + 0.56);
  }

  newroz(): void {
    // Notalar ses saatine göre sıralanır: duraklatınca bağlamla birlikte durur, devam edince sürer
    [220, 277.18, 329.63, 440, 554.37, 659.25].forEach((f, i) => this.chime(f, 0.05, i * 0.14));
  }
}
