class Node {
  constructor(key, value, egg) {
    this.key = key;
    this.value = value;
    this.egg = egg || null;
    this.color = "RED";
    this.left = null;
    this.right = null;
    this.parent = null;
  }
}

class RedBlackTree {
  constructor() {
    this.nil = new Node("", "", null);
    this.nil.color = "BLACK";
    this.root = this.nil;
  }

  insert(key, value, egg) {
    const z = new Node(key, value, egg);
    z.left = z.right = z.parent = this.nil;
    let y = this.nil;
    let x = this.root;
    while (x !== this.nil) {
      y = x;
      x = z.key < x.key ? x.left : x.right;
    }
    z.parent = y;
    if (y === this.nil) this.root = z;
    else if (z.key < y.key) y.left = z;
    else y.right = z;
    this.fixInsert(z);
  }

  rotateLeft(x) {
    const y = x.right;
    x.right = y.left;
    if (y.left !== this.nil) y.left.parent = x;
    y.parent = x.parent;
    if (x.parent === this.nil) this.root = y;
    else if (x === x.parent.left) x.parent.left = y;
    else x.parent.right = y;
    y.left = x;
    x.parent = y;
  }

  rotateRight(y) {
    const x = y.left;
    y.left = x.right;
    if (x.right !== this.nil) x.right.parent = y;
    x.parent = y.parent;
    if (y.parent === this.nil) this.root = x;
    else if (y === y.parent.right) y.parent.right = x;
    else x.parent.left = x;
    x.right = y;
    y.parent = x;
  }

  fixInsert(z) {
    while (z.parent.color === "RED") {
      if (z.parent === z.parent.parent.left) {
        const y = z.parent.parent.right;
        if (y.color === "RED") {
          z.parent.color = y.color = "BLACK";
          z.parent.parent.color = "RED";
          z = z.parent.parent;
        } else {
          if (z === z.parent.right) {
            z = z.parent;
            this.rotateLeft(z);
          }
          z.parent.color = "BLACK";
          z.parent.parent.color = "RED";
          this.rotateRight(z.parent.parent);
        }
      } else {
        const y = z.parent.parent.left;
        if (y.color === "RED") {
          z.parent.color = y.color = "BLACK";
          z.parent.parent.color = "RED";
          z = z.parent.parent;
        } else {
          if (z === z.parent.left) {
            z = z.parent;
            this.rotateRight(z);
          }
          z.parent.color = "BLACK";
          z.parent.parent.color = "RED";
          this.rotateLeft(z.parent.parent);
        }
      }
    }
    this.root.color = "BLACK";
  }

  search(key) {
    let current = this.root;
    while (current !== this.nil) {
      if (key === current.key) return { found: true, value: current.value, egg: current.egg };
      current = key < current.key ? current.left : current.right;
    }
    return { found: false };
  }

  allKeys() {
    const keys = [];
    const traverse = (node) => {
      if (node === this.nil) return;
      traverse(node.left);
      keys.push(node.key);
      traverse(node.right);
    };
    traverse(this.root);
    return keys;
  }
}

const gaming = new RedBlackTree();
const form = document.querySelector("#searchForm");
const input = document.querySelector("#searchInput");
const title = document.querySelector("#recipeTitle");
const ingredients = document.querySelector("#recipeIngredients");
const steps = document.querySelector("#recipeSteps");
const recipeCard = document.querySelector("#recipeCard");
const result = document.querySelector("#recipeResult");
const searchStatus = document.querySelector("#searchStatus");
const submitButton = form.querySelector('button[type="submit"]');
submitButton.disabled = true;
const overlay = document.querySelector("#eggOverlay");
const eggKicker = document.querySelector("#eggKicker");
const eggTitle = document.querySelector("#eggTitle");
const eggArt = document.querySelector("#eggArt");
const eggMessage = document.querySelector("#eggMessage");
const eggStage = document.querySelector("#eggStage");
const eggControls = document.querySelector("#eggControls");
const eggHint = document.querySelector("#eggHint");
const eggAction = document.querySelector("#eggAction");
const reflexArena = document.querySelector("#reflexArena");
const reflexCountdown = document.querySelector("#reflexCountdown");
const reflexTarget = document.querySelector("#reflexTarget");
let reflexInterval = null;
let effectTimers = [];
let comboCount = 1;
let comboTimeout = null;
let audioContext = null;
let dictionaryReady = false;

async function loadDictionary() {
  try {
    const response = await fetch("../data/gaming_terms.txt");
    if (!response.ok)
      throw new Error(`Permintaan file kamus gagal (${response.status}).`);

    const lines = (await response.text()).split(/\r?\n/).filter((line) => line.trim());
    const entries = lines.map((line, index) => {
      const separator = line.indexOf("|");
      if (separator <= 0 || separator === line.length - 1)
        throw new Error(`Format file kamus salah pada baris ${index + 1}.`);

      const key = line.slice(0, separator).trim().toLowerCase();
      const meaning = line.slice(separator + 1).trim();
      if (!key || !meaning)
        throw new Error(`Istilah atau arti kosong pada baris ${index + 1}.`);
      return { key, meaning };
    });

    if (entries.length === 0)
      throw new Error("File kamus tidak berisi istilah.");

    const seen = new Set();
    entries.forEach(({ key }) => {
      if (seen.has(key))
        throw new Error(`Istilah duplikat di file kamus: ${key}.`);
      seen.add(key);
    });
    entries.forEach(({ key, meaning }) => gaming.insert(key, meaning));

    dictionaryReady = true;
    submitButton.disabled = false;
    searchStatus.hidden = true;
  } catch (error) {
    searchStatus.textContent = "Kamus gagal dimuat. Jalankan web melalui server lokal dari folder proyek.";
    searchStatus.hidden = false;
    console.error("Gagal memuat data kamus bersama.", error);
  }
}

const eggEvents = {
  clutch: {
    kicker: "MISSION PASSED",
    title: "CLUTCH!",
    art: "★ RESPECT + ★",
    message: "Satu lawan tersisa. Tim menang di detik terakhir!"
  },
  defeat: {
    kicker: "MATCH RESULT",
    title: "DEFEAT",
    art: "GAME OVER",
    message: "Rage quit terdeteksi. Tarik napas, lalu coba lagi."
  },
  respawn: {
    kicker: "CHECKPOINT",
    title: "PLAYER RESPAWN",
    art: "  ███  \n █ ● █ \n  █▀█  \n  ▀ ▀  ",
    message: "Karakter kembali! Kamu punya kesempatan kedua."
  },
  reflex: {
    kicker: "BONUS ROUND",
    title: "GANK INCOMING!",
    art: "TARGET LOCKED",
    message: "Kejar target dan tekan tombol HIT sebelum hitung mundur habis."
  },
  gg: {
    kicker: "HIDDEN EASTER EGG",
    title: "GG EZ?",
    art: "┏(＾0＾)┛",
    message: "Victory dance terbuka. Jangan lupa tetap respect lawan."
  },
  headshot: {
    kicker: "HIDDEN EASTER EGG",
    title: "ONE TAP!",
    art: "╾━╤デ╦︻",
    message: "Headshot sempurna! Akurasi +100."
  },
  boss: {
    kicker: "HIDDEN EASTER EGG",
    title: "BOSS FIGHT",
    art: "  ▄︻デ══━一  ◉",
    message: "Boss muncul! Siapkan strategi dan panggil party-mu."
  },
  konami: {
    kicker: "HIDDEN EASTER EGG",
    title: "CHEAT CODE?",
    art: "↑ ↑ ↓ ↓ ← → ← →",
    message: "Kode rahasia ditemukan. Kamu benar-benar gamer sejati."
  },
  ultimate: {
    kicker: "POWER UP",
    title: "ULTIMATE READY!",
    art: "✦ CHARGING ✦",
    message: "Energi penuh! Saatnya membalikkan keadaan."
  },
  glitch: {
    kicker: "SIGNAL LOST",
    title: "GLITCH!",
    art: "#@%&  SYSTEM ERROR  &%#@",
    message: "Realitas game sempat tersendat. Sinkronisasi ulang..."
  },
  lootbox: {
    kicker: "MYSTERY DROP",
    title: "LOOT BOX",
    art: "🎁",
    message: "Peti terbuka! Hasil undianmu:"
  },
  paytowin: {
    kicker: "MICROTRANSACTION",
    title: "PAY TO WIN",
    art: "Rp0",
    message: "Skill? Tidak perlu. Dompet yang menang."
  },
  ace: {
    kicker: "ROUND COMPLETE",
    title: "ACE!",
    art: "★★★★★",
    message: "Lima target, satu pemain. Satu ronde yang sempurna."
  },
  wipe: {
    kicker: "MATCH RESULT",
    title: "TEAM WIPED",
    art: "Coba lagi nanti.",
    message: "Seluruh tim tumbang. Atur strategi dan coba lagi."
  },
  speedrun: {
    kicker: "SPLIT COMPLETE",
    title: "NEW WORLD RECORD!",
    art: "00:00.00",
    message: "Rekor baru! Bahkan loading screen belum selesai."
  },
  toxic: {
    kicker: "CHAT ALERT",
    title: "TOXIC LOBBY",
    art: "MUTE ALL",
    message: "Chat sedang ramai. Kamu bisa membungkam semuanya."
  },
  combo: {
    kicker: "INPUT COMBO",
    title: "COMBO x1",
    art: "ENTER!",
    message: "Tekan Enter berulang kali untuk membangun combo."
  }
};

const eggScenes = {
  headshot: '<div class="scope"><span></span></div><strong class="scene-title">HEADSHOT!</strong><i class="screen-flash"></i>',
  ultimate: '<div class="pixel-hero">▲</div><div class="energy-bar"><span></span></div><i class="ultimate-beam"></i><strong class="scene-title">ULTIMATE READY!</strong>',
  glitch: '<div class="glitch-slices"><span>SIGNAL_0XFF</span><span>G4M3 0V3R</span><span>#@%& NULL</span><span>REALITY.EXE</span><span>GL1TCH</span><span>SYS_ERR</span><span>NO_SIGNAL</span><span>@#%&!</span></div>',
  lootbox: '<div class="loot-chest"><span>?</span></div><strong class="loot-reward"></strong>',
  paytowin: '<div class="coin-rain"><i>₿</i><i>●</i><i>₿</i><i>●</i><i>₿</i><i>●</i><i>₿</i></div><strong class="money-counter">Rp0</strong><span class="pixel-buyer">PLAYER</span>',
  ace: '<div class="ace-targets"><i>☠</i><i>☠</i><i>☠</i><i>☠</i><i>☠</i></div><strong class="ace-badge">ACE!</strong>',
  wipe: '<div class="wipe-team"><i>●</i><i>●</i><i>●</i><i>●</i></div><strong class="wipe-title">TEAM WIPED</strong>',
  speedrun: '<strong class="speedrun-clock">00:00.00</strong><div class="speedrun-splits"><span>START</span><span>CHECKPOINT</span><span>FINAL</span></div><span class="speedrun-runner">▶</span><strong class="speedrun-record">NEW WORLD RECORD!</strong>',
  toxic: '<div class="toxic-bubbles"><i></i><i></i><i></i><i></i></div><div class="chat-window"><span>uninstall aja</span><span>report!</span><span>gg ez</span></div>',
  combo: '<strong class="combo-number">x1</strong><span class="combo-sparks">✦ ✧ ✦</span>'
};

function openEgg(type) {
  const event = eggEvents[type];
  if (!event) return;

  stopEggEffects();
  clearInterval(reflexInterval);
  eggKicker.textContent = event.kicker;
  eggTitle.textContent = event.title;
  eggArt.textContent = event.art;
  eggMessage.textContent = event.message;
  reflexArena.hidden = type !== "reflex";
  eggStage.innerHTML = eggScenes[type] || "";
  eggStage.hidden = !eggScenes[type];
  eggControls.hidden = type !== "combo" && type !== "toxic";
  eggAction.hidden = type !== "toxic";
  eggAction.disabled = false;
  eggAction.textContent = type === "toxic" ? "Mute All" : "";
  eggHint.textContent = type === "combo"
    ? "Tekan Enter untuk menaikkan combo. Jangan diam selama 2 detik!"
    : "";
  overlay.className = `egg-overlay ${type}${eggScenes[type] ? " has-scene" : ""}`;
  overlay.hidden = false;
  document.body.classList.add("egg-open");

  if (type === "reflex") startReflexGame();
  document.querySelector("#eggClose").focus();
  if (type !== "reflex") startEggEffect(type);
}

function stopEggEffects() {
  effectTimers.forEach(({ id, interval }) => {
    if (interval) clearInterval(id);
    else clearTimeout(id);
  });
  effectTimers = [];
  clearTimeout(comboTimeout);
  comboTimeout = null;
}

function later(callback, delay) {
  const id = setTimeout(callback, delay);
  effectTimers.push({ id, interval: false });
  return id;
}

function every(callback, delay) {
  const id = setInterval(callback, delay);
  effectTimers.push({ id, interval: true });
  return id;
}

function playNotes(notes, wave = "sine", spacing = 0.13) {
  const AudioContextClass = window.AudioContext || window.webkitAudioContext;
  if (!AudioContextClass) return;
  try {
    audioContext = audioContext || new AudioContextClass();
    audioContext.resume();
    notes.forEach((frequency, index) => {
      const start = audioContext.currentTime + index * spacing;
      const oscillator = audioContext.createOscillator();
      const gain = audioContext.createGain();
      oscillator.type = wave;
      oscillator.frequency.setValueAtTime(frequency, start);
      gain.gain.setValueAtTime(0.0001, start);
      gain.gain.exponentialRampToValueAtTime(0.08, start + 0.015);
      gain.gain.exponentialRampToValueAtTime(0.0001, start + 0.12);
      oscillator.connect(gain);
      gain.connect(audioContext.destination);
      oscillator.start(start);
      oscillator.stop(start + 0.13);
    });
  } catch (error) {
    console.warn("Audio Easter egg tidak dapat diputar.", error);
  }
}

function startEggEffect(type) {
  const sounds = {
    headshot: [180, 880],
    ultimate: [220, 330, 440, 660, 880],
    glitch: [800, 170, 620, 130],
    lootbox: [260, 340, 440, 660, 880],
    paytowin: [700, 900, 700, 1000],
    ace: [220, 220, 220, 220, 220, 660, 880],
    wipe: [440, 370, 300, 220],
    speedrun: [500, 700, 900, 1100],
    toxic: [740, 520, 740],
    combo: [440]
  };
  if (sounds[type]) playNotes(sounds[type], type === "glitch" ? "sawtooth" : "square");

  if (type === "lootbox") {
    const common = Math.random() < 0.08;
    overlay.classList.add(common ? "loot-common" : "loot-legendary");
    eggStage.querySelector(".loot-reward").textContent = common
      ? "Common: Stiker Kosong"
      : "Legendary: Sendok Bengkok";
  }

  if (type === "paytowin") {
    const counter = eggStage.querySelector(".money-counter");
    const started = Date.now();
    const interval = every(() => {
      const progress = Math.min((Date.now() - started) / 2200, 1);
      counter.textContent = `Rp${Math.floor(progress * 12500000).toLocaleString("id-ID")}`;
      if (progress === 1) clearInterval(interval);
    }, 40);
  }

  if (type === "speedrun") {
    const clock = eggStage.querySelector(".speedrun-clock");
    const started = Date.now();
    const interval = every(() => {
      const elapsed = Math.min(Date.now() - started, 2200);
      clock.textContent = `00:${String(Math.floor(elapsed / 10)).padStart(2, "0")}.${String(elapsed % 10).padStart(2, "0")}`;
      if (elapsed === 2200) clearInterval(interval);
    }, 35);
  }

  if (type === "toxic") {
    eggAction.onclick = () => {
      eggStage.classList.add("muted");
      eggMessage.textContent = "Chat dibisukan. Fokus ke permainan!";
      eggAction.textContent = "Chat dibisukan";
      eggAction.disabled = true;
      playNotes([880, 660]);
    };
  } else {
    eggAction.onclick = null;
  }

  if (type === "combo") {
    comboCount = 1;
    eggStage.querySelector(".combo-number").textContent = "x1";
  }
}

function startReflexGame() {
  let seconds = 5;
  reflexCountdown.textContent = seconds;
  reflexTarget.disabled = false;
  reflexTarget.textContent = "HIT!";
  moveReflexTarget();

  reflexTarget.onclick = () => {
    clearInterval(reflexInterval);
    reflexTarget.disabled = true;
    reflexTarget.textContent = "NICE!";
    eggTitle.textContent = "REFLEX MASTER!";
    eggMessage.textContent = "Target kena! Reaction time kamu layak masuk leaderboard.";
    overlay.classList.add("clutch");
    document.querySelector("#eggClose").focus();
  };

  reflexInterval = setInterval(() => {
    seconds -= 1;
    reflexCountdown.textContent = seconds;
    moveReflexTarget();
    if (seconds <= 0) {
      clearInterval(reflexInterval);
      reflexTarget.disabled = true;
      reflexTarget.textContent = "MISS";
      eggTitle.textContent = "TIME'S UP!";
      eggMessage.textContent = "Target kabur! Coba lagi kalau berani.";
      document.querySelector("#eggClose").focus();
    }
  }, 1000);
}

function moveReflexTarget() {
  reflexTarget.style.left = `${8 + Math.random() * 76}%`;
  reflexTarget.style.top = `${12 + Math.random() * 68}%`;
}

function closeEgg() {
  stopEggEffects();
  clearInterval(reflexInterval);
  overlay.hidden = true;
  document.body.classList.remove("egg-open");
  eggStage.hidden = true;
  eggStage.innerHTML = "";
  eggControls.hidden = true;
  overlay.classList.remove("loot-common", "loot-legendary");
  input.focus();
}

function secretEgg(key) {
  switch (key) {
    case "gg ez": return "gg";
    case "one tap": return "headshot";
    case "boss fight": return "boss";
    case "konami code": return "konami";
    case "headshot": return "headshot";
    case "ultimate": return "ultimate";
    case "glitch": return "glitch";
    case "loot box": return "lootbox";
    case "pay to win": return "paytowin";
    case "ace": return "ace";
    case "wipe": return "wipe";
    case "speedrun": return "speedrun";
    case "toxic": return "toxic";
    case "combo": return "combo";
    default: return null;
  }
}

function search(query) {
  const key = query.trim().toLowerCase();
  if (!key) return;
  input.value = query;
  document.body.classList.add("has-searched");
  recipeCard.hidden = false;

  const secret = secretEgg(key);
  if (secret) {
    title.textContent = "Secret unlocked!";
    ingredients.textContent = `Easter egg rahasia: ${key}`;
    steps.textContent = "Kamu menemukan event tersembunyi di dalam kamus.";
    result.hidden = false;
    openEgg(secret);
    return;
  }

  const found = gaming.search(key);
  if (!found.found) {
    title.textContent = "Istilah tidak ditemukan";
    ingredients.textContent = "Coba istilah lain";
    steps.textContent = `Tidak ada istilah gaming dengan kata "${query}".`;
    result.hidden = false;
    return;
  }

  title.textContent = key;
  ingredients.textContent = `Arti: ${found.value}`;
  steps.textContent = "Istilah ini umum digunakan dalam permainan dan esports.";
  result.hidden = false;
}

form.addEventListener("submit", (event) => {
  event.preventDefault();
  if (!dictionaryReady) {
    if (searchStatus.hidden) {
      searchStatus.textContent = "Kamus sedang dimuat. Coba lagi sebentar.";
      searchStatus.hidden = false;
    }
    return;
  }
  searchStatus.hidden = true;
  search(input.value);
});

document.querySelector("#eggClose").addEventListener("click", closeEgg);
overlay.addEventListener("click", (event) => {
  if (event.target === overlay) closeEgg();
});
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && !overlay.hidden) closeEgg();

  if (event.key === "Enter" && !event.repeat && !overlay.hidden &&
      overlay.classList.contains("combo")) {
    event.preventDefault();
    comboCount = Math.min(comboCount + 1, 10);
    const counter = eggStage.querySelector(".combo-number");
    counter.textContent = `x${comboCount}`;
    eggStage.style.setProperty("--combo-scale", 1 + comboCount * 0.12);
    eggStage.classList.toggle("combo-max", comboCount === 10);
    if (comboCount === 10) {
      eggTitle.textContent = "UNSTOPPABLE!";
      eggMessage.textContent = "Combo sempurna! Kamu tak terhentikan.";
      playNotes([440, 550, 660, 880, 1100], "square", 0.08);
    } else {
      playNotes([330 + comboCount * 55], "square");
    }

    clearTimeout(comboTimeout);
    comboTimeout = setTimeout(() => {
      comboCount = 1;
      counter.textContent = "x1";
      eggStage.classList.remove("combo-max");
      eggStage.classList.add("combo-break");
      eggTitle.textContent = "COMBO x1";
      eggMessage.textContent = "Combo pecah! Tekan Enter lagi untuk mulai ulang.";
      later(() => eggStage.classList.remove("combo-break"), 500);
    }, 2000);
  }
});

loadDictionary();
