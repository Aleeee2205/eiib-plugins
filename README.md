# EiiB Music Plugins

Tres plugins de efecto hechos con JUCE 8.0.6. Salen en AU + VST3 para Mac (universal: Apple Silicon e Intel) y VST3 para Windows.

| Plugin | Inspirado en | Qué hace |
|---|---|---|
| **Bombo** | Kickstart | Baja el volumen en cada tiempo, sincronizado al BPM (sidechain sin tener que rutear nada) |
| **Mutante** | Little AlterBoy | Mueve el tono y el formante por separado, con modo robot, drive y mix |
| **Vaivén** | PanCake | Autopan con LFO sincronizado al BPM |

## Controles

**Bombo**
- **Mix**: cuánto baja el volumen (100% lo baja completo en el golpe)
- **Curva**: Clasico, Corto, Largo, Pegao, Suave
- **Modo**:
  - **Tempo**: se agacha solo, sincronizado al BPM
  - **Sidechain**: se agacha cada vez que suena lo que le mandes por sidechain (por ejemplo el kick). La luz **GOLPE** parpadea con cada golpe que detecta
- **Ritmo / Largo**: en Tempo es cada cuánto se agacha (1/16 … 1 compas). En Sidechain es cuánto dura la bajada después de cada golpe
- **Umbral** (solo en Sidechain): qué tan fuerte tiene que sonar el kick para disparar. Si no parpadea, bájalo; si dispara con cosas que no son el kick, súbelo

### Sidechain en FL Studio (kick → bass)
1. Pon **Bombo** en el canal del mixer del **bass** y ponle **Modo: Sidechain**
2. Selecciona el canal del **kick** en el mixer, clic derecho en la flechita de abajo del canal del bass → **Sidechain to this track**
3. En Bombo abre el menú del plugin (el engranaje ⚙ arriba) → **Processing** → en **Sidechain** escoge el canal del kick
4. Dale play: la luz GOLPE parpadea con cada kick y el bass se agacha

**Mutante**
- **Tono**: de -12 a +12 semitonos (va por semitonos enteros). Con doble clic vuelve a 0
- **Formante**: de -12 a +12 (más arriba suena más fino, más abajo más grueso). Con doble clic vuelve a 0
- **Robot**: voz monótona robótica
- **Drive**: saturación suave
- **Mix** y **Salida**
- Hecho para voz: trabaja ciclo por ciclo (PSOLA) para que suene natural, sin el sonido metálico de un vocoder. Las s, f y respiraciones no cambian de tono
- Latencia: ~47 ms (2244 muestras a 48 kHz). El plugin se la reporta al DAW, así que el DAW la compensa solo

**Vaivén**
- **Ritmo**: de 1/32 hasta 4 compases, con tresillos (T) y con puntillo (D)
- **Forma**: Seno, Triangulo, Cuadrada, Rampa sube, Rampa baja
- **Profundidad**: qué tan lejos va hacia los lados
- **Fase**: corre el punto de arranque (0–360°)

Bombo y Vaivén siguen al tempo del DAW cuando le das play. Con el DAW parado siguen corriendo solos al BPM del proyecto, así que los puedes oír mientras ajustas.

## Cómo compilar (GitHub Actions)

1. Sube esta carpeta a un repo nuevo en GitHub (por ejemplo `eiib-plugins`)
2. Cada push a `main` compila todo. Los instaladores salen en **Actions → el build → Artifacts**:
   - `EiiB-Plugins-Mac` → `.pkg` (instala en `/Library/Audio/Plug-Ins/`)
   - `EiiB-Plugins-Windows` → `.exe` (instala en `C:\Program Files\Common Files\VST3`)
3. Si le pones un tag `v1.0.0` y lo subes (`git tag v1.0.0 && git push --tags`), además te crea un Release con los dos instaladores.

### En la Mac, la primera vez
El `.pkg` no está firmado con cuenta de Apple Developer. Si macOS lo bloquea: clic derecho → Abrir, o ve a **Ajustes del Sistema → Privacidad y seguridad → Abrir igualmente**.

## Compilar en tu máquina (opcional)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Opciones útiles:
- `-DJUCE_DIR=/ruta/a/JUCE`: usa una copia de JUCE que ya tengas, así no la baja de nuevo
- `-DEIIB_STANDALONE=ON`: compila también versiones standalone para probar sin DAW
- `-DEIIB_BUILD_TESTS=ON`: compila `DspTests`, que prueba el audio sin abrir un DAW y escribe WAVs de ejemplo

## Estructura

```
shared/EiiBUI.h            estilo visual común (perillas, menús, encabezado)
plugins/Bombo/Source/      BomboDsp.h tiene el audio, PluginEditor la interfaz
plugins/Mutante/Source/    MutanteDsp.h: phase vocoder + envolvente cepstral
plugins/Vaiven/Source/     VaivenDsp.h: LFO + paneo de potencia constante
tests/DspTests.cpp         pruebas offline
installer/windows.iss      instalador de Windows (Inno Setup)
.github/workflows/         build de Mac y Windows
```
