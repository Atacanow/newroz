/**
 * Sentezlenmiş sesler (dosya gerektirmez): ortam uğultusu, çekiç, darbe, çan,
 * ateş çıtırtısı, adım sesleri, kalabalık uğultusu ve Newroz akoru. Tarayıcı kuralı gereği ilk tıklamadan sonra açılır.
 */
export class AudioSys {
  private ctx: AudioContext | null = null;
  private drone: GainNode | null = null;
  private fireGain: GainNode | null = null;
  private crowdGain: GainNode | null = null;
  /** Adımlar ve kalabalık için önceden üretilmiş gürültü. */
  private noise: AudioBuffer | null = null;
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

    // Adımlar için beyaz gürültü (kısa parçaları çalınır)
    this.noise = ctx.createBuffer(1, ctx.sampleRate, ctx.sampleRate);
    const n = this.noise.getChannelData(0);
    for (let i = 0; i < n.length; i++) n[i] = Math.random() * 2 - 1;

    // Kalabalık uğultusu: konuşma bandına süzülmüş pembe gürültü, hece ritminde
    // düzensiz dalgalanan bir kazançla (birçok kişinin aynı anda konuşması gibi)
    const mbuf = ctx.createBuffer(1, ctx.sampleRate * 4, ctx.sampleRate);
    const m = mbuf.getChannelData(0);
    let b0 = 0;
    let b1 = 0;
    let b2 = 0;
    for (let i = 0; i < m.length; i++) {
      const w = Math.random() * 2 - 1;
      b0 = 0.997 * b0 + w * 0.029591;
      b1 = 0.985 * b1 + w * 0.032534;
      b2 = 0.95 * b2 + w * 0.048056;
      m[i] = (b0 + b1 + b2 + w * 0.05) * 2.2;
    }
    const msrc = ctx.createBufferSource();
    msrc.buffer = mbuf;
    msrc.loop = true;
    const voice = ctx.createBiquadFilter();
    voice.type = 'bandpass';
    voice.frequency.value = 520;
    voice.Q.value = 0.9;
    const formant = ctx.createBiquadFilter();
    formant.type = 'peaking';
    formant.frequency.value = 1100;
    formant.gain.value = 6;
    const syllable = ctx.createGain();
    syllable.gain.value = 0.6;
    for (const [hz, depth] of [[3.7, 0.22], [5.3, 0.15], [1.3, 0.1]] as const) {
      const lfo = ctx.createOscillator();
      const lg = ctx.createGain();
      lfo.frequency.value = hz;
      lg.gain.value = depth;
      lfo.connect(lg).connect(syllable.gain);
      lfo.start();
    }
    this.crowdGain = ctx.createGain();
    this.crowdGain.gain.value = 0;
    msrc.connect(voice).connect(formant).connect(syllable).connect(this.crowdGain).connect(this.ambientBus);
    msrc.start();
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

  /** Kalabalık uğultusunun gücü (0..1): yakındaki halkın sayısına ve uzaklığına göre. */
  setCrowd(v: number): void {
    if (this.ctx && this.crowdGain) this.crowdGain.gain.setTargetAtTime(this.muted ? 0 : v * 0.09, this.ctx.currentTime, 0.5);
  }

  /**
   * Tek bir adım: kısa, süzülmüş gürültü patlaması. Taşta tok ve tıkırtılı,
   * toprakta boğuk. run: 0 (yürüyüş) .. 1 (koşu); koşarken adım daha sert.
   */
  step(zemin: 'tas' | 'toprak', vol = 1, run = 0): void {
    if (this.muted || !this.ctx || !this.noise || vol <= 0) return;
    const ctx = this.ctx;
    const now = ctx.currentTime;
    const src = ctx.createBufferSource();
    src.buffer = this.noise;
    src.playbackRate.value = 0.85 + Math.random() * 0.3;
    const f = ctx.createBiquadFilter();
    const g = ctx.createGain();
    const len = zemin === 'tas' ? 0.075 : 0.12;
    const peak = (zemin === 'tas' ? 0.11 : 0.09) * vol * (0.85 + run * 0.45) * (0.85 + Math.random() * 0.3);
    if (zemin === 'tas') {
      f.type = 'bandpass';
      f.frequency.value = 1500 + Math.random() * 500 + run * 400;
      f.Q.value = 1.1;
    } else {
      f.type = 'lowpass';
      f.frequency.value = 520 + Math.random() * 160 + run * 200;
    }
    g.gain.setValueAtTime(0.0001, now);
    g.gain.exponentialRampToValueAtTime(peak, now + 0.006);
    g.gain.exponentialRampToValueAtTime(0.0001, now + len);
    src.connect(f).connect(g).connect(this.sfxBus!);
    src.start(now, Math.random() * 0.8, len + 0.02);
    // Taşta topuğun ardından gelen hafif tok vuruş
    if (zemin === 'tas') {
      const o = ctx.createOscillator();
      const og = ctx.createGain();
      o.type = 'sine';
      o.frequency.setValueAtTime(140, now);
      o.frequency.exponentialRampToValueAtTime(70, now + 0.06);
      og.gain.setValueAtTime(peak * 0.6, now);
      og.gain.exponentialRampToValueAtTime(0.0001, now + 0.07);
      o.connect(og).connect(this.sfxBus!);
      o.start(now);
      o.stop(now + 0.08);
    }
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
