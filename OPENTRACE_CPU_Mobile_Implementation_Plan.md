# OPENTRACE CPU Mobile — Implementation Plan

**Versi dokumen:** 1.0  
**Status:** Rencana implementasi / menunggu persetujuan sebelum coding  
**Produk:** OPENTRACE CPU Mobile  
**Prioritas platform:** Android-first  
**Platform masa depan:** iOS (arsitektur disiapkan, implementasi penuh ditunda)  
**Benchmark engine:** C++20  
**Application ID Android:** `com.andrajeff.cpubenchmark`  
**Bundle ID iOS:** `com.andrajeff.cpubenchmark`

---

## 0. Aturan Utama Implementasi

Dokumen ini menjadi batas implementasi untuk AI coding agent. Jangan menambahkan fitur, mengubah metodologi, atau mengganti teknologi yang sudah dikunci tanpa mengajukan proposal perubahan dan menunggu persetujuan.

### 0.1 Prinsip pengerjaan

1. Prioritas teknis tertinggi adalah **Benchmark Engine C++20**, bukan tampilan Flutter.
2. Engine harus independen dari Flutter dan dapat diuji melalui native test harness.
3. Integrasi Flutter dilakukan melalui FFI dengan antarmuka C ABI yang stabil.
4. Android adalah target implementasi dan penyelesaian utama.
5. iOS disiapkan melalui pemisahan platform dan kontrak antarmuka, tetapi tidak boleh menghambat penyelesaian Android.
6. Flutter UI/UX dibuat cukup sebagai aplikasi dasar yang berfungsi. Jangan mengunci detail estetika, layout, animasi, atau navigasi secara berlebihan karena pengembangan UI lanjutan diserahkan kepada pengembang berikutnya.
7. Semua benchmark berjalan secara offline dan lokal.
8. Hasil utama berupa raw metrics. **Tidak ada aggregate score.**
9. Jangan mengarang hasil build, test, kompatibilitas, atau benchmark. Semua verifikasi harus diberi status `VERIFIED`, `NOT TESTED`, `BLOCKED`, atau `FAILED`.
10. Jangan menyatakan aplikasi telah teruji pada perangkat fisik jika pengujian tersebut tidak benar-benar dilakukan.

### 0.2 Peran dan batas tanggung jawab

**Inisiator proyek (pemilik repository awal):**
- Mengembangkan fondasi proyek menggunakan AI sampai tahap yang ditetapkan dokumen ini.
- Membangun engine, test harness, FFI, integrasi Android, dan Flutter application shell.
- Menyiapkan dokumentasi serta source code awal untuk dipublikasikan ke GitHub.
- Tidak diwajibkan melakukan pengujian fisik lintas perangkat.
- Setelah source awal dipublikasikan, tidak berkewajiban mengembangkan, menguji, memperbaiki, atau menggabungkan perubahan dari fork pihak lain.

**Pengembang lanjutan (penerima fork):**
- Melakukan fork repository.
- Bebas mengembangkan UI/UX dan fitur lanjutan.
- Bertanggung jawab atas pengujian fisik, penemuan bug, dan perbaikan pada fork miliknya.
- Bebas mengubah implementasi pada fork sesuai kebutuhan, dengan tetap memperhatikan lisensi dan atribusi proyek.

Tidak ada kewajiban bagi inisiator untuk menerima Pull Request atau memelihara fork pihak lain.

### 0.3 Protokol AI coding

Sebelum setiap milestone:
- Baca kembali bagian plan yang relevan.
- Sebutkan target platform/OS.
- Sebutkan mesin dan environment build yang benar-benar tersedia.
- Sebutkan artefak yang akan dibuat.
- Minta persetujuan sebelum menjalankan build yang menghasilkan artefak platform tertentu.

Pada akhir setiap milestone, laporkan:
1. File yang dibuat.
2. File yang diubah.
3. Dependency baru beserta alasan.
4. Keputusan teknis yang diambil.
5. Perintah build/test yang dijalankan dan hasil aktual.
6. Hal yang belum diuji atau terhalang.
7. Known issues.
8. Status acceptance checklist.
9. Usulan milestone berikutnya.

Jangan lanjut ke milestone berikutnya sebelum ada persetujuan manusia.

Pada setiap tahap besar, perbarui:
- `CURRENT_STATUS.md`
- `SESSION_SUMMARY.md`

Kedua file tersebut wajib disiapkan agar pekerjaan dapat dilanjutkan pada sesi atau akun ChatGPT lain.

---

## 1. Tujuan dan Ruang Lingkup

### 1.1 Tujuan

Membangun aplikasi benchmark CPU mobile yang mengukur performa komputasi melalui tiga workload sintetis yang konsisten dan dapat divalidasi:

- Integer-oriented workload: Sieve of Eratosthenes.
- Floating-point workload: Matrix Multiplication FP64.
- Cryptographic hashing workload: SHA-256.

Aplikasi menyediakan:
- Quick Test.
- Standard Benchmark.
- Stress Test terbatas.
- Single-core dan multi-core.
- Raw metrics.
- Informasi perangkat dan kondisi pengujian yang tersedia.
- Riwayat lokal.
- Ekspor JSON dan CSV.
- Antarmuka Flutter.
- Engine C++20 melalui FFI.

### 1.2 Bukan tujuan v1.0

Tidak termasuk:
- GPU, gaming, 3D rendering, AI/ML.
- Benchmark RAM bandwidth tersendiri.
- Storage, SSD/HDD, database, atau network benchmark.
- Battery-life benchmark.
- Online leaderboard.
- Login, akun, cloud, sinkronisasi, atau telemetry.
- Overclocking, undervolting, pengaturan voltage, atau fan control.
- Burn-in tanpa batas waktu.
- Pengunduhan workload dari jaringan.
- Aggregate score atau skor gabungan lintas workload.
- Perbandingan skor mobile dengan desktop seolah-olah keduanya setara.

---

## 2. Platform dan Compatibility Target

| Platform | Target | Status |
|---|---|---|
| Android | Android 10 / API 29 minimum | Target utama, implementasi penuh |
| iOS | iOS 15 minimum | Persiapan arsitektur; implementasi penuh ditunda |

### 2.1 Android

- `minSdk`: 29.
- Android application ID: `com.andrajeff.cpubenchmark`.
- Android namespace: `com.andrajeff.cpubenchmark`.
- Native integration menggunakan Kotlin/JNI dan C++.
- C++ engine tetap portable dan tidak bergantung pada API Android.
- Aplikasi tidak membutuhkan root.
- Benchmark berjalan di foreground.
- Tidak menggunakan background service untuk menjalankan benchmark.

### 2.2 iOS

- Minimum deployment target yang direncanakan: iOS 15.
- Bundle ID: `com.andrajeff.cpubenchmark`.
- Struktur Flutter dan C++ core harus memungkinkan target iOS diaktifkan kemudian.
- Hindari ketergantungan engine pada JNI, Android NDK API, atau Android-only headers.
- Siapkan platform abstraction untuk informasi perangkat, thermal state, lifecycle, dan kebutuhan sistem lainnya.
- Implementasi Swift/platform adapter iOS bukan syarat penyelesaian Android v1.0.
- Keterbatasan toolchain iOS pada mesin pengembangan harus dicatat; jangan mengklaim iOS build berhasil tanpa benar-benar diuji pada toolchain yang sesuai.

### 2.3 Aturan platform

- API yang tidak tersedia pada minimum OS harus memiliki fallback atau menampilkan `Unavailable`.
- Kegagalan membaca informasi perangkat atau sensor tidak boleh menggagalkan benchmark.
- Jangan mengarang CPU model, clock, suhu, jumlah core, RAM, atau data sensor.
- Jangan mengasumsikan seluruh core mobile memiliki performa identik.
- Jangan menerapkan faktor koreksi berdasarkan merek/vendor atau dugaan jenis core.

---

## 3. Technology Stack

| Komponen | Teknologi |
|---|---|
| UI/application | Flutter |
| Bahasa UI | Dart |
| Benchmark engine | C++20 |
| Flutter-native boundary | Dart FFI |
| Public native interface | C ABI (`extern "C"`) |
| Android platform adapter | Kotlin + JNI/NDK |
| iOS future adapter | Swift + native C/C++ interface |
| Android build | Gradle + Android NDK + CMake |
| Native tests | CTest atau test runner C++ yang sesuai |
| Dart tests | `flutter_test` |
| Integration tests | `integration_test` |
| Local structured data | JSON |
| Tabular export | CSV |

### 3.1 Versi toolchain

Versi Flutter SDK, Dart, Android Gradle Plugin, Gradle, Android NDK, CMake, Kotlin, dan compiler harus dipilih dan dikunci pada tahap Foundation setelah kompatibilitas toolchain aktual diverifikasi.

Jangan memilih versi hanya karena paling baru. Pilih kombinasi yang:
- Dapat membangun Android dengan minimum API 29.
- Mendukung penggunaan C++20 dan FFI.
- Tidak memerlukan dependency cloud.
- Dapat didokumentasikan dan direproduksi.

### 3.2 Aturan dependency

- Dependency minimal dan harus memiliki alasan teknis.
- Versi dependency dikunci.
- Tidak menambahkan analytics, crash telemetry, atau layanan cloud.
- Tidak menggunakan package yang mengubah atau mengintervensi hasil benchmark.
- Tidak memasukkan BLAS eksternal ke baseline Matrix.
- Tidak menggunakan implementasi SHA hardware-accelerated pada baseline portable.

---

## 4. Arsitektur dan Batas Modul

### 4.1 Gambaran arsitektur

```text
Flutter UI (Dart)
    |
    v
Flutter Application / State Management
    |
    v
Benchmark Repository / FFI Adapter (Dart)
    |
    v
Dart FFI
    |
    v
Stable C ABI
    |
    v
C++20 Benchmark Engine
    |-- Benchmark Scheduler
    |-- Workload: Sieve
    |-- Workload: Matrix
    |-- Workload: SHA-256
    |-- Worker Manager
    |-- Timing / Metrics
    |-- Validation
    |-- Cancellation
    |
    +---- Platform Abstraction Interface
                |
                +-- Android adapter (Kotlin/JNI)
                +-- iOS adapter (future Swift implementation)
```

### 4.2 Tanggung jawab C++ engine

C++ engine adalah pemilik seluruh logika pengukuran:
- Implementasi workload.
- Input dan seed deterministik.
- Warm-up.
- Pengukuran waktu.
- Scheduler Quick/Standard/Stress.
- Single-core dan multi-core worker policy.
- Pengelolaan thread.
- Validasi hasil.
- Perhitungan raw metrics.
- Median dan statistik run.
- Cancellation dan error state.
- Penentuan valid/tidak validnya hasil.

Dart tidak boleh:
- Menjalankan loop workload.
- Mengukur durasi benchmark.
- Menghitung GFLOPS, iterations/s, MB/s, atau hashes/s dari aktivitas UI.
- Mengatur thread native satu per satu.
- Mengubah hasil mentah menjadi skor buatan.
- Mengimplementasikan ulang algoritma benchmark.

### 4.3 Tanggung jawab Flutter/Dart

Flutter bertanggung jawab atas:
- Navigasi dan UI.
- Pemilihan mode benchmark.
- Menampilkan konfigurasi yang diizinkan.
- Memanggil engine melalui repository/FFI adapter.
- Menampilkan status dan progress.
- Menampilkan hasil tanpa mengubah nilai.
- Riwayat lokal dan pengelolaan report.
- Ekspor melalui mekanisme file/share platform.
- Tema dan preferensi aplikasi.
- Menampilkan peringatan dan error dari engine/platform.

### 4.4 Tanggung jawab platform adapter

Platform adapter hanya menyediakan data dan kemampuan OS yang memang dibutuhkan:
- Informasi OS dan versi.
- Identitas CPU bila tersedia.
- Logical processor count.
- RAM bila tersedia.
- Thermal status.
- App lifecycle/background state.
- Screen-awake/keep-screen-on selama benchmark.
- Mekanisme pemilihan lokasi ekspor atau berbagi file.

Platform adapter tidak boleh mengubah algoritma atau angka hasil benchmark.

---

## 5. Kontrak FFI dan C ABI

Kontrak FFI merupakan salah satu artefak terpenting karena menjadi batas kerja antara engine dan Flutter. API harus stabil, kecil, terdokumentasi, dan tidak mengekspos tipe C++ langsung kepada Dart.

### 5.1 Aturan ABI

- Gunakan fungsi C dengan `extern "C"`.
- Gunakan opaque engine handle.
- Gunakan tipe fixed-width seperti `uint32_t`, `uint64_t`, `int32_t`, dan `double`.
- Hindari `std::string`, `std::vector`, class C++, template, exception, dan STL object melintasi ABI.
- Jangan mengembalikan pointer ke memori sementara.
- Sediakan fungsi untuk membaca dan membebaskan buffer/hasil bila diperlukan.
- Semua error harus dikembalikan sebagai status/error code yang terdokumentasi.
- Exception C++ tidak boleh menyeberangi batas C ABI.
- Sediakan `engine_abi_version()` atau mekanisme versi ABI.
- Lifecycle handle harus eksplisit dan aman.

### 5.2 Kelompok fungsi yang dibutuhkan

Nama berikut merupakan rancangan API; nama final dapat disesuaikan saat implementasi, tetapi perilakunya harus dipertahankan.

| Fungsi konseptual | Tujuan |
|---|---|
| `engine_abi_version` | Membaca versi ABI |
| `engine_create` | Membuat instance engine |
| `engine_destroy` | Menghentikan dan membebaskan instance |
| `engine_get_capabilities` | Membaca kemampuan engine |
| `engine_get_system_snapshot` | Membaca informasi perangkat dari adapter |
| `engine_validate_config` | Memvalidasi konfigurasi sebelum mulai |
| `engine_start` | Memulai sesi benchmark |
| `engine_get_status` | Membaca state/progress/status |
| `engine_get_result` | Mengambil hasil lengkap setelah tersedia |
| `engine_cancel` | Meminta cancellation secara kooperatif |
| `engine_release_result` | Membebaskan result buffer bila API menggunakan alokasi native |

### 5.3 Model data lintas batas

Kontrak minimal harus mencakup:
- `BenchmarkConfig`
- `BenchmarkStatus`
- `BenchmarkProgress`
- `BenchmarkResult`
- `WorkloadResult`
- `RunResult`
- `SystemSnapshot`
- `BenchmarkWarning`
- `EngineError`

Setiap model harus memiliki:
- Definisi field.
- Tipe data.
- Satuan.
- Nullability/availability.
- Rentang nilai yang valid.
- Versi schema bila relevan.

### 5.4 Progress dan polling

- Flutter membaca status melalui polling berkala.
- Jangan mengirim callback Dart dari worker native secara sembarangan.
- Polling tidak boleh dilakukan pada setiap iterasi workload.
- Interval awal yang disarankan: sekitar 200–250 ms; finalisasi interval dilakukan setelah pengukuran overhead.
- Progress harus berasal dari scheduler engine, bukan perkiraan UI yang tidak memiliki dasar.
- UI harus tetap responsif selama engine bekerja.
- Jika engine sibuk, fungsi status harus aman dipanggil tanpa mengganggu pengukuran secara berarti.

### 5.5 Error handling

Minimal error category:
- Invalid handle.
- ABI mismatch.
- Invalid configuration.
- Engine busy.
- Worker creation failure.
- Allocation failure.
- Workload validation failure.
- Cancelled.
- Internal engine failure.
- Platform information unavailable.
- Serialization/export failure.

Pesan teknis dapat disimpan untuk log lokal, sementara UI menampilkan pesan yang dapat dipahami pengguna.

---

## 6. Benchmark Workloads

Tiga workload desktop dipertahankan sebagai baseline. Parameter workload tidak boleh berubah diam-diam.

### 6.1 Sieve of Eratosthenes

**Tujuan:** Integer-oriented computation, indexing, branch behavior, dan memory access.

| Parameter | Nilai |
|---|---|
| Algoritma | Sieve of Eratosthenes |
| Limit | 50.000.000 |
| Input | Fixed/deterministic profile |
| Alokasi utama | Di luar timed section |
| Metric | Iterations per second |
| Validasi | Prime count terhadap nilai referensi |

Ketentuan:
- Gunakan algoritma Sieve of Eratosthenes.
- Implementasi multi-core harus menggunakan pembagian kerja yang benar dan tervalidasi.
- Setiap worker memiliki rentang/segmen yang jelas.
- Tidak boleh ada data race.
- Hasil seluruh worker harus digabung dan divalidasi.
- Jangan mengganti workload dengan beberapa salinan yang saling berebut data.
- Representasi data dan strategi segmentasi harus didokumentasikan.
- Perhatikan keterbatasan memori perangkat mobile.

### 6.2 Matrix Multiplication

**Tujuan:** Floating-point throughput, cache/data locality, dan compiler vectorization behavior.

Operasi:

```text
C = A × B
C[i,j] = sum(A[i,k] × B[k,j])
```

| Parameter | Nilai |
|---|---|
| Precision | FP64 / `double` |
| Dimensi | 512 × 512 |
| Input | Deterministic seed |
| Alokasi | Di luar timed compute section |
| Metric | GFLOPS |
| Operation convention | 1 multiply + 1 add = 2 FLOP |
| Validation | Numerical tolerance + checksum |

Ketentuan:
- Storage layout harus konsisten dan didokumentasikan.
- Input harus deterministik.
- Validasi floating-point menggunakan tolerance yang sesuai.
- Output harus dikonsumsi agar komputasi tidak dihapus compiler.
- Tidak menggunakan GPU.
- Tidak menggunakan external BLAS pada baseline.
- Multi-core membagi rows/blocks tanpa output write overlap.
- Hindari false sharing jika memungkinkan.
- Catat jumlah worker.
- Tidak menerapkan optimasi yang mengubah semantik perhitungan.

### 6.3 SHA-256

**Tujuan:** Integer/bitwise throughput: XOR, shifts, rotations, additions, message schedule, dan compression rounds.

| Parameter | Nilai |
|---|---|
| Algoritma | SHA-256 |
| Input | Deterministic synthetic buffer |
| Buffer | 1 MiB per stream |
| Metric 1 | MB/s |
| Metric 2 | hashes/s |
| Validasi | Standard known vectors + digest validation |
| Acceleration | Portable baseline only |

Ketentuan:
- SHA-256 harus sesuai standar.
- Wajib lulus known test vectors, termasuk empty input, `abc`, dan vector panjang yang dikenal.
- Input buffer disiapkan sebelum timed section.
- Worker menggunakan buffer independen atau pembagian aman.
- Tidak ada disk I/O.
- Digest harus dikonsumsi dan divalidasi.
- Tidak menggunakan hash chaining yang tidak ditetapkan metodologi.
- **Tidak menggunakan ARM SHA extensions, SHA hardware acceleration, atau vendor-specific accelerated path.**
- Compiler optimization yang tidak mengubah semantik tetap diperbolehkan.
- Build metadata harus mencatat compiler, versi, build type, dan flags relevan.

---

## 7. Benchmark Modes dan Jadwal

### 7.1 Quick Test

Quick bersifat informasional, bukan hasil Standard resmi.

| Parameter | Nilai |
|---|---|
| Warm-up | 2 detik per workload/mode |
| Single-core | 10 detik, 1 run |
| Multi-core | 10 detik, 1 run |
| Repetition | Tidak ada median 3 run |
| Label | `Quick / Informational` |

### 7.2 Standard Benchmark

Standard mempertahankan metodologi desktop.

| Parameter | Nilai |
|---|---|
| Warm-up | 3 detik per workload/mode |
| Single-core | 15 detik × 3 run |
| Multi-core | 30 detik × 3 run |
| Break antar fase | 10 detik |
| Cooldown antar workload | 15 detik |
| Statistik utama | Median dari 3 valid runs |

Urutan:
1. Ambil system snapshot.
2. Periksa kondisi aplikasi dan aktivitas background yang dapat dideteksi.
3. Sieve warm-up.
4. Sieve single-core × 3.
5. Break 10 detik.
6. Sieve multi-core × 3.
7. Cooldown 15 detik.
8. Matrix warm-up.
9. Matrix single-core × 3.
10. Break 10 detik.
11. Matrix multi-core × 3.
12. Cooldown 15 detik.
13. SHA-256 warm-up.
14. SHA-256 single-core × 3.
15. Break 10 detik.
16. SHA-256 multi-core × 3.
17. Validasi seluruh output.
18. Hitung raw metrics dan median.
19. Simpan report.
20. Tampilkan hasil.

Estimasi durasi sekitar 8–9 menit, tetapi aplikasi harus menghitung estimasi berdasarkan jadwal dan overhead aktual. Jangan menjanjikan wall-clock duration yang persis.

Jika kurang dari tiga run valid, Standard Benchmark dinyatakan incomplete dan tidak boleh menerbitkan median resmi untuk kelompok hasil yang tidak lengkap.

### 7.3 Stress Test

| Parameter | Ketentuan |
|---|---|
| Default workload | Matrix Multiplication |
| Default duration | 15 menit |
| Maximum duration | 15 menit |
| Workload selection | Diizinkan |
| Auto-run | Tidak boleh |
| Cancellation | Wajib |
| Output | Throughput per interval dan perubahan performa |
| Status | Informational, bukan ranking score |

Stress Test bukan sertifikasi stabilitas hardware dan bukan burn-in tanpa batas.

---

## 8. Worker Policy dan Mobile CPU

### 8.1 Single-core

- Tepat satu compute worker.
- UI thread tidak melakukan komputasi.
- Worker dikelola engine.
- Tidak mewajibkan CPU affinity/pinning.

### 8.2 Multi-core

- Default otomatis mengikuti jumlah logical processors yang tersedia.
- Jumlah worker harus ditampilkan dan direkam.
- Tidak melakukan oversubscription secara default.
- Tidak melakukan core pinning/affinity.
- Perangkat dengan satu logical processor tetap harus dapat menjalankan mode ini dengan satu worker.
- Jangan menganggap logical processors setara performanya.

### 8.3 Heterogeneous cores

Perangkat mobile dapat menggunakan kombinasi performance core dan efficiency core.

Ketentuan:
- Tidak menerapkan multiplier atau koreksi skor berdasarkan asumsi jenis core.
- Tidak mengklaim semua worker memiliki performa sama.
- Catat jumlah worker dan informasi CPU yang tersedia.
- OS scheduler tetap menentukan penempatan thread.
- Perubahan performa akibat thermal/power policy dicatat sebagai kondisi pengujian bila datanya tersedia.

---

## 9. Timing dan Measurement Integrity

- Gunakan monotonic clock pada native engine, misalnya `std::chrono::steady_clock`.
- Jangan menggunakan wall-clock time untuk pengukuran performa.
- Warm-up tidak masuk score.
- Input preparation dan alokasi utama dikecualikan dari timed compute section.
- Worker dipersiapkan sebelum timed section bila memungkinkan.
- UI tidak diperbarui pada setiap iterasi.
- Tidak melakukan logging per iterasi.
- Validasi dilakukan di luar timed section kecuali validasi memang merupakan bagian definisi workload.
- Cancellation overhead tidak masuk score.
- Setiap run menyimpan actual elapsed time.
- Algoritma, ukuran input, precision, dan aturan perhitungan harus konsisten.
- Jika run gagal, jangan mengganti nilainya dengan nol atau nilai buatan.
- Run yang dibatalkan atau terinterupsi tidak boleh diperlakukan sebagai hasil valid.

---

## 10. Thermal, Lifecycle, dan Foreground Execution

### 10.1 Foreground-only

- Benchmark hanya berjalan ketika aplikasi berada di foreground.
- Tidak membuat background service untuk meneruskan benchmark.
- Screen-awake/keep-screen-on aktif selama benchmark berlangsung.
- Setelah benchmark selesai atau dibatalkan, screen-awake dilepas.
- Aplikasi harus menangani lifecycle event secara eksplisit.

### 10.2 Background/interruption

Jika aplikasi masuk background, kehilangan foreground, atau proses benchmark terinterupsi:
- Engine harus menerima interruption/cancellation request.
- Run yang sedang berlangsung ditandai interrupted/incomplete.
- Hasil incomplete tidak dimasukkan sebagai run valid.
- Jangan diam-diam melanjutkan run seolah tidak ada gangguan.
- Catat alasan interruption bila tersedia.

### 10.3 Thermal warning

- Android thermal status menggunakan API yang tersedia pada minimum API 29.
- Informasi thermal yang tidak tersedia ditandai `Unavailable`.
- iOS thermal state disiapkan melalui abstraction untuk implementasi mendatang.
- Thermal warning hanya berupa peringatan.
- Pengguna memutuskan melanjutkan atau membatalkan.
- Jangan otomatis mengubah durasi, worker count, atau algoritma untuk menurunkan beban setelah benchmark dimulai.
- Jangan menampilkan angka suhu CPU jika OS tidak menyediakan pembacaan yang benar-benar valid.
- Thermal warning bukan diagnosis kerusakan hardware.

Jika dialog thermal ditampilkan ketika benchmark berlangsung, waktu interaksi harus dicatat dan run harus mengikuti aturan interruption/timing yang konsisten. Jangan menghentikan timer secara diam-diam lalu melanjutkan seolah pengukuran tidak terpengaruh.

---

## 11. System Information dan Monitoring

Informasi yang dikumpulkan jika tersedia:
- CPU vendor/model.
- Architecture.
- Logical processor count.
- Physical core count hanya jika reliable.
- CPU frequency hanya jika API memberikan nilai yang valid dan jelas maknanya.
- OS name/version.
- Total RAM.
- App version/build.
- Benchmark profile version.
- Compiler/toolchain/build metadata.
- Thermal status.
- CPU utilization jika tersedia melalui mekanisme yang tidak mengganggu benchmark.

Aturan:
- Tidak semua informasi tersedia pada Android/iOS.
- `Unavailable` lebih baik daripada nilai tebakan.
- Jangan menyamakan CPU frequency yang dilaporkan OS dengan frekuensi aktual setiap core.
- Monitoring bersifat informasional, bukan score.
- Sampling monitoring harus rendah overhead dan tidak mengubah beban benchmark secara berarti.
- Kegagalan monitoring tidak boleh menggagalkan benchmark.

---

## 12. Mobile Profile, Raw Results, dan Report Schema

### 12.1 Mobile profile terpisah

Hasil mobile menggunakan profile identifier tersendiri, misalnya:

`mobile-v1`

Desktop dan mobile tidak boleh dianggap sebagai satu kelompok skor yang langsung sebanding. Metodologi workload dapat mempertahankan baseline desktop, tetapi konteks perangkat, OS, thermal policy, dan runtime berbeda.

Simpan:
- `benchmark_profile_id`
- `benchmark_profile_version`
- `engine_version`
- `app_version`
- `report_schema_version`

### 12.2 Raw metrics — tanpa aggregate score

| Workload | Metric | Unit |
|---|---|---|
| Sieve | Completed iterations | iterations/s |
| Matrix | Floating-point throughput | GFLOPS |
| SHA-256 | Data throughput | MB/s |
| SHA-256 | Digest throughput | hashes/s |

Tampilkan:
- Single-core median.
- Multi-core median.
- Nilai setiap run.
- Minimum dan maksimum.
- Variance/coefficient of variation bila dihitung dengan benar.
- Actual elapsed time.
- Worker count.
- Validation status.
- Warnings/interruption.
- Device/build metadata.

**Tidak ada aggregate score, total score, atau angka gabungan lintas workload.**

### 12.3 Report fields

Minimal:
- Schema version.
- Report ID.
- Timestamp.
- App version/build.
- Engine version.
- ABI version.
- Benchmark profile ID/version.
- OS/version.
- CPU/model/vendor.
- Architecture.
- Logical/physical core count jika tersedia.
- Total RAM jika tersedia.
- Compiler/build metadata.
- Workload parameters.
- Warm-up/run durations.
- Individual raw run values.
- Median/min/max/variability jika tersedia.
- Worker count.
- Validation status.
- SHA implementation path.
- Thermal/lifecycle warnings.
- Optional monitoring samples.
- Error/incomplete reason.

Nilai yang tidak tersedia harus null atau status `unavailable`, bukan string angka rekaan.

---

## 13. Local Storage, History, dan Export

### 13.1 Storage

- Offline-first.
- Simpan data pada app-private storage.
- Tidak menggunakan database server atau cloud.
- Pilih format penyimpanan lokal yang sederhana dan terdokumentasi.
- JSON menjadi format report lengkap.
- CSV menjadi format ekspor tabular.
- Riwayat dapat dihapus oleh pengguna.

### 13.2 Export

- JSON: report lengkap dan metadata.
- CSV: satu baris per workload/run atau format tabular konsisten yang terdokumentasi.
- Ekspor dipicu pengguna.
- Android menggunakan mekanisme pemilihan lokasi/share yang sesuai, misalnya Storage Access Framework atau share sheet.
- Jangan meminta broad storage permission jika tidak dibutuhkan.
- Handle permission/path/write error.
- Jangan overwrite file tanpa konfirmasi.
- Gunakan nama file berbasis timestamp dan report ID.
- Ekspor tidak boleh mengubah data hasil yang tersimpan.

---

## 14. Flutter Application Shell

UI harus berfungsi, tetapi tidak perlu menjadi desain final yang terlalu kaku. Pengembang lanjutan diberi ruang untuk merancang ulang.

### 14.1 Minimum screens

1. Dashboard.
2. Benchmark selection/configuration.
3. Running benchmark/progress.
4. Results.
5. History.
6. Settings.
7. About.

### 14.2 Minimum functional behavior

- Menampilkan device information yang tersedia.
- Memulai Quick, Standard, dan Stress Test.
- Memilih workload Stress Test.
- Menampilkan worker count.
- Menampilkan estimasi durasi.
- Menampilkan progress dan state engine.
- Membatalkan benchmark.
- Menampilkan valid/incomplete/failed state dengan benar.
- Menampilkan raw metrics.
- Menampilkan warnings.
- Menyimpan history lokal.
- Membuka detail report.
- Export JSON/CSV.
- Menampilkan informasi unavailable dengan jelas.

### 14.3 UI freedom

- Dark mode wajib tersedia.
- Light mode dan System mode boleh disediakan.
- Tidak menetapkan warna, bentuk card, chart style, animasi, atau brand identity secara berlebihan.
- Hindari dekorasi yang mengganggu pembacaan angka.
- UI harus tetap responsif.
- Jangan mengubah nilai atau metodologi hanya demi tampilan.

### 14.4 Mock implementation

Sebelum FFI siap, Flutter UI boleh menggunakan mock repository dan deterministic mock data untuk mengembangkan layar.

Ketentuan:
- Mock harus jelas ditandai sebagai mock.
- Mock tidak boleh masuk sebagai hasil benchmark nyata.
- Mock repository harus dapat diganti dengan FFI repository tanpa mengubah seluruh UI.
- Tidak boleh ada mock fallback diam-diam saat engine gagal.

---

## 15. Repository Structure

Struktur awal yang disarankan:

```text
cpu-benchmark-mobile/
├── README.md
├── LICENSE
├── .gitignore
├── CURRENT_STATUS.md
├── SESSION_SUMMARY.md
├── docs/
│   ├── IMPLEMENTATION_PLAN.md
│   ├── ARCHITECTURE.md
│   ├── BENCHMARK_METHODOLOGY.md
│   ├── FFI_API.md
│   ├── REPORT_SCHEMA.md
│   ├── BUILD_ANDROID.md
│   ├── IOS_PREPARATION.md
│   └── TESTING.md
├── app/
│   ├── pubspec.yaml
│   ├── analysis_options.yaml
│   ├── lib/
│   │   ├── main.dart
│   │   ├── app/
│   │   ├── features/
│   │   ├── core/
│   │   ├── data/
│   │   └── platform/
│   ├── test/
│   ├── integration_test/
│   └── android/
│       └── app/
│           └── src/
│               └── main/
│                   ├── kotlin/
│                   └── cpp/
│                       ├── CMakeLists.txt
│                       ├── include/
│                       └── src/
├── native/
│   ├── CMakeLists.txt
│   ├── include/
│   │   ├── benchmark/
│   │   └── ffi/
│   ├── src/
│   │   ├── engine/
│   │   ├── workloads/
│   │   ├── threading/
│   │   ├── timing/
│   │   ├── validation/
│   │   ├── system/
│   │   └── ffi/
│   ├── tests/
│   └── test_harness/
└── scripts/
    ├── build_android.sh
    └── run_native_tests.sh
```

Catatan:
- Ini target struktur, bukan perintah membuat seluruh folder kosong sekaligus.
- Struktur final dapat disesuaikan dengan kebutuhan Flutter FFI dan Android NDK.
- Jangan mencampur file build output, `.dart_tool`, Gradle cache, CMake build directory, atau hasil kompilasi ke source repository.
- Build artifacts harus masuk `.gitignore`.
- Folder proyek source harus bersih dan siap di-zip/push ke GitHub.
- Jika template Flutter FFI resmi/terbaru lebih tepat, gunakan setelah versi Flutter SDK diverifikasi, tanpa mengubah batas arsitektur.

---

## 16. Testing dan Verification

Pengujian otomatis adalah bagian dari pekerjaan fondasi AI. Pengujian fisik lintas perangkat bukan klaim penyelesaian dari inisiator.

### 16.1 Native unit tests

**Sieve**
- Limit 0, 1, 2, 10, 100.
- Prime count known reference.
- Limit utama 50.000.000.
- Partition/segment correctness.
- Multi-worker correctness.

**Matrix**
- 1×1 dan 2×2.
- Deterministic small matrices.
- Known output.
- Floating-point tolerance.
- Checksum.
- Multi-worker partition correctness.

**SHA-256**
- Empty input.
- `abc`.
- Known longer standard vectors.
- Deterministic 1 MiB buffer.
- Multi-worker independent stream validation.
- Portable implementation only.

### 16.2 Engine/thread tests

- One worker.
- Two workers.
- All available logical processors.
- Worker creation failure.
- Worker exception propagation.
- Cancellation during preparation.
- Cancellation during warm-up.
- Cancellation during timed run.
- Repeated start/stop.
- No deadlock.
- No use-after-free.
- No data race detectable by available tooling.
- Handle lifecycle and ABI error tests.

### 16.3 Dart/Flutter tests

- Model serialization/deserialization.
- FFI adapter mapping.
- Repository mock/real adapter switching.
- State transitions.
- Progress display.
- Cancel flow.
- Error display.
- Result rendering.
- History.
- JSON/CSV export flow.
- Theme behavior.

### 16.4 Integration tests

- Flutter-to-FFI call.
- Start/status/result/cancel lifecycle.
- Engine error propagation.
- Platform information fallback.
- App lifecycle interruption handling.
- Keep-screen-on lifecycle.
- Local persistence and export.

### 16.5 Physical device testing boundary

AI development stage:
- Jalankan native unit tests yang dapat dijalankan pada environment.
- Jalankan Dart/Flutter tests yang dapat dijalankan pada environment.
- Build Android jika toolchain tersedia dan disetujui.
- Jangan mengklaim thermal behavior, performance stability, atau kompatibilitas perangkat fisik tanpa pengujian aktual.

Pengembang fork:
- Melakukan pengujian pada perangkat Android fisik.
- Menguji perangkat dengan SoC/core configuration berbeda.
- Menguji kondisi thermal dan background.
- Menguji lifecycle, cancellation, dan screen lock.
- Menemukan dan memperbaiki bug yang hanya muncul pada perangkat nyata.

---

## 17. Build Environment dan Release Boundary

### 17.1 Android

Target:
- Android 10 / API 29 minimum.
- Android NDK dengan C++20 support.
- Flutter SDK yang dikunci.
- Gradle/AGP/Kotlin/CMake/NDK versi kompatibel.

Build harus menghasilkan APK debug untuk validasi integrasi dan artefak release yang sesuai ketika toolchain dan konfigurasi tersedia.

Jangan mengklaim build berhasil jika hanya melakukan analisis source tanpa menjalankan build.

### 17.2 iOS preparation

Pada tahap Android:
- Jaga C++ core tetap portable.
- Jaga C ABI tidak Android-specific.
- Siapkan struktur platform abstraction.
- Dokumentasikan integrasi iOS mendatang.
- Jangan menambahkan kode Swift yang tidak dapat diuji hanya demi mengklaim iOS support.
- Jangan menjadikan iOS build sebagai blocker Android v1.0.

### 17.3 Build confirmation protocol

Sebelum setiap build, AI harus menyatakan:
- Target OS/platform.
- Mesin/environment yang digunakan.
- SDK/toolchain yang tersedia.
- Artefak yang akan dihasilkan.
- Perkiraan dampak build terhadap source/build directory.

Tunggu persetujuan sebelum menjalankan build.

---

## 18. Privacy dan Security

- Tidak ada network call.
- Tidak ada telemetry/analytics.
- Tidak ada account/login.
- Tidak ada cloud.
- Tidak ada automatic upload.
- Tidak ada remote workload.
- History disimpan lokal.
- Export dilakukan atas tindakan pengguna.
- Tidak meminta permission yang tidak dibutuhkan.
- Tidak membutuhkan root.
- Tidak mengubah konfigurasi CPU, voltage, governor, atau fan.
- Jangan memasukkan informasi personal yang tidak diperlukan ke report.

---

## 19. Error States dan Cancellation

State minimal:
- Idle.
- Preparing.
- Warm-up.
- Running.
- Validating.
- Completed.
- Cancel requested.
- Cancelled.
- Interrupted.
- Failed.

Aturan cancellation:
- Cooperative cancellation token/request.
- Kirim sinyal ke semua worker.
- Worker berhenti pada safe checkpoint.
- Tidak menggunakan forced thread termination.
- Join dan cleanup semua worker.
- Hindari deadlock.
- Handle harus tetap valid sampai operasi selesai.
- Run cancelled/interrupted tidak boleh dihitung sebagai valid.
- Standard yang tidak memiliki tiga run valid tidak menerbitkan median resmi.

Error penting:
- Invalid configuration.
- Engine busy.
- Allocation failure.
- Worker creation failure.
- Workload validation failure.
- FFI/ABI mismatch.
- Platform information unavailable.
- Lifecycle interruption.
- Local storage/export failure.
- Unexpected native exception.

---

## 20. Fairness dan Reproducibility

Tetap konsisten:
- Algoritma.
- Input seed.
- Sieve limit.
- Matrix dimension.
- FP64 precision.
- SHA input size.
- Warm-up.
- Run duration.
- Repeat count.
- Worker policy.
- Metric formula.

Catat bila tersedia:
- CPU model/microarchitecture.
- Logical processor count.
- OS version.
- Compiler/toolchain.
- Optimization flags.
- App/engine/profile version.
- Thermal state.
- Background activity.
- Power/thermal limitations yang dapat dideteksi.

Jangan:
- Mengalikan score berdasarkan merek CPU.
- Mengoreksi score berdasarkan tebakan core type.
- Menggabungkan hasil desktop dan mobile tanpa penjelasan profile.
- Mengganti workload secara diam-diam.
- Mengklaim hasil benchmark sebagai ukuran seluruh performa dunia nyata.

---

## 21. Implementation Milestones

Urutan milestone memprioritaskan engine dan integrasi. Flutter UI tidak boleh mengambil alih prioritas engine.

### Phase 0 — Foundation dan Toolchain Validation

- Verifikasi Flutter/Dart SDK.
- Verifikasi Android SDK, NDK, Gradle, CMake, dan C++20.
- Tentukan versi dependency yang kompatibel.
- Buat struktur repository bersih.
- Buat Flutter application shell minimal.
- Tetapkan Android application ID dan iOS bundle ID.
- Buat native CMake project.
- Buat test infrastructure.
- Buat `CURRENT_STATUS.md` dan `SESSION_SUMMARY.md`.

**Deliverable:** Repository dasar dan environment yang terdokumentasi; belum ada klaim benchmark berfungsi.

### Phase 1 — C++ Benchmark Engine Foundation

- Engine lifecycle.
- Config/result/error models.
- Monotonic timer.
- Workload interface.
- Worker manager.
- Cancellation token.
- State machine.
- Native test harness.
- No UI dependency.

**Deliverable:** Engine core dapat dibangun dan diuji tanpa Flutter.

### Phase 2 — Workload Implementations

- Sieve of Eratosthenes.
- Matrix Multiplication FP64.
- Portable SHA-256.
- Deterministic input.
- Output consumption.
- Correctness validation.
- Single-worker tests.
- Multi-worker tests.

**Deliverable:** Tiga workload lulus correctness tests yang tersedia.

### Phase 3 — Scheduler dan Measurement Methodology

- Quick mode.
- Standard mode.
- Stress mode max 15 minutes.
- Warm-up.
- Single-core.
- Multi-core auto logical processors.
- Three Standard repetitions.
- Median.
- Cooldown/break scheduling.
- Progress/status.
- Cancellation/interruption.
- Raw metrics.
- No aggregate score.

**Deliverable:** Benchmark dapat berjalan melalui native test harness dengan hasil dan status yang dapat divalidasi.

### Phase 4 — Stable C ABI dan FFI

- Definisikan ABI.
- Opaque handle.
- Config/status/result structs.
- Error codes.
- Engine lifecycle API.
- Start/status/result/cancel API.
- Memory ownership.
- ABI version.
- Dart FFI binding/adapter.
- FFI tests.

**Deliverable:** Flutter/Dart dapat mengendalikan engine tanpa mengetahui implementasi internal C++.

### Phase 5 — Android Platform Adapter

- Android device/system snapshot.
- Logical processor count.
- OS/API version.
- Thermal status API.
- App lifecycle bridge.
- Keep-screen-on behavior.
- Native library packaging.
- Android permission review.
- Fallback `Unavailable`.

**Deliverable:** Android-specific integration tersedia tanpa memasukkan Android dependency ke core engine.

### Phase 6 — Flutter Functional Shell

- Dashboard.
- Benchmark configuration.
- Running/progress.
- Results.
- History.
- Settings.
- About.
- FFI repository integration.
- Mock repository untuk development UI.
- Local report persistence.
- JSON/CSV export.
- Dark mode.

**Deliverable:** Android application flow terhubung dari UI ke engine.

### Phase 7 — Automated Verification dan Android Build

- Native unit tests.
- Thread/cancellation tests.
- Dart tests.
- Flutter tests.
- FFI integration tests.
- Lifecycle tests yang dapat diotomasi.
- Android debug build.
- Android release build bila environment memungkinkan.
- Dependency/privacy audit.
- Review source tree dan `.gitignore`.

**Deliverable:** Source awal Android yang dapat dibangun pada environment terverifikasi, disertai hasil test yang jujur.

### Phase 8 — Documentation dan GitHub Handoff

- README.
- Build instructions.
- Benchmark methodology.
- FFI API documentation.
- Report schema.
- iOS preparation notes.
- Known limitations.
- Test status.
- License decision.
- `CURRENT_STATUS.md`.
- `SESSION_SUMMARY.md`.
- Final source tree cleanup.
- Prepare source ZIP/repository upload.

**Deliverable:** Repository awal siap dipublikasikan dan difork oleh pengembang lanjutan.

### Phase 9 — Future iOS Activation (Out of Android Completion Scope)

- Implementasi Swift platform adapter.
- iOS lifecycle/thermal integration.
- iOS FFI packaging.
- iOS build/signing.
- Physical iOS testing.
- iOS-specific UI and export validation.

**Deliverable:** Pekerjaan lanjutan terpisah. Tidak menjadi syarat penyelesaian Android-first handoff.

---

## 22. Acceptance Criteria

### 22.1 Engine

- [ ] C++20 core builds in the available verified environment.
- [ ] Engine independent of Flutter/UI.
- [ ] Native test harness exists.
- [ ] Monotonic timer used.
- [ ] Worker lifecycle safe.
- [ ] Cancellation works.
- [ ] Error states explicit.
- [ ] No C++ exception crosses C ABI.
- [ ] No workload silently skipped.

### 22.2 Algorithms

- [ ] Sieve known prime-count validation passes.
- [ ] Matrix numerical validation passes.
- [ ] SHA-256 standard vectors pass.
- [ ] Inputs deterministic.
- [ ] Outputs consumed.
- [ ] Timed sections exclude setup/allocation as specified.
- [ ] Multi-worker partition validated.

### 22.3 Methodology

- [ ] Quick profile matches specification.
- [ ] Standard profile matches desktop timing/repetition.
- [ ] Stress default and maximum are 15 minutes.
- [ ] Single-core uses exactly one compute worker.
- [ ] Multi-core defaults to logical processor count.
- [ ] Worker count recorded.
- [ ] Median calculated from three valid Standard runs.
- [ ] Incomplete result does not receive official median.
- [ ] Raw metrics only.
- [ ] No aggregate score.
- [ ] Mobile profile ID/version recorded.

### 22.4 FFI

- [ ] Stable C ABI documented.
- [ ] ABI version available.
- [ ] Opaque handle lifecycle tested.
- [ ] Config/status/result mapping tested.
- [ ] Cancellation callable.
- [ ] Memory ownership explicit.
- [ ] Error propagation tested.
- [ ] Dart does not implement benchmark computation.

### 22.5 Android

- [ ] Minimum API 29 configured.
- [ ] Application ID `com.andrajeff.cpubenchmark`.
- [ ] Native library loads.
- [ ] Flutter-to-FFI integration works in available tests.
- [ ] Platform information has unavailable fallback.
- [ ] Thermal warning behavior implemented where supported.
- [ ] Foreground/lifecycle interruption handled.
- [ ] Screen-awake released after test.
- [ ] No root/admin requirement.
- [ ] No unnecessary storage permission.

### 22.6 Flutter application

- [ ] Main screens exist.
- [ ] Start/cancel work through repository.
- [ ] Progress/state reflects engine.
- [ ] Results display raw values.
- [ ] History works locally.
- [ ] JSON/CSV export flow exists.
- [ ] Dark mode available.
- [ ] Mock data cannot be mistaken for real result.
- [ ] UI remains responsive during benchmark.

### 22.7 Privacy

- [ ] No telemetry.
- [ ] No network calls.
- [ ] No account/login.
- [ ] No cloud.
- [ ] History local.
- [ ] Export user initiated.
- [ ] No unnecessary permissions.

### 22.8 Documentation and handoff

- [ ] README complete.
- [ ] Build instructions documented.
- [ ] FFI contract documented.
- [ ] Benchmark methodology documented.
- [ ] Limitations and known issues documented.
- [ ] Test results accurately labeled.
- [ ] Source tree clean.
- [ ] Build output excluded.
- [ ] `CURRENT_STATUS.md` updated.
- [ ] `SESSION_SUMMARY.md` updated.
- [ ] GitHub handoff material ready.

Physical device coverage and long-term bug fixing are explicitly outside the inisiator's required completion criteria. They belong to the downstream fork developer and must not be claimed as completed by this repository unless evidence is later added.

---

## 23. README and Handoff Documentation

README must include:
- Project purpose.
- Android minimum requirement.
- iOS future direction and current status.
- Technology stack.
- Architecture overview.
- Benchmark workloads.
- Quick/Standard/Stress methodology.
- Raw metric interpretation.
- Mobile profile distinction.
- Build instructions.
- Automated test instructions.
- Known limitations.
- Privacy.
- License.
- Contribution/fork guidance.

Suggested status wording:
- Android: implementation target of this repository.
- iOS: architecture prepared; implementation/testing deferred.
- Physical device testing: not claimed unless documented with actual device/test evidence.
- Benchmark values: synthetic workload measurements, not a complete representation of real-world CPU performance.

Suggested disclaimer:

> This application measures synthetic CPU workloads. Results do not represent all real-world CPU performance and are affected by hardware design, cooling, thermal and power policy, operating system scheduling, compiler/toolchain, background activity, and workload implementation. Mobile and desktop profiles are not directly interchangeable.

---

## 24. Decisions Locked

The following decisions are locked unless the project owner explicitly approves a change:

- Flutter for application UI.
- C++20 for benchmark engine.
- Dart FFI with stable C ABI.
- Android-first development.
- Android minimum API 29.
- iOS minimum target iOS 15 for future activation.
- Android application ID and iOS Bundle ID: `com.andrajeff.cpubenchmark`.
- iOS is architectural preparation only during Android-first completion.
- Three workloads: Sieve, Matrix FP64, SHA-256.
- Sieve limit: 50,000,000.
- Matrix: 512 × 512 FP64.
- SHA-256 input buffer: 1 MiB.
- SHA-256 portable baseline only; no hardware acceleration path.
- Quick and Standard methodology retained from desktop baseline.
- Standard: 3 runs and median.
- Stress default and maximum: 15 minutes.
- Stress default workload: Matrix Multiplication.
- Single-core: exactly one compute worker.
- Multi-core: automatic logical processor count.
- No CPU affinity requirement.
- Thermal warning only; user decides continue/cancel.
- Foreground-only benchmark.
- Background/interruption invalidates active run.
- Screen-awake during benchmark.
- Mobile profile separated from desktop.
- Raw metrics only.
- No aggregate score.
- Offline-first.
- No telemetry, network, accounts, or cloud.
- Local history and user-initiated JSON/CSV export.
- Dark mode required.
- Flutter UI/UX is intentionally not over-specified.
- Physical device testing and downstream bug fixing belong to fork developer.
- Inisiator's required handoff ends with source, documentation, and automated verification available in the development environment.

---

## 25. Technical Validation Required Before Finalizing Implementation

AI must not silently decide unresolved details. Present proposal, rationale, impact, and alternatives before changing the plan.

Items requiring validation during Phase 0 or relevant implementation:
- Exact compatible Flutter/Dart and Android toolchain versions.
- FFI binding generation strategy versus handwritten bindings.
- CMake/NDK packaging arrangement for the selected Flutter FFI template.
- C++ runtime/library packaging.
- Sieve multi-core partition strategy and memory footprint on API 29 devices.
- Matrix kernel layout and compiler optimization policy.
- SHA-256 portable implementation source and license.
- Correctness reference values and tolerances.
- Safe polling frequency and FFI call overhead.
- Android thermal status mapping.
- Reliable detection of CPU identity and logical processor count.
- How background load can be detected without privileged APIs.
- JSON/CSV schema details.
- License selection for the complete repository and third-party dependencies.

Do not add unsupported claims or invent device capabilities to close these gaps.

---

## 26. Final Project Boundary

**CPU Benchmark Mobile v1.0 — Android-first / Flutter UI / C++20 Engine / Offline**

- **Primary platform:** Android 10 / API 29+.
- **Future platform:** iOS 15+ architecture preparation; implementation deferred.
- **Application:** Flutter/Dart.
- **Engine:** C++20.
- **Bridge:** Dart FFI + stable C ABI.
- **Android native integration:** Kotlin/JNI/NDK.
- **Workloads:** Sieve of Eratosthenes / Matrix Multiplication FP64 / SHA-256 portable.
- **Modes:** Quick / Standard / Stress (15-minute maximum).
- **Tests:** Single-core / Multi-core.
- **Worker policy:** one worker for single-core; auto logical processors for multi-core.
- **Results:** raw metrics / three-run median for Standard / local history / JSON / CSV.
- **Scoring:** no aggregate score.
- **Profile:** mobile profile separated from desktop.
- **Privacy:** no network / no telemetry / no accounts / no cloud.
- **Handoff:** source code, automated tests, documentation, and GitHub-ready repository for downstream fork development.

Producing this plan does not mean implementation has started, builds have succeeded, or physical devices have been tested.
