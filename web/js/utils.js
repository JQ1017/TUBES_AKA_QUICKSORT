// Fungsi bantu umum
const $ = id => document.getElementById(id);

// Format milidetik (lebih banyak desimal untuk nilai kecil)
const fmt = v => v == null ? "–" : v < 0.1 ? v.toFixed(4) : v < 10 ? v.toFixed(3) : v.toFixed(1);
