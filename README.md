# Gamers Assemble

Kamus istilah gaming dan esports dwibahasa menggunakan C++17 dan Red-Black Tree buatan sendiri.

## Isi Kamus

Terdapat 20 istilah: `clutch`, `smurf`, `rage quit`, `nerf`, `afk`, `gank`, `respawn`, `buff`, `lag`, `ping`, `carry`, `camping`, `grind`, `meta`, `rank`, `objective`, `farming`, `feed`, `noob`, dan `cooldown`.

## Easter Egg

Istilah kamus tertentu memunculkan kejutan layar penuh di versi web:
- `clutch` atau `carry`: Mission Passed
- `rage quit`: Defeat screen
- `respawn`: karakter pixel respawn
- `gank`: mini-game refleks 5 detik

Kata rahasia tambahan yang bukan bagian dari 20 istilah kamus:
- `gg ez`
- `one tap`
- `boss fight`
- `konami code`

Cari kata rahasia tersebut untuk memunculkan overlay Easter Egg. Di versi web, tutup overlay dengan tombol **LANJUTKAN**, tombol `×`, atau `Esc`.

## Build dan Jalankan

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp -o kamus_app.exe
.\kamus_app.exe
```

## Versi Web

```powershell
python -m http.server 8080
```

Buka `http://localhost:8080/web/`.
