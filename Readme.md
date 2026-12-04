# Swamp Escape

Videojuego arcade 2D de acción y plataformas desarrollado en **C++17** y **SFML 3.0** (proyecto académico modernizado).

## Características

- **3 personajes jugables** (*Woodcutter*, *GraveRobber* y *SteamMan*), cada uno con estadísticas propias y récord persistente en `highscore.dat`.
- **Combate estilo Souls:** combos de 3 golpes, *Parry* con desvío de proyectiles (`x2` puntos por *Parry Kill*), *Dodge Roll* con i-frames y estamina.
- **Nivel de scroll lateral con parallax:** plataformas *one-way*, cajas destructibles, sub-jefe **Battle Turtle** y batalla final contra **Centipede**.
- **Audio integrado:** música `.wav` y efectos de sonido sintetizados proceduralmente.

## Controles

- `A` / `D` o `←` / `→`: Moverse
- `W` / `Espacio` / `↑`: Saltar (`S` / `↓`: bajar de plataformas)
- `J`: Combo de 3 golpes / *Parry* y desvío
- `Shift` / `K`: Rodar (*Dodge Roll*)
- `Esc` / `P`: Pausar

## Requisitos

- Compilador compatible con **C++17** (GCC/MinGW, Clang o MSVC)
- **CMake 3.28+** (y Git para la descarga automática de dependencias)
- **SFML 3.0** *(opcional: CMake lo descarga automáticamente con `FetchContent` si no está instalado)*

## Compilación y ejecución

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

*(Si usas Ninja, añade `-G Ninja` al primer comando).*

Ejecución:

- **Windows:** `.\build\JungleArcade.exe` *(o `.\build\Release\JungleArcade.exe` con MSVC)*
- **Linux / macOS:** `./build/JungleArcade`
