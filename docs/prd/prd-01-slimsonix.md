# PRD 01 — SlimSonix: Sonix AP80 yang dipangkas

> **Status:** Draft<br>
> **Tanggal:** 31 Desember 2026<br>
> **Prasyarat:** branch `feat/poc-direct-streaming-ytm` @ `25ec9e4` (37 commit di depan `main`) menjadi titik awal; repo GitHub baru sudah dibuat developer.<br>
> **Cakupan:** pemangkasan fitur `sonix-player/` untuk pemakaian pribadi di Hidizs AP80 Pro Max, di repo baru terpisah.

## Ringkasan

SlimSonix adalah pemutar musik lokal dengan YouTube Music (YTM) dan radio. Pengerjaannya memangkas kode yang ada, bukan menulis ulang: fitur yang tidak dipakai dihapus satu kelompok demi satu kelompok, dan setiap kelompok berakhir pada build yang bisa dipakai sehari-hari.

Fitur yang tersisa harus berperilaku sama seperti sebelum dipangkas. PRD ini tidak menambah fitur, tidak mengubah desain dan tidak merapikan kode di luar yang diperlukan untuk melepas fitur.

## Tujuan dan ukuran

| Ukuran | Sekarang | Target |
|---|---|---|
| Kode yang dihapus | — | sekitar 95 ribu baris |
| Binary target (`sonix_player`) | 11,2 MB text | berkurang sekitar 0,9 MB |
| Memori statis (`.bss`) | 15,2 MB | berkurang sekitar 10 MB |

- Angka diukur dari `size` dan `nm`/object hasil build target di mesin developer pada 31 Desember 2026. Target adalah jumlah object milik fitur yang dibuang, jadi masih perkiraan.
- `.bss` adalah memori yang dicadangkan, bukan RAM yang pasti terpakai. Halaman yang tidak pernah disentuh mungkin tidak memakan RAM fisik. Dampak nyata dilihat dari `VmRSS` di perangkat, bukan dari angka ini.
- Sumber `.bss` terbesar di antara fitur yang dibuang: podcast 5,3 MB, Tidal 1,6 MB, Qobuz 1,1 MB, Audiobookshelf 1,1 MB.

## Fitur

### Tetap ada

| Area | Isi |
|---|---|
| Lokal | semua format, library, folder browser, search, queue, playlist, favorit, rating, statistik, lirik, cari tag dan cover online |
| Audiobook lokal | chapter, bookmark, kecepatan, progres, sleep timer audiobook |
| Online | YTM termasuk login akun, dan radio |
| Suara | semuanya: PEQ, AutoEq, graphic EQ, MSEB, Rockbox DSP, Tube Simulator, crossfeed, soundfield, balance, ReplayGain, setting DAC |
| Output | Bluetooth (TWS dan mode receiver), jack 3.5 / 4.4 mm, USB DAC, USB audio out |
| Jarak jauh | SonixLink, Wi-Fi transfer |
| Tampilan | semua skin, font, icon pack, layout Now Playing, Cover Flow, screensaver |
| Lainnya | file explorer, metronome, pengaturan daya, control centre, update |

Rantai DSP tidak disentuh sama sekali.

### Dibuang

| Tahap | Fitur |
|---|---|
| 1 | Game Boy, Flappy Bird, ebook |
| 2 | AirPlay, DLNA, Last.fm, ListenBrainz, Discover |
| 3 | Podcast, termasuk sleep timer podcast |
| 4 | Tidal, Qobuz, Subsonic / Navidrome |
| 5 | Audiobookshelf |

"Dibuang" berarti kode, layar, tile, tombol control centre, pengaturan, pekerjaan latar, test, key bahasa dan dokumentasinya ikut hilang. Tidak ada flag build untuk menghidupkannya kembali; riwayat git sudah cukup.

## Kode bersama yang tidak boleh ikut terhapus

Semua path relatif terhadap `sonix-player/src/`, kecuali disebut lain. Bagian ini adalah risiko utama pekerjaan ini.

| Kode | Mengapa harus tinggal | Tindakan |
|---|---|---|
| `system/ebook/epub_zip.*`, `epub_arena.*` | Dipakai installer update untuk membuka paket zip (`system/device/sonixpkg.c:15-16,353-356`). Jika hilang, update rusak. | Pindahkan ke luar `ebook/` **sebelum** ebook dihapus |
| `system/image/miniz/` | Dipakai `metadata.c`, `sonixpkg.c` dan pembaca zip. Berbeda dari `gb/miniz/`, yang ikut terbuang bersama Game Boy. | Jangan disentuh |
| `PODCASTDL_FOLDER` (`"Podcast"`, `system/streaming/podcastdl.h:23`) | Mengecualikan folder `Podcast` dari scan musik (`gui/library/libraryscan.c:184`, `system/library/library.c:5694,5798,6466`). Jika hilang, episode lama masuk ke library. | Pindahkan konstanta ke `library`; pengecualian tetap berlaku |
| `gui/streaming/qobuzart.*` | Pemuat cover untuk YTM dan `streampage_art`, walau namanya Qobuz. | Ganti nama jadi netral. Folder cache `.local/qobuz-art` tetap |
| `streamcache_store`, `streamcache_fetch`, `streamcache_dash`, `streamsync`, `streamturn`, `streampage_*` | Dipakai YTM; `streamturn` juga dipakai Wi-Fi transfer. | Pertahankan strukturnya walau tinggal satu pemakai |
| `system/streaming/xmltext.*`, `onair.*`, `system/net/hls.*` | Dipakai radio. `xmltext` juga dipakai podcast. | Jangan dihapus |
| `AUDIOBOOK_ABS_SYNC` dan kolom `resume_*` (`system/library/audiobookdb.c:238-251`) | Skema `audiobooks.db` dipakai bersama audiobook lokal. | Skema dan versinya tidak diubah; hanya fungsi sinkronisasi server yang dihapus |
| Daftar nama file di `system/device/factoryreset.c:189-192` dan `KEEP` (l.301) | Reset pabrik harus tetap menghapus token lama milik Tidal, Last.fm, ListenBrainz dan Audiobookshelf. | Pertahankan nama filenya walau fiturnya hilang |
| Daftar `PRIVATE` di `ap80/make_sdcard.sh:61-65` | Mencegah file login masuk ke paket rilis. | Jangan dikurangi |

`streamkeys`, `hibykeys`, `hibytidal`, `tidalsource`, aturan `STREAMKEYS_KEY` di `Makefile` dan `sonix-player/tools/seal_streamkeys.py` hanya melayani Tidal, Qobuz, podcast dan Last.fm. YTM tidak memakainya. Semuanya dihapus pada tahap 4, setelah keempat pemakainya hilang.

## Titik sambung yang harus dilepas

Fitur yang dibuang tidak hanya hidup di foldernya sendiri:

- **Menu:** `gui/shell/morepage.c`, `gui/streaming/streaming.c`, `gui/wireless/wireless.c`, `gui/shell/gui.c`, `gui/settings/musicsettings.c`.
- **Now Playing dan menu lagu:** `gui/nowplaying/player.c`, `trackmenu.c`, `cover.c`, `podplayer.*`.
- **Control centre dan top bar:** `gui/shell/quickpanel.c`, `topbar.c`, `powermenu.c`.
- **Playback:** `system/playback/device_state.c`, `system/playback/audiobook.c`, `system/library/playcount.c`.
- **Perangkat:** `main.c`, `system/device/{power,system,usb,firmware,factoryreset}.c`, `system/net/wifi.c`.
- **Library:** `gui/library/playlistpage.c`, dan jalur virtual `subsonic:/` di `gui/library/browser.c`.
- **Lain-lain:** `gui/audio/metronomepage.c` (AirPlay).

Yang paling perlu dijaga adalah `power.c`, `system.c` dan `usb.c`. Di sana fitur yang dibuang ikut menentukan kapan perangkat boleh tidur, kapan Wi-Fi dimatikan dan kapan kartu aman dilepas. Saat satu syarat dilepas, syarat lain di ekspresi yang sama harus tetap bekerja.

## Perilaku setelah pemangkasan

1. **Tile dan tombol.** Halaman Streaming hanya berisi YTM dan Radio. Halaman More berisi DAC, File explorer dan Metronome. Tidak ada tile kosong atau tombol mati.
2. **Susunan tersimpan.** Config lama bisa menyebut tile atau tombol yang sudah tidak ada. Nama tak dikenal diabaikan, dan sisanya tetap pada urutannya.
3. **Queue tersimpan.** Bila queue atau lagu terakhir menunjuk ke file milik fitur yang dibuang, SlimSonix tetap menyala normal dan melewati entri yang tidak bisa diputar.
4. **Audiobook dari Audiobookshelf.** Buku yang sudah terunduh di `Audiobooks/Audiobookshelf/` tampil dan diputar sebagai buku lokal, tanpa sinkronisasi.
5. **Statistik.** Jumlah putar dan statistik tetap tercatat; hanya pengiriman ke Last.fm dan ListenBrainz yang hilang.
6. **Folder kartu.** SlimSonix tetap memakai folder `sonix/` dan `.local/`, sehingga pengaturan, library, login YTM dan favorit radio langsung terbawa.

## Repo baru dan update

- Repo baru membawa seluruh riwayat git dari titik awal di atas. `LICENSE` (GPL v3) dan kredit yang ada tetap dipertahankan.
- Repo `sonix-ap80` tidak diubah oleh PRD ini. Dokumen ini hanya ada di repo SlimSonix (`~/Project/slimsonix`).
- Hari ini aplikasi mencari update di `Fos4ity/sonix-ap80` (`system/device/sonixpkg.h:31-35`). Tanpa perubahan, **versi lengkap bisa menimpa SlimSonix**. Karena itu identitas update diganti sebelum fitur pertama dihapus:

| Nilai | Baru |
|---|---|
| Repo | repo SlimSonix (lihat Pertanyaan terbuka) |
| Awalan tag | `slim-v` |
| Versi awal | `1.0.0` |
| Nama paket | `slimsonix-sdcard.zip`, juga di `ap80/make_sdcard.sh` dan workflow CI |

- Awalan tag yang berbeda adalah pengaman kedua: rilis `ap80-v*` tidak dikenali sebagai update SlimSonix.
- Config `[update] repo` di kartu mengalahkan nilai bawaan (`system/device/ota.c:386-387`). Pastikan kunci itu tidak terisi di perangkat.
- User-Agent MusicBrainz dan Cover Art Archive di `system/library/musicbrainz.c:19,24` ikut menunjuk ke repo baru.
- Konsekuensi yang diterima: perbaikan dari Sonix upstream dan `sonix-ap80` harus diambil manual per commit, dan akan makin sering bentrok.

## Tahapan

Satu tahap selesai sebelum tahap berikutnya dimulai. Satu fitur dihapus dalam satu commit atau lebih, tidak dicampur dengan fitur lain.

### Tahap 0 — Fondasi
- Repo baru terisi, CI menghasilkan paket, identitas update sudah diganti.
- Catat baseline: hasil semua gate, `size` binary target, dan `VmRSS` di perangkat pada tiga keadaan: Home, memutar FLAC lokal, memutar YTM.

### Tahap 1 — Game Boy, Flappy Bird, ebook
- Pindahkan pembaca zip dan arena dulu, lalu buktikan update masih bisa membuka paket.
- Setelah `gb/` hilang tidak ada lagi C++ di aplikasi. Aturan compile C++, `GB_*` dan `-static-libstdc++` di `Makefile` dilepas.

### Tahap 2 — AirPlay, DLNA, scrobbling, Discover
- SonixLink, Wi-Fi transfer dan mode Bluetooth receiver diuji ulang karena berbagi control centre dan pengaturan daya.

### Tahap 3 — Podcast
- Pindahkan konstanta folder `Podcast` dulu. Ini penghematan `.bss` terbesar.

### Tahap 4 — Tidal, Qobuz, Subsonic
- Ganti nama `qobuzart` dulu. Hapus `streamkeys` dan kerabatnya di akhir tahap.
- YTM dan radio diuji penuh.

### Tahap 5 — Audiobookshelf
- Hapus juga harness `tools/audiobookshelf-*`, mock, fixture dan `tools/abs-ui-calibrate.sh`. `tools/audiobook-host-smoke.sh` dan `tools/lib/host-smoke.sh` tetap dipakai.
- Audiobook lokal diuji penuh.

### Tahap 6 — Penutup
- Hapus key bahasa yang tidak lagi dipakai dari semua bahasa di R1 dan R3PII. `scripts/check_languages.py` tidak mendeteksi key yang tidak terpakai, dan sebagian key dipanggil lewat tabel, jadi setiap key dicari dulu di kode sebelum dihapus.
- Hapus ikon bawaan yang tidak lagi dirujuk. File ikon di dalam skin dan icon pack dibiarkan.
- Sesuaikan `README.md`, `FEATURES.md`, `AGENTS.md` dan `ap80/BUILD.md`.
- Ukur ulang dan bandingkan dengan baseline tahap 0.

## Verifikasi

**Setiap tahap**, dari `sonix-player/`: `make test`, `sh tests/run.sh`, `make host`, `make target` (termasuk pemeriksaan ABI). Ditambah `bash tools/audiobook-host-smoke.sh` dari root. Test yang khusus menguji fitur yang dibuang dihapus bersama fiturnya. Test milik fitur yang tersisa tidak boleh dilemahkan supaya lolos.

**Pencarian sisa:** setelah satu fitur dihapus, tidak ada lagi include, simbol atau tile miliknya, kecuali yang tercantum di *Kode bersama*.

**Di perangkat, setiap tahap:**

- [ ] Menyala dari kartu yang sebelumnya dipakai Sonix lengkap, tanpa kehilangan pengaturan.
- [ ] FLAC lokal: putar, seek, next, gapless.
- [ ] YTM: login masih berlaku, cari, putar, lanjut ke lagu berikutnya.
- [ ] Radio: satu stasiun biasa dan satu stasiun HLS.
- [ ] PEQ dan Tube Simulator terdengar bekerja lewat jack dan TWS.
- [ ] Mode Bluetooth receiver berperilaku sama dengan baseline.
- [ ] SonixLink: tersambung, melihat library, mengontrol playback.
- [ ] Audiobook lokal melanjutkan dari posisi terakhir.
- [ ] Layar mati lalu tidur; Wi-Fi mati saat tidak dipakai dan tetap hidup selama YTM atau radio diputar.
- [ ] Kartu dilepas dan dipasang lagi saat idle, dan mode USB ke komputer, tidak membuat aplikasi macet.
- [ ] Tiga skin (Mosaic, Not a Thing, Glass) dengan *Whole skin* aktif tampil utuh.

**Sekali, di tahap 0 dan diulang setelah tahap 1:** update dari satu rilis uji SlimSonix ke rilis berikutnya berhasil lewat aplikasi.

`FEATURES.md` mencatat mode Bluetooth receiver belum pernah dikonfirmasi di AP80 Pro Max. Hasil uji tahap 0 menjadi pembanding: bila sudah rusak sejak baseline, itu bukan regresi dan memperbaikinya di luar cakupan PRD ini.

## Kriteria selesai

1. Semua fitur di *Dibuang* hilang, dan semua fitur di *Tetap ada* lolos daftar uji perangkat.
2. Semua gate hijau pada commit akhir.
3. Aplikasi hanya mencari update di repo SlimSonix.
4. Tidak ada file data milik fitur yang dibuang yang dihapus atau diubah oleh SlimSonix saat pemakaian normal.
5. Kembali ke Sonix lengkap di kartu yang sama masih berfungsi, dengan data podcast, Audiobookshelf dan game masih ada.
6. Ukuran akhir dicatat berdampingan dengan baseline.

## Keputusan Data

- **Tier:** vm-prod (tidak ada penanda mesin dev; data di kartu dianggap berharga).
- **Environment:** bukan dev machine. Data yang dimaksud ada di SD card perangkat pribadi developer.
- **Verdict:** tidak dikerjakan.
- **Radius:** tidak ada data yang dihapus, dimigrasikan atau diubah skemanya.
- **Target lintas-project (khusus Tier 2):** tidak ada.
- **Operasi tercakup:** tidak ada. Reset pabrik yang dijalankan sendiri oleh pengguna tetap bekerja seperti sekarang.
- **Pemulihan:** tidak diperlukan. Salin kartu ke komputer sebelum tahap 0 sebagai pengaman.
- **Dikecualikan:** perintah host-wide apa pun dan 3 hard-stop.

Setelah yakin tidak kembali ke Sonix lengkap, developer boleh menghapus sendiri dari kartu:

| Lokasi | Isi |
|---|---|
| `.local/podcast.db`, folder `Podcast/` | langganan dan episode podcast |
| `.local/subsonic-cache/` | cache Subsonic |
| `.local/audiobookshelf-downloads.db` | antrean unduhan Audiobookshelf |
| `.local/gearboy-cache/` | cache daftar game |
| `Games/Saves/` | **save game**, tidak bisa dibuat ulang |
| `tidal_session.ini`, `lastfm.session`, `listenbrainz.session`, `audiobookshelf_profiles.ini`, `streaming-keys.*` di `sonix/` | login dan kunci layanan |

Jangan hapus `.local/audiobooks.db`, `.local/library.db`, `.local/radio.db` atau `.local/qobuz-art/`; semuanya masih dipakai.

## Out of Scope

- Merapikan file besar atau menyatukan komponen UI yang berulang.
- Mengubah mode YTM Cached/Direct, PEQ, Tube Simulator atau rantai audio lain.
- Menghapus dukungan perangkat R1 dan R3PII atau `sonix-packer/`; aset R3PII masih dipakai paket AP80 (`ap80/make_sdcard.sh:22`).
- Mengubah boot menu, firmware HiBy atau kernel.
- Memperbaiki bug lama yang sudah ada di baseline.

## Langkah Manual Developer

1. Commit dokumen ini di repo SlimSonix sebelum tahap 0.
2. Buat repo GitHub kosong untuk SlimSonix dan beri tahu namanya.
3. Salin isi SD card ke komputer sebelum memasang build pertama.
4. Jalankan daftar uji perangkat di akhir setiap tahap.

## Pertanyaan terbuka

1. **Nama repo baru.** Usulan: `trianayulianto/slimsonix`. Nilai ini masuk ke identitas update di tahap 0.

## Referensi

- `sonix-player/src/system/device/sonixpkg.h`, `sonixpkg.c`, `ota.c`, `factoryreset.c`
- `sonix-player/src/gui/shell/morepage.c`, `quickpanel.c`; `sonix-player/src/gui/streaming/streaming.c`
- `sonix-player/src/system/playback/device_state.c`, `audiobook.c`; `sonix-player/src/system/library/audiobookdb.c`
- `sonix-player/Makefile`, `ap80/make_sdcard.sh`, `scripts/check_languages.py`, `.github/workflows/player-build.yml`
- `README.md` §"What you get", `FEATURES.md` §"On the Hidizs AP80 Pro Max", `docs/coding-standard.md`
<!-- tca-plan-session: ./tmp/lean-otter-27/ (2026-12-31) -->
