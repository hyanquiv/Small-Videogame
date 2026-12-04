# Swamp Escape

Videojuego arcade 2D de acción y plataformas desarrollado en **C++17** y **SFML 3.0**.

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
