// Memuat potongan HTML: <div data-include="include/sidebar.html"></div>
// Placeholder diganti isi file. Disajikan oleh server C++ (tidak bisa lewat file://).
async function loadIncludes() {
  const els = [...document.querySelectorAll("[data-include]")];
  try {
    await Promise.all(els.map(async el => {
      const res = await fetch(el.dataset.include);
      if (!res.ok) throw new Error(el.dataset.include + " (" + res.status + ")");
      el.outerHTML = await res.text();
    }));
  } catch (e) {
    document.body.innerHTML =
      `<div class="err"><b>Gagal memuat file include.</b><br>${e.message}<br><br>` +
      `Jalankan server C++ (<code>jalankan.bat</code> atau <code>./jalankan.sh</code>) ` +
      `lalu buka <code>http://localhost:8000</code>. ` +
      `Membuka <code>index.html</code> langsung (file://) akan diblokir browser.</div>`;
    throw e;
  }
}
