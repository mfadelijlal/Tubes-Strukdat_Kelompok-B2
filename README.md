# Gamers Assemble

Kamus istilah gaming dan esports dwibahasa menggunakan C++17, Red-Black Tree, dan Custom Hash Map buatan sendiri.

## Isi Kamus

Terdapat 20 istilah: `clutch`, `smurf`, `rage quit`, `nerf`, `afk`, `gank`, `respawn`, `buff`, `lag`, `ping`, `carry`, `camping`, `grind`, `meta`, `rank`, `objective`, `farming`, `feed`, `noob`, dan `cooldown`.
Istilah dan arti disimpan bersama di [`data/gaming_terms.txt`](data/gaming_terms.txt), lalu dibaca oleh aplikasi C++ dan web.

## Fitur Desktop

- **Panel data opsional**: secara default hanya pencarian dan hasil yang tampil; tombol *Tampilkan Panel* membuka inspector, visual pohon, form tambah istilah, glossary, dan riwayat.
- **Autosuggest + fuzzy search**: saran muncul saat mengetik; klik saran atau tekan `Enter` untuk memilih saran teratas, dan typo seperti `cluth` tetap diarahkan ke `clutch`.
- **Riwayat pencarian**: kata yang pernah dicari tampil sebagai chip yang bisa diklik.
- **Daftar istilah**: tombol *Lihat Semua Istilah* membuka seluruh isi kamus sebagai chip.
- **Data Structure Inspector**: menampilkan algoritma aktif, rute pencarian node (root/left/right beserta warna RED/BLACK), kedalaman node, bucket, panjang chain, load factor, dan waktu eksekusi.
- **Visualisasi pohon**: diagram mini Red-Black Tree dengan label key di setiap node, lingkaran merah/hitam, garis parent-child, serta sorotan rute dan node hasil. Kata rahasia yang ditemukan ikut dimasukkan sebagai node khusus (label/ring kuning) agar rutenya terlihat; arahkan kursor ke node untuk detail lengkap.
- **Tambah istilah (CRUD)**: form untuk menambah istilah baru; pohon langsung diperbarui dan panel menampilkan jumlah rotasi/recoloring Insert Fix-up, atau info rehash saat memakai Hash Map.
- **Switch Engine**: bandingkan Red-Black Tree dan Custom Hash Map secara langsung.
- **About & Hint**: tombol `?` di kanan atas membuka penjelasan aplikasi dan petunjuk Easter Egg.
- **Window resizable** dengan layout adaptif: dua kolom pada layar lebar, menumpuk pada layar sempit, plus scroll vertikal.

## Easter Egg

Setiap aksi Easter Egg adalah class turunan dari abstract `EasterEgg` (lihat
[`include/Eggs.hpp`](include/Eggs.hpp)); efek dipilih lewat virtual dispatch,
bukan rantai `if (key == ...)`. Instance dimiliki oleh `EggRegistry`, sedangkan
node Red-Black Tree dan Hash Map hanya menyimpan pointer non-owning.

Istilah kamus biasa hanya menampilkan penjelasan. Easter Egg layar penuh muncul
saat mencari frasa rahasia berikut:
- `clutch or kick` (clutch)
- `defeat` (defeat)
- `respawn point` (respawn)
- `reflex` (reflex)
- `gg ez`
- `one tap`
- `headshot`
- `boss fight`
- `konami code`
- `ultimate`
- `glitch`
- `loot box`
- `pay to win`
- `ace`
- `wipe`
- `speedrun`
- `toxic`
- `combo`

`clutch` dan `respawn` sengaja tidak dipakai sebagai frasa rahasia karena
keduanya sudah menjadi istilah kamus; pemicunya memakai frasa yang lebih
spesifik agar pencarian istilah normal tetap berfungsi.

Cari kata rahasia tersebut untuk memunculkan animasi Easter Egg yang memenuhi layar. Keluar dengan tombol **EXIT** atau `Esc`.

## Build dan Jalankan (Desktop C++)

Prasyarat: `g++` dengan C++17 dan SDL2 (mis. paket `libsdl2-dev`). Dear ImGui sudah disertakan di `libs/`.

Jalankan dari root proyek agar aplikasi dapat menemukan file kamus bersama.

```bash
make
make run
```

## Versi Web

Halaman awal menampilkan kolom pencarian di tengah. Penjelasan istilah tampil setelah pencarian dilakukan.

```powershell
python -m http.server 8080
```
