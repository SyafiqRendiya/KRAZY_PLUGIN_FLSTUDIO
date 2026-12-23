# KRAZI VST3 (JUCE 8 WebView2)

4-in-1 Wild West Audio Effect Plugin untuk **FL Studio (Windows 11 x64)**:
- **Module 01:** Halftime (`FWD`/`REV`, Transient Preserve, Pitch Offset, Band Split, Fade)
- **Module 02:** Granular (16-voice stereo ring-buffer, `FREEZE`, `POSITION`, Grain Blocks, `PING-PONG`, Randomization)
- **Module 03:** Shaper (Alight Motion × ShaperBox Bezier Curve Editor, Free Hz / Host Sync, `UNI`/`BI`, `RETRIG`/`1-SHOT`, Avee FFT Visualizer)
- **Module 04:** Sidechain (Tempo Sync / Manual / **FL Studio External Sidechain Bus**, Crossover `LOW`/`HIGH`, Attack/Release/Threshold)
- **Master Safety:** Transparent `tanh` soft-clip ceiling di akhir signal chain.

## Cara Build `KRAZI.vst3` Otomatis di GitHub Actions
1. Buat repository baru di GitHub (misal `KRAZI-VST3`).
2. Upload semua isi folder ini (termasuk folder `.github/workflows/build.yml`) ke branch `main`.
3. Buka tab **Actions** → pilih workflow **Build KRAZI VST3 (Windows x64)**.
4. Tunggu proses selesai (~4–7 menit), lalu download artifact **`KRAZI-VST3-Windows-x64`**.
5. Ekstrak dan copy folder **`KRAZI.vst3`** ke:
   ```
   C:\Program Files\Common Files\VST3\
   ```
6. Buka FL Studio → **Options → Manage plugins → Find installed plugins**, lalu load **KRAZI** di Mixer track!

## Revisi / Update
Kalau ada error saat build di GitHub Actions atau bug di FL Studio, cukup copy log error / jelaskan gejalanya — edit file terkait, push ulang ke GitHub, dan download `KRAZI.vst3` hasil build terbaru.
