# Gamers Assemble

Kamus istilah gaming dan esports dwibahasa menggunakan C++17 dan Red-Black Tree buatan sendiri.

## Isi Kamus

Terdapat 20 istilah: `clutch`, `smurf`, `rage quit`, `nerf`, `afk`, `gank`, `respawn`, `buff`, `lag`, `ping`, `carry`, `camping`, `grind`, `meta`, `rank`, `objective`, `farming`, `feed`, `noob`, dan `cooldown`.
Istilah dan arti disimpan bersama di [`data/gaming_terms.txt`](data/gaming_terms.txt), lalu dibaca oleh aplikasi C++ dan web.

## Easter Egg

Istilah kamus biasa hanya menampilkan penjelasan. Easter Egg layar penuh hanya muncul saat mencari frasa rahasia berikut:
- `gg ez`
- `one tap`
- `boss fight`
- `konami code`
- `headshot`
- `ultimate`
- `glitch`
- `loot box`
- `pay to win`
- `ace`
- `wipe`
- `speedrun`
- `toxic`
- `combo`

Cari kata rahasia tersebut untuk memunculkan animasi Easter Egg yang memenuhi layar. Di versi web, keluar dengan tombol **EXIT** atau `Esc`.

## Build dan Jalankan

Jalankan perintah dari root proyek agar aplikasi dapat menemukan file kamus bersama.

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp -o kamus_app.exe
.\kamus_app.exe
```

## Versi Web

Halaman awal menampilkan kolom pencarian di tengah. Penjelasan istilah tampil setelah pencarian dilakukan.
Istilah baru yang ditambahkan dari menu C++ disimpan ke file bersama; muat ulang halaman web untuk melihatnya.

```powershell
python -m http.server 8080
```

Buka `http://127.0.0.1:8765/web/`.
