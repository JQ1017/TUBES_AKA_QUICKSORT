// Penggambar grafik SVG (tanpa library)

function drawLineChart(rows, useIt, useRec) {
  const W = 640, H = 280, m = { l: 52, r: 14, t: 12, b: 36 };
  const maxX = Math.max(...rows.map(r => r.n));
  const vals = rows.flatMap(r => [r.it, r.rec]).filter(v => v != null);
  const maxY = Math.max(...vals, 0.001) * 1.08;
  const X = n => m.l + n / maxX * (W - m.l - m.r);
  const Y = v => H - m.b - v / maxY * (H - m.t - m.b);

  let s = `<defs><linearGradient id="ag" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="var(--g)" stop-opacity=".25"/><stop offset="1" stop-color="var(--g)" stop-opacity="0"/></linearGradient></defs>`;
  for (let i = 0; i <= 4; i++) {
    const v = maxY * i / 4, y = Y(v);
    s += `<line x1="${m.l}" x2="${W - m.r}" y1="${y}" y2="${y}" stroke="var(--border)"/><text x="${m.l - 6}" y="${y + 4}" text-anchor="end">${v < 10 ? v.toFixed(2) : v.toFixed(0)}</text>`;
  }
  for (let i = 0; i <= 4; i++) {
    const n = maxX * i / 4;
    s += `<text x="${X(n)}" y="${H - m.b + 16}" text-anchor="middle">${Math.round(n)}</text>`;
  }
  s += `<text x="${(W + m.l) / 2}" y="${H - 4}" text-anchor="middle">Ukuran input (n)</text><text transform="translate(12 ${H / 2}) rotate(-90)" text-anchor="middle">Waktu (ms)</text>`;

  const line = (key, col, dash, area) => {
    let d = "", pen = false;
    rows.forEach(r => {
      if (r[key] == null) { pen = false; return; }
      d += (pen ? "L" : "M") + X(r.n).toFixed(1) + " " + Y(r[key]).toFixed(1);
      pen = true;
    });
    const ok = rows.filter(r => r[key] != null);
    const ar = area && ok.length > 1
      ? `<path d="M${X(ok[0].n)} ${Y(0)} ${ok.map(r => `L${X(r.n)} ${Y(r[key])}`).join(" ")} L${X(ok[ok.length - 1].n)} ${Y(0)}Z" fill="url(#ag)"/>` : "";
    const dots = ok.map(r => `<circle cx="${X(r.n)}" cy="${Y(r[key])}" r="3.5" fill="var(--card)" stroke="${col}" stroke-width="2"/>`).join("");
    return `${ar}<path d="${d}" fill="none" stroke="${col}" stroke-width="2.2" stroke-linejoin="round" ${dash ? 'stroke-dasharray="6 4"' : ""}/>${dots}`;
  };
  if (useIt)  s += line("it",  "var(--g)",  false, true);
  if (useRec) s += line("rec", "var(--c2)", true,  false);
  $("ch").innerHTML = s;
}

function drawBarChart(rows) {
  const W = 320, H = 280, m = { l: 34, r: 8, t: 18, b: 30 }, svg = $("bar");
  const rs = rows.map(r => r.it && r.rec ? r.rec / r.it : null);
  if (rs.every(v => v == null)) {
    svg.innerHTML = `<text x="${W / 2}" y="${H / 2}" text-anchor="middle">Pilih kedua algoritma</text>`;
    return;
  }
  const mx = Math.max(...rs.filter(v => v != null), 1.2) * 1.1;
  const bw = (W - m.l - m.r) / rows.length;
  const Y = v => H - m.b - v / mx * (H - m.t - m.b);

  let s = "";
  for (let i = 0; i <= 3; i++) {
    const v = mx * i / 3, y = Y(v);
    s += `<line x1="${m.l}" x2="${W - m.r}" y1="${y}" y2="${y}" stroke="var(--border)"/><text x="${m.l - 5}" y="${y + 4}" text-anchor="end">${v.toFixed(1)}</text>`;
  }
  s += `<line x1="${m.l}" x2="${W - m.r}" y1="${Y(1)}" y2="${Y(1)}" stroke="var(--muted)" stroke-dasharray="3 3"/>`; // garis rasio = 1
  rows.forEach((r, i) => {
    const v = rs[i], x = m.l + i * bw + bw * .2, w = bw * .6;
    if (v != null) s += `<rect x="${x}" y="${Y(v)}" width="${w}" height="${H - m.b - Y(v)}" rx="3" fill="var(--g)"/><text x="${x + w / 2}" y="${Y(v) - 4}" text-anchor="middle" style="font-size:9px">${v.toFixed(1)}</text>`;
    s += `<text x="${x + w / 2}" y="${H - m.b + 14}" text-anchor="middle" style="font-size:9px">${r.n >= 1000 ? r.n / 1000 + "k" : r.n}</text>`;
  });
  svg.innerHTML = s;
}
