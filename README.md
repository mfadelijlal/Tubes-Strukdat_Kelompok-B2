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
