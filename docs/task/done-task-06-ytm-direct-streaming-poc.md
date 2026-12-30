# Task 06 — PoC YTM Direct Streaming

> **Status:** Done<br>
> **Diselesaikan:** 30 Desember 2026 — sesi `vibrant-forge-70` (`./tmp/vibrant-forge-70`), task 18/18, review 0/0, runner `codex`, git user Triana Yulianto <triana.yulianto@tonjoo.com><br>
> **Tanggal:** 30 Desember 2026<br>
> **Prasyarat:** Playback YTM berbasis file, pemilihan AAC/Opus dan pengambilan rentang byte tersedia di kode.<br>
> **Cakupan:** YouTube Music (YTM) pada simulator dan AP80, AAC dan Opus.

## Ringkasan

Buktikan bahwa satu lagu YTM dapat diputar dan di-seek dengan RAM terbatas tanpa menulis audio ke SD Card, lalu lanjut ke lagu berikutnya tanpa kebocoran resource. Ukur hasil pada perangkat, bukan hanya simulator. Developer memilih kedua format sejak PoC.

## Keputusan desain dan batas cakupan

- **Aktivasi yang disetujui developer:** build uji khusus Direct untuk playback online YTM. Build biasa tetap Cached sebagai pembanding dan jalur kembali. Tidak ada pemilih mode saat aplikasi berjalan. Catat identitas build dan mode aktual pada setiap pengujian.
- Ikuti preferensi kualitas dan fallback antarformat YTM. Catat format aktual, bukan hanya pilihan pengguna. Jangan fallback ke file saat Direct gagal.
- Gunakan satu ring buffer generik untuk audio terkompresi, kapasitas awal 1 MiB. Ini bukan batas total RAM: ukur juga decoder, indeks, jaringan dan thread. Dilarang menyimpan seluruh lagu sebagai pengganti ring buffer.
- Tidak ada prefetch audio lagu berikutnya di RAM maupun disk pada jalur Direct. Pertahankan navigasi queue dan lanjut otomatis; transisi tanpa jeda bukan target.
- Di luar cakupan: integrasi provider lain, perubahan Radio, download offline, format cache dan perubahan UI. Target nol tulis berlaku untuk payload audio termasuk file sementara, bukan metadata biasa.

## Dasar teknis

Semua lokasi berikut relatif terhadap `sonix-player/src/`.

| Lokasi | Implikasi |
|---|---|
| `system/streaming/ytm.h:63-64`, `system/streaming/ytm.c:1721-1733` | AAC-LC itag 140 dan Opus VBR itag 251; resolver mencoba format pilihan lebih dulu. |
| `system/streaming/ytmcache_file.c:58-88,183-205`, `system/streaming/ytmcache.c:493-502` | Cached meminta rentang byte lalu mengubah MP4 terfragmentasi menjadi ADTS atau WebM menjadi Ogg Opus. Offset hasil konversi bukan acuan untuk meminta byte sumber. |
| `system/streaming/ytmcache_file.c:34-47` | Cached membedakan batas waktu mulai, pengisian ulang dan pembatalan. Gunakan sebagai pembanding saat menguji gangguan. |
| `system/streaming/radio.c:1771-1786,1906` | Contoh penulis menunggu ruang dan posisi melingkar. Ambil polanya tanpa mengubah Radio. |
| `system/decode/decode.h:61`, `system/audio/audio.c:3609-3626` | Pembukaan decoder memakai path. Pisahkan sumber baca Direct tanpa mengganggu pembukaan file biasa. |
| `gui/streaming/ytmpage.c:723-776,857-870` | Identitas track dan kesiapan cache terkait path. Pisahkan navigasi antrean dari keputusan mengunduh. |

## Alur pengguna dan perilaku gagal

1. Pengguna memilih lagu. Resolve format dan URL, buka sumber baca RAM, lalu mulai playback setelah data cukup untuk decoder. Jangan mensyaratkan file cache. Ukur waktu sampai audio pertama.
2. Worker mengisi ruang kosong; saat penuh tunggu, jangan timpa data yang belum dibaca. Pause mempertahankan posisi. Saat kosong sementara, tahan progres dan rebuffer; bedakan dari akhir stream dan error.
3. Seek maju/mundur menggunakan informasi waktu dan indeks container per format, bukan perkiraan bitrate. Bila data tidak tersedia, minta rentang byte yang diperlukan, validasi posisi respons, pulihkan state decoder dan buang hasil permintaan lama. Respons yang mengabaikan Range tidak boleh diputar sebagai offset tujuan.
4. Jika seek gagal, pertahankan posisi valid bila memungkinkan atau laporkan kegagalan. Jika jaringan macet, batasi waktu tunggu dan percobaan ulang; pengguna tetap dapat stop atau skip. Jangan log URL bertanda tangan, token atau kredensial.
5. Stop, next dan previous membatalkan pembacaan serta membangunkan thread yang menunggu. Lepas koneksi, decoder dan buffer lama sebelum memakai ulang resource. Pada akhir normal, habiskan audio tersisa lalu lanjut sesuai queue.

## Kontrak sumber Direct

- **Identitas:** pilih decoder berdasarkan format aktual, bukan ekstensi path antrean. Fallback antarformat berlaku saat memilih sumber. Jangan menyambung byte dari dua format atau memakai ulang indeks format lain.
- **Seek:** petakan waktu tujuan ke titik mulai decode dalam MP4 sumber untuk AAC atau WebM sumber untuk Opus. Bila perlu, decode dari titik sebelumnya dan buang sampel sebelum tujuan. Jangan tampilkan seek berhasil sebelum audio pada posisi baru siap.
- **Validasi:** untuk permintaan parsial, terima hanya respons 206 dengan `Content-Range` yang cocok dengan rentang permintaan dan ukuran sumber, serta panjang payload yang sesuai. Tolak respons 200, offset salah meski panjang benar, dan payload terpotong sebelum memasukkan data ke buffer.
- **Pembatalan:** setiap hasil baca terikat pada track dan operasi seek yang memintanya. Setelah seek baru, skip atau stop, hasil lama tidak boleh mengisi buffer aktif, mengubah progres, memicu error pada lagu baru atau memajukan antrean.
- **Gangguan:** tetapkan dan catat batas waktu mulai, batas tanpa kemajuan data, jumlah retry dan batas total pemulihan sebelum uji. Hitung batas pemulihan dari kegagalan pertama, bukan dari retry terakhir. Stop dan skip tidak menunggu retry berikutnya. Hanya akhir normal yang memicu lanjut otomatis.
- **RAM:** catat batas alokasi untuk indeks, potongan respons jaringan dan konversi container di luar ring 1 MiB. Jika batas terlampaui, laporkan gagal tanpa menampung seluruh lagu atau beralih ke file.

## Keputusan Data

- **Environment:** simulator dan AP80 uji; data pengguna diperlakukan sebagai berharga.
- **Verdict:** tidak dikerjakan.
- **Radius:** cache YTM, unduhan offline, akun dan library pengguna di SD Card.
- **Operasi tercakup:** tidak ada penghapusan, reset atau migrasi. Gunakan lagu yang belum tercache dan media uji terpisah untuk pembanding Cached. Jangan membersihkan cache pengguna untuk menguji Direct.

## Kriteria penerimaan

Jalankan matriks AAC dan Opus di simulator serta AP80. Verifikasi format aktual tiap sesi; fallback antarformat tidak menghitung kelulusan format yang tidak dimainkan.

| Skenario | Bukti lulus |
|---|---|
| Pemutaran normal | Putar antrean 60 menit per format per lingkungan pada jaringan stabil. Tidak ada stutter, crash atau deadlock. Catat waktu mulai, jumlah underrun, CPU, RAM awal/puncak/akhir dan sampel per menit. Setelah pemanasan tidak ada pertumbuhan berulang tiap ganti lagu; worker dan koneksi kembali ke baseline setelah stop. |
| Nol tulis audio | Telusuri operasi tulis file selama play, seek, skip dan gagal koneksi termasuk file sementara dan prefetch. Nol byte payload audio ke SD Card; pemeriksaan isi direktori akhir saja tidak cukup. |
| Kontrol | Pause hingga buffer penuh lalu resume dari posisi sama. Uji next, previous, akhir otomatis dan skip cepat saat rebuffer. Tidak ada audio lama setelah pergantian, durasi dan progres sesuai track aktif. |
| Seek | Gunakan track lebih besar dari buffer. Uji maju, mundur ke data yang sudah terbuang dan dekat akhir. Bandingkan audio dan progres dengan referensi Cached pada timestamp yang sama; target selisih maksimal 1 detik. Uji Range diabaikan sebagai kasus gagal. |
| Gangguan | Putus sampai buffer kosong lalu pulihkan sebelum batas pemulihan; playback lanjut tanpa lompatan. Putus melewati batas menghasilkan error tanpa maju otomatis. Ulangi dengan stop dan skip saat menunggu; catat waktu respons dan pastikan tidak menunggu timeout jaringan. |
| Respons salah atau terlambat | Simulasikan 200 untuk Range parsial, 206 dengan offset salah, payload pendek, dan respons seek pertama yang tiba setelah seek kedua. Tidak ada byte salah yang diteruskan ke decoder; hanya operasi aktif boleh menentukan posisi. |
| Regresi | Build biasa tetap memutar YTM Cached kedua format, file lokal dan Radio. Uji host untuk wrap, penuh/kosong, EOF, pembatalan dan respons usang; jalankan `make test` dan `sh tests/run.sh` dari `sonix-player/`. |

## Bukti dan keputusan kelayakan

Pisahkan empat hasil Direct: simulator × AAC, simulator × Opus, AP80 × AAC dan AP80 × Opus. Bandingkan dengan Cached memakai revisi kode, track, format aktual dan kondisi jaringan yang sama. Jalankan uji gangguan terpisah dari sesi stabil 60 menit.

Untuk tiap hasil, lampirkan identitas build, format aktual, durasi, kondisi jaringan, batas retry, metrik dan bukti penelusuran tulis. Ukur waktu mulai dari pemilihan lagu sampai audio pertama keluar. Ambil baseline RAM, worker dan koneksi sebelum play; bandingkan lagi setelah stop saat player kembali idle. Konfirmasi alat penelusuran mendeteksi tulis audio pada Cached di media uji sebelum menerima hasil nol tulis Direct.

- **Lulus:** keempat kombinasi memenuhi kriteria, tes host dan regresi lulus. Laporkan biaya CPU, RAM dan waktu mulai dibanding Cached; angka ini bukan ambang performa tambahan.
- **Gagal:** ada pelanggaran teramati. Sebutkan lingkungan, format, skenario dan bukti yang dapat diulang.
- **Belum terverifikasi:** pengujian atau bukti wajib belum lengkap. Jangan anggap hasil simulator mewakili AP80 atau fallback mewakili format pilihan.

Jangan perluas ke provider lain sebelum PoC lulus.

## Urutan pekerjaan

1. Petakan operasi baca, indeks dan seek yang dibutuhkan kedua decoder. Ukur baseline Cached dengan track uji yang sama.
2. Bangun ring buffer generik dan tes host untuk sinkronisasi, pembatalan dan batas memori.
3. Integrasikan sumber YTM Direct, kontrol Range dan adapter decoder AAC serta Opus. Pertahankan jalur file.
4. Hubungkan queue, progres dan pemulihan jaringan; pastikan worker cache tidak menulis audio Direct.
5. Jalankan matriks penerimaan, laporkan perbandingan dengan baseline dan simpulkan kelayakan di AP80.

file plan ada di : ./tmp/vibrant-forge-70 (nama plan)
