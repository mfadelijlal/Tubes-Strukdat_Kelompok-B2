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
gaming.insert("clutch", "Menang atau lolos dari situasi sulit di akhir pertandingan", "clutch");
gaming.insert("smurf", "Akun baru milik pemain berpengalaman", null);
gaming.insert("rage quit", "Meninggalkan permainan karena marah", "defeat");
gaming.insert("nerf", "Penurunan kekuatan karakter atau item", null);
gaming.insert("afk", "Jauh dari keyboard atau tidak aktif", null);
gaming.insert("gank", "Serangan mendadak beberapa pemain terhadap satu lawan", "reflex");
gaming.insert("respawn", "Memunculkan kembali karakter setelah kalah", "respawn");
gaming.insert("buff", "Peningkatan kekuatan karakter atau item", null);
gaming.insert("lag", "Keterlambatan respons akibat masalah jaringan", null);
gaming.insert("ping", "Ukuran waktu respons koneksi ke server", null);
gaming.insert("carry", "Pemain yang memimpin tim menuju kemenangan", "clutch");
gaming.insert("camping", "Menunggu lawan di satu lokasi untuk menyerang", null);
gaming.insert("grind", "Mengulang aktivitas untuk mendapatkan kemajuan", null);
gaming.insert("meta", "Strategi atau build yang paling efektif saat ini", null);
gaming.insert("rank", "Tingkat atau peringkat kompetitif pemain", null);
gaming.insert("objective", "Target permainan yang perlu diamankan tim", null);
gaming.insert("farming", "Mengumpulkan gold, XP, atau sumber daya", null);
gaming.insert("feed", "Sering tereliminasi hingga memberi keuntungan lawan", null);
gaming.insert("noob", "Pemain baru atau belum mahir bermain", null);
gaming.insert("cooldown", "Waktu tunggu sebelum skill dapat digunakan lagi", null);

const form = document.querySelector("#searchForm");
const input = document.querySelector("#searchInput");
const title = document.querySelector("#recipeTitle");
const ingredients = document.querySelector("#recipeIngredients");
const steps = document.querySelector("#recipeSteps");
const emptyState = document.querySelector("#emptyState");
const result = document.querySelector("#recipeResult");
const wordList = document.querySelector("#wordList");
const overlay = document.querySelector("#eggOverlay");
const eggKicker = document.querySelector("#eggKicker");
const eggTitle = document.querySelector("#eggTitle");
const eggArt = document.querySelector("#eggArt");
const eggMessage = document.querySelector("#eggMessage");
const reflexArena = document.querySelector("#reflexArena");
const reflexCountdown = document.querySelector("#reflexCountdown");
const reflexTarget = document.querySelector("#reflexTarget");
let reflexInterval = null;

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
  }
};

function renderWordList() {
  gaming.allKeys().forEach((key) => {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "word-chip";
    button.textContent = key;
    button.addEventListener("click", () => search(key));
    wordList.appendChild(button);
  });
}

function openEgg(type) {
  const event = eggEvents[type];
  if (!event) return;

  eggKicker.textContent = event.kicker;
  eggTitle.textContent = event.title;
  eggArt.textContent = event.art;
  eggMessage.textContent = event.message;
  reflexArena.hidden = type !== "reflex";
  overlay.className = `egg-overlay ${type}`;
  overlay.hidden = false;
  document.body.classList.add("egg-open");

  if (type === "reflex") startReflexGame();
  else document.querySelector("#eggDismiss").focus();
}

function startReflexGame() {
  let seconds = 5;
  reflexCountdown.textContent = seconds;
  reflexTarget.disabled = false;
  reflexTarget.textContent = "HIT!";
  document.querySelector("#eggDismiss").hidden = true;
  moveReflexTarget();

  reflexTarget.onclick = () => {
    clearInterval(reflexInterval);
    reflexTarget.disabled = true;
    reflexTarget.textContent = "NICE!";
    eggTitle.textContent = "REFLEX MASTER!";
    eggMessage.textContent = "Target kena! Reaction time kamu layak masuk leaderboard.";
    overlay.classList.add("clutch");
    document.querySelector("#eggDismiss").hidden = false;
    document.querySelector("#eggDismiss").focus();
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
      document.querySelector("#eggDismiss").hidden = false;
      document.querySelector("#eggDismiss").focus();
    }
  }, 1000);
}

function moveReflexTarget() {
  reflexTarget.style.left = `${8 + Math.random() * 76}%`;
  reflexTarget.style.top = `${12 + Math.random() * 68}%`;
}

function closeEgg() {
  clearInterval(reflexInterval);
  overlay.hidden = true;
  document.body.classList.remove("egg-open");
  document.querySelector("#eggDismiss").hidden = false;
  input.focus();
}

function secretEgg(key) {
  switch (key) {
    case "gg ez": return "gg";
    case "one tap": return "headshot";
    case "boss fight": return "boss";
    case "konami code": return "konami";
    default: return null;
  }
}

function search(query) {
  const key = query.trim().toLowerCase();
  if (!key) return;
  input.value = query;

  const secret = secretEgg(key);
  if (secret) {
    title.textContent = "Secret unlocked!";
    ingredients.textContent = `Easter egg rahasia: ${key}`;
    steps.textContent = "Kamu menemukan event tersembunyi di dalam kamus.";
    emptyState.hidden = true;
    result.hidden = false;
    openEgg(secret);
    return;
  }

  const found = gaming.search(key);
  if (!found.found) {
    title.textContent = "Istilah tidak ditemukan";
    ingredients.textContent = "Coba istilah lain";
    steps.textContent = `Tidak ada istilah gaming dengan kata "${query}".`;
    emptyState.hidden = true;
    result.hidden = false;
    return;
  }

  title.textContent = key;
  ingredients.textContent = `Arti: ${found.value}`;
  steps.textContent = "Istilah ini umum digunakan dalam permainan dan esports.";
  emptyState.hidden = true;
  result.hidden = false;
  if (found.egg) openEgg(found.egg);
}

form.addEventListener("submit", (event) => {
  event.preventDefault();
  search(input.value);
});

document.querySelector("#eggClose").addEventListener("click", closeEgg);
document.querySelector("#eggDismiss").addEventListener("click", closeEgg);
overlay.addEventListener("click", (event) => {
  if (event.target === overlay && !document.querySelector("#eggDismiss").hidden)
    closeEgg();
});
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && !overlay.hidden && !document.querySelector("#eggDismiss").hidden)
    closeEgg();
});

renderWordList();