# Sailor Star
Interactive A* Pathfinding Lab

Media pembelajaran interaktif berbasis bahasa **C** dan **Raylib** untuk mendampingi **Modul Ajar Algoritma A\* (*A-Star Pathfinding*)**.

## Pemaparan Materi & 3 Mode Praktik Interaktif
1. **Materi A\* (`1` - Layar Pembuka)**: Pemaparan materi interaktif 5 bagian sesuai **Modul Ajar Algoritma A\*** (Konsep & Representasi Grid 2D, Bedah Rumus `f(n) = g(n) + h(n)`, Heuristik Manhattan/Euclidean & Syarat *Admissible*, Mekanisme *Open Set* / *Closed Set* / `came_from`, serta Komparasi A\* vs Dijkstra vs Greedy menuju laboratorium praktik).
2. **Manual CPU (`2`)**: Pemain berperan sebagai antrean prioritas A\* dengan mengklik kandidat *Open Set* bernilai `f(n) = g(n) + h(n)` terkecil pada Peta LKPD 4×4 maupun Peta Bahan Bacaan 5×6, lengkap dengan *Live Trace Table* dan *blameless hint*.
3. **Triple Race (`3`)**: Balapan serentak **A\*** vs **Dijkstra** vs **Greedy Best-First** pada **5 Skenario Peta 6×6 LKPD** (*Laut Terbuka, Karang Tengah, Jebakan Greedy, Labirin Karang, Teluk Buntu*) + fitur gambar/hapus Karang (`#`) *click & drag* serentak!
4. **Terrain & Admissibility Lab (`4`)**: Eksperimen Jalur C Pengayaan pada peta 8×10 dengan **Arus Badai (`~3`)**, sakelar **4-Arah (Manhattan)** vs **8-Arah (Euclidean)**, dan *slider* bobot heuristik `w` (`0.0 – 4.0`) untuk menguji langsung syarat *admissible*.

## Setup (Desktop)
```bash
git clone https://github.com/maroisa/sailor-star.git
cd sailor-star
make
make test
./sailor_star
```

## Build Web (WebAssembly / Emscripten)
```bash
cd sailor-star
make web        # Menghasilkan dist/index.html, index.js, index.wasm, index.data
make web-serve  # Jalankan server lokal di http://localhost:8080
```
*(Variabel default: `EMSDK_ENV=~/.local/share/emsdk/emsdk_env.sh` dan `RAYLIB_WEB_DIR=~/raylib-web/src`.)*

## Pintasan Keyboard
- `1` / `2` / `3` / `4`: Berpindah antar **Materi A\*** dan 3 mode praktik
- `Left Arrow` / `Right Arrow`: Navigasi antar 5 bagian pada **Materi A\*** (atau *Step* pada Triple Race)
- `Space`: *Play-Pause* demo alur A\* (Materi Bagian 4 & Triple Race) / *Auto-Step* (Manual CPU)
- `H`: Tampilkan/sembunyikan *Hint* kandidat `f(n)` terkecil (Manual CPU)
- `R`: Reset simulasi
- `Esc`: Keluar
