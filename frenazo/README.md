# Frenazo — EiiB Music

Tape stop / tape start. Controles: PLAY/STOP, Stop Time, Start Time, Curve (doble clic = valor por defecto).

## Compilar
Sube esta carpeta a un repo de GitHub: el workflow `.github/workflows/build.yml` saca
- Mac: `Frenazo-Mac.pkg` (AU + VST3, universal) y un zip con los plugins sueltos
- Windows: `Frenazo-Windows-Setup.exe` y un zip con el VST3

Local: `cmake -B build && cmake --build build --config Release`
