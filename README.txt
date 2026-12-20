SORTLAB KAGGLE — ANALISIS QUICK SORT ITERATIF VS REKURSIF
=========================================================

Studi kasus
-----------
Mengurutkan artikel dari Indonesian News Title Dataset (Kaggle) berdasarkan:
1. Tanggal publikasi (terlama ke terbaru).
2. Relevansi kata kunci pada judul (skor kemunculan terbanyak lebih dulu).

Dataset
-------
File: data/indonesian-news-title.csv
Kolom: date, url, title, category
Jumlah baris data: 91.017 artikel.
Dataset dibaca langsung oleh program C++ (bukan data sintetis).
Sumber dataset: Kaggle, Indonesian News Title Dataset.
Catatan: cantumkan URL halaman Kaggle asli dari sumber unduhan Anda di laporan akhir.

Fitur aplikasi
--------------
- Antarmuka dashboard web lokal.
- Pilih Quick Sort Iteratif, Rekursif, atau keduanya.
- Input beberapa ukuran n sekaligus; batas maksimum dibaca otomatis dari jumlah artikel pada dataset.
- Pilih skenario: acak, sudah terurut, hampir terurut, terbalik.
- Pilih pengurutan tanggal atau relevansi kata kunci.
- Pilih pivot: elemen terakhir, median-of-three, atau acak.
- Tabel running time, grafik, status validasi, dan contoh 5 artikel teratas.
- Tombol "Benchmark 30x (Rata-rata)" untuk menjalankan masing-masing algoritma 30 kali pada setiap ukuran input dan menampilkan rata-rata running time.

Algoritma
---------
Kedua implementasi memakai partition Lomuto dan kunci pembanding yang sama.
Iteratif memakai std::vector<int> sebagai stack eksplisit untuk menyimpan rentang.
Rekursif memanggil fungsi Quick Sort untuk subarray kiri dan kanan.

Kompleksitas teoritis
---------------------
Best/Average: O(n log n)
Worst: O(n^2)
Auxiliary space:
- Iteratif: O(log n) rata-rata untuk stack rentang; dapat O(n) pada pembagian buruk.
- Rekursif: O(log n) rata-rata untuk call stack; dapat O(n) pada pembagian buruk.
Catatan: kompleksitas ini bergantung pada pemilihan pivot dan distribusi kunci.

Cara menjalankan — Windows
--------------------------
1. Ekstrak folder SortLab_Kaggle.
2. Pasang compiler C++17 (MinGW-w64/MSYS2 atau w64devkit) dan pastikan g++ ada di PATH.
3. Klik dua kali jalankan.bat.
4. Browser membuka http://localhost:8000.
5. Tekan Ctrl+C pada jendela terminal untuk menghentikan server.

Cara menjalankan — Linux
------------------------
Buka terminal di folder proyek:
  chmod +x jalankan.sh
  ./jalankan.sh
Perlu g++ dan pthread.

Cara menjalankan — Mac
----------------------
Pasang Xcode Command Line Tools:
  xcode-select --install
Lalu:
  chmod +x jalankan.sh
  ./jalankan.sh

Benchmark yang disarankan
-------------------------
Gunakan beberapa ukuran input yang meningkat, misalnya 100, 500, 1000, 5000, 10000, dan ukuran mendekati jumlah artikel dataset. Batas maksimum ditampilkan otomatis oleh aplikasi.
Ulangi untuk skenario acak, terurut, hampir terurut, terbalik.
Lakukan pengujian dengan pivot elemen terakhir dan median-of-three.
Bandingkan kedua algoritma pada komputer dan kondisi yang sama.

Metodologi pengukuran
---------------------
- Data dan array kerja disiapkan sebelum timer dimulai.
- Yang diukur hanya proses pengurutan.
- Tombol "Jalankan Benchmark" memakai jumlah pengulangan bawaan yang menyesuaikan ukuran input.
- Tombol "Benchmark 30x (Rata-rata)" memaksa tepat 30 pengulangan untuk setiap algoritma dan ukuran input.
- Waktu yang ditampilkan merupakan rata-rata waktu pengurutan; penyalinan data tidak masuk ke pengukuran.
- Program memvalidasi bahwa hasil kedua algoritma terurut.
- Jalankan beberapa kali dan laporkan rata-rata/median hasil pengamatan.
- Waktu sangat kecil dapat berubah akibat CPU, compiler, OS, dan proses latar.

PENTING UNTUK LAPORAN
---------------------
Jangan mengisi hasil angka benchmark dengan angka contoh. Jalankan aplikasi
pada perangkat yang dipakai, salin waktu aktual dari tabel, simpan grafik,
lalu bahas hasil aktual. Nama anggota dan URL Kaggle resmi perlu dilengkapi.

Batas input tidak ditetapkan dengan angka tetap. Aplikasi membaca jumlah artikel dari CSV saat server berjalan, lalu memvalidasi input agar tidak melebihi jumlah data yang tersedia. Jika dataset diganti atau ditambah, batas akan mengikuti jumlah baris valid pada dataset baru.
