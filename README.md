# Don - Key Reverb

**Reverberación pedagógica VST3 / AU para macOS (Free & Open Source)**  
**By Manuel Camargo — Don - Key Audio**

Don - Key Reverb es un plugin de reverberación gratuito y de código abierto (GNU GPLv3) diseñado especialmente para estudiantes de diseño sonoro, producción musical y mezcla. Combina únicamente los **controles esenciales** con una **ventana técnica visual en tiempo real**, **presets fotorrealistas** y una **ficha técnica acústica** de cada espacio.

---

## Características Principales

- **Controles Mínimos y Pedagógicos:**
  - `Input` (-24 dB a +12 dB)
  - `Pre-Delay` (0 ms a 250 ms)
  - `Decay / RT60` (0.2 s a 12.0 s)
  - `Absorción` (0 % a 100 % — simulación de absorción en agudos por materiales)
  - `Dry / Wet` (0 % a 100 %)
  - `Output` (-24 dB a +12 dB)
- **Ventana Técnica Visual (IR):** Visualiza en tiempo real la señal directa (*Dry*), la brecha de *Pre-Delay*, las *Reflexiones Tempranas* y la curva exponencial de *Decay (RT60)*, acompañada de una barra de guía pedagógica interactiva.
- **10 Presets para Diseño Sonoro con Imágenes Fotorrealistas y Ficha Acústica:**
  1. **Catedral** — Recinto sacro monumental (RT60 ~5.80 s, α ≈ 0.04–0.08)
  2. **Cueva** — Caverna subterránea natural (RT60 ~3.60 s, α ≈ 0.12–0.22)
  3. **Baño** — Cuarto pequeño con azulejos (RT60 ~0.85 s, α ≈ 0.02–0.05)
  4. **Oficina** — Espacio corporativo acondicionado (RT60 ~0.45 s, α ≈ 0.45–0.70)
  5. **Pasillo Hotel** — Corredor largo alfombrado (RT60 ~1.35 s, α ≈ 0.25–0.38)
  6. **Bodega** — Nave industrial de concreto (RT60 ~2.80 s, α ≈ 0.06–0.14)
  7. **Interior Auto** — Cabina compacta de vehículo (RT60 ~0.25 s, α ≈ 0.45–0.62)
  8. **Subway** — Estación y túnel subterráneo (RT60 ~2.40 s, α ≈ 0.05–0.10)
  9. **Teatro** — Auditorio y sala acústica (RT60 ~1.65 s, α ≈ 0.35–0.50)
  10. **Ascensor** — Cabina metálica cerrada (RT60 ~0.55 s, α ≈ 0.08–0.15)
- **Botón de Créditos & Logo Don - Key Audio** integrado.

---

## Descarga e Instalación en macOS (VST3 / AU)

### Opción 1: Descarga automática desde GitHub Actions
Cada commit en `main` compila automáticamente el **Universal Binary (`arm64` Apple Silicon + `x86_64` Intel)** en macOS mediante `.github/workflows/build-macos.yml`.
1. Ve a la pestaña **Actions** del repositorio en GitHub.
2. Descarga el artefacto `Don-Key-Reverb-macOS-Universal.zip`.
3. Copia `Don - Key Reverb.vst3` a:
   `~/Library/Audio/Plug-Ins/VST3/`

### Opción 2: Compilar localmente en macOS
Requisitos: Xcode Command Line Tools y CMake 3.22+.

```bash
cmake -B build -G Xcode \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="11.0"
cmake --build build --config Release
```

Los plugins compilados quedarán en `build/DonKeyReverb_artefacts/Release/VST3/` y `AU/`.

---

## Licencia

Free & Open Source bajo licencia **GNU General Public License v3.0 (GPLv3)**.
