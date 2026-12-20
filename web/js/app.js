// Logika UI: baca pengaturan, panggil API C++ (/api/run) untuk tiap ukuran input, tampilkan hasil.
// Pengurutan & pengukuran waktu dilakukan di server C++ (server/quicksort.h).

let MAX_N = 0; // diisi otomatis dari jumlah baris dataset melalui /api/info

async function runBenchmark(repeatCount = 0) {
  const useIt = $("it").checked, useRec = $("rec").checked;
  if (!useIt && !useRec) { $("prog").textContent = "Pilih minimal satu algoritma"; return; }

  const rawSizes = $("sizes").value.split(/[\s,;]+/).map(Number);
  const invalid = rawSizes.some(n => !Number.isInteger(n) || n < 1 || n > MAX_N);
  const sizes = [...new Set(rawSizes.filter(n => Number.isInteger(n) && n >= 1 && n <= MAX_N))]
    .sort((a, b) => a - b);
  if (!sizes.length || invalid) {
    $("prog").textContent = "Masukkan ukuran 1 sampai " + MAX_N + " (jumlah artikel dataset).";
    return;
  }

  const scen = $("scen").value, by = $("by").value, pv = $("pv").value;
  const kw = $("kw").value.trim() || "pemerintah";

  $("run").disabled = true;
  $("run30").disabled = true;
  const rows = [];
  let top = [];

  try {
    for (let idx = 0; idx < sizes.length; idx++) {
      const n = sizes[idx];
      $("prog").textContent = repeatCount > 0
        ? `Mengukur n = ${n} (${repeatCount} kali per algoritma)…`
        : `Mengukur n = ${n} (C++)…`;
      const url = `/api/run?n=${n}&scen=${scen}&by=${by}&pv=${pv}&kw=${encodeURIComponent(kw)}` +
                  `&it=${useIt ? 1 : 0}&rec=${useRec ? 1 : 0}&top=${idx === sizes.length - 1 ? 1 : 0}` +
                  (repeatCount > 0 ? `&reps=${repeatCount}` : "");
      const res = await fetch(url);
      if (!res.ok) throw new Error("HTTP " + res.status);
      const d = await res.json();
      rows.push({ n: d.n, it: d.it, rec: d.rec, iOk: d.itOk, cOk: d.recOk });
      if (d.top && d.top.length) top = d.top;
    }
  } catch (e) {
    $("prog").textContent = "Gagal terhubung ke server C++. Pastikan sortlab berjalan.";
    $("run").disabled = false;
    $("run30").disabled = false;
    return;
  }

  // Tabel
  $("tb").innerHTML = rows.map(r => {
    const ratio = r.it && r.rec ? (r.rec / r.it).toFixed(2) + "×" : "–";
    const st = (r.iOk && r.cOk) ? '<span class="tag">Terurut</span>' : '<span class="tag bad">Tidak terurut</span>';
    return `<tr><td>${r.n}</td><td>${useIt ? fmt(r.it) : "–"}</td><td>${useRec ? fmt(r.rec) : "–"}</td><td>${ratio}</td><td>${st}</td></tr>`;
  }).join("");
  $("cnt").textContent = rows.length + " ukuran input";

  // Grafik
  drawLineChart(rows, useIt, useRec);
  drawBarChart(rows);

  // Kartu statistik
  const sum = k => rows.reduce((a, r) => a + (r[k] || 0), 0);
  const rr = rows.filter(r => r.it && r.rec).map(r => r.rec / r.it);
  const bad = rows.some(r => !r.iOk || !r.cOk);
  $("s1").textContent = useIt  ? fmt(sum("it"))  + " ms" : "–";
  $("s2").textContent = useRec ? fmt(sum("rec")) + " ms" : "–";
  $("s3").textContent = rr.length ? (rr.reduce((a, b) => a + b, 0) / rr.length).toFixed(2) + "×" : "–";
  $("s4").textContent = bad ? "Gagal" : "Benar";
  $("t4").className = "tag" + (bad ? " bad" : "");
  $("t4").textContent = bad ? "ada hasil salah" : "semua n terurut";
  $("cn").textContent = `Skenario: ${$("scen").selectedOptions[0].text} · urut: ${$("by").selectedOptions[0].text} · pivot: ${$("pv").selectedOptions[0].text}. Dihitung di C++ (${repeatCount > 0 ? repeatCount + " kali" : "pengulangan bawaan"}; ditampilkan sebagai rata-rata).`;

  // Top 5 artikel hasil urut
  $("smp").className = "";
  $("smp").innerHTML = top.map((x, i) =>
    `<div class="li"><div class="av">${i + 1}</div><div><b>${x.t}</b><span>${x.d}</span></div>${by === "kw" ? `<em>skor ${x.sc}</em>` : ""}</div>`
  ).join("");

  $("prog").textContent = "Selesai";
  $("run").disabled = false;
  $("run30").disabled = false;
}

async function initApp() {
  $("run").addEventListener("click", () => runBenchmark());
  $("run30").addEventListener("click", () => runBenchmark(30));
  try {
    const response = await fetch("/api/info");
    if (!response.ok) throw new Error("Gagal membaca informasi dataset");
    const info = await response.json();
    MAX_N = info.totalArticles;
    $("sizeLabel").textContent = `Ukuran input (koma, maksimal mengikuti dataset: ${MAX_N.toLocaleString("id-ID")} artikel)`;
    $("sizes").value = "10, 100, 500, 1000, 2000, 5000, 10000";
  } catch (e) {
    $("prog").textContent = "Tidak dapat membaca jumlah artikel dari dataset.";
    $("run").disabled = true;
    return;
  }
  runBenchmark(); // jalankan sekali saat halaman dibuka
}

// Muat include dulu, baru aktifkan aplikasi
loadIncludes().then(initApp);
