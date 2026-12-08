# Sailor Star — Interactive A* Pathfinding Lab (C + Raylib)

Media pembelajaran interaktif berbasis bahasa **C** dan **Raylib** untuk mendampingi **Modul Ajar Algoritma A\* (*A-Star Pathfinding*) — Proyek PathQuest**.

## 4 Mode Interaktif
1. **Manual CPU (`1`)**: Pemain berperan sebagai antrean prioritas A\* dengan mengklik kandidat *Open Set* bernilai `f(n) = g(n) + h(n)` terkecil pada Peta LKPD 4×4 maupun Peta Bahan Bacaan 5×6, lengkap dengan *Live Trace Table* dan *blameless hint*.
2. **Triple Race (`2`)**: Balapan serentak **A\*** vs **Dijkstra** vs **Greedy Best-First** pada **5 Skenario Peta 6×6 LKPD** (*Laut Terbuka, Karang Tengah, Jebakan Greedy, Labirin Karang, Teluk Buntu*) + fitur gambar/hapus Karang (`#`) *click & drag* serentak!
3. **Terrain & Admissibility Lab (`3`)**: Eksperimen Jalur C Pengayaan pada peta 8×10 dengan **Arus Badai (`~3`)**, sakelar **4-Arah (Manhattan)** vs **8-Arah (Euclidean)**, dan *slider* bobot heuristik `w` (`0.0 – 4.0`) untuk menguji langsung syarat *admissible*.
4. **Bug Clinic Detective (`4`)**: Simulasi visual dan perbaikan interaktif 4 *bug* khas A\* Python (*Negative-Index Wrap `-1`*, *Infinite Loop tanpa `closed_set`*, *Jalan Mundur lupa `.reverse()`*, dan *Jebakan Greedy `f = h`*).

## Cara Build & Menjalankan (Gentoo Linux)
```bash
cd /home/rin/sailor-star
make        # Kompilasi ./sailor_star dengan pkg-config raylib
make test   # Jalankan unit test engine A* (verifikasi seluruh angka LKPD)
./sailor_star
```

## Pintasan Keyboard
- `1` / `2` / `3` / `4`: Berpindah antar 4 mode
- `Space`: *Auto-Step* (Mode 1) / *Play-Pause* (Mode 2)
- `Right Arrow`: *Step-by-Step* (Mode 2)
- `H`: Tampilkan/sembunyikan *Hint* kandidat `f(n)` terkecil (Mode 1)
- `R`: Reset simulasi
- `Esc`: Keluar
