# GEMINI.md — Contexto y Auditoría Técnica (`Small-Videogame` / *Swamp Escape*)

## 1. Resumen Ejecutivo

**Swamp Escape** (`Small-Videogame`) es un videojuego arcade 2D desarrollado originalmente en C++11 y SFML 2.x como proyecto académico de Ciencias de la Computación.

Tras la modernización, la Fase 1 de saneamiento técnico y la Fase 2 de arquitectura y jugabilidad, el proyecto cuenta con:
- **Lenguaje:** C++17 (`CMAKE_CXX_STANDARD 17`, sin extensiones propietarias, compilación limpia con `-Wall -Wextra`).
- **Motor multimedia:** **SFML 3.0** (`SFML::Graphics`, `SFML::Window`, `SFML::System`, `SFML::Audio`).
- **Sistema de compilación:** **CMake** (`CMakeLists.txt`), con detección automática de SFML 3 instalada en el sistema (`find_package`) y descarga automática de `SFML 3.0.0` vía `FetchContent` como respaldo.
- **Arquitectura y jugabilidad:** Gestión de memoria con `std::unique_ptr`, caché centralizada de recursos (`ResourceManager`), menú visual navegable de *Swamp Escape* con música y persistencia de récords (`./highscore.dat`), física independiente de FPS (`elapsed`), combate cuerpo a cuerpo con `J`, sistema de vidas (`HP = 3`) y HUD de corazones.

---

## 2. Arquitectura del Proyecto

```text
Small-Videogame/
├── CMakeLists.txt           # Configuración CMake (C++17 + SFML 3.0 + copia de assets)
├── GEMINI.md                # Este documento de contexto técnico
├── main.cpp                 # Punto de entrada: carga highscore.dat, crea MenuScene y arranca "Swamp Escape" (576x324)
├── headers/include/         # Cabeceras públicas (.h) desacopladas, con prefijos sf:: y std::
│   ├── Animation.h          # Spritesheet horizontal, reinicio seguro, orientación nativa y soporte one-shot (loop/finished)
│   ├── BaseScene.h          # Escena base polimórfica (propietaria de entidades vía std::unique_ptr y borrado diferido)
│   ├── Character.h          # Jugador (física dt, combate con cooldown/hitbox activa, HP=3, hurt, invulnerabilidad y muerte)
│   ├── Collider.h           # [Inactivo] Colisionador AABB con resolución de empuje
│   ├── EndScene.h           # Pantalla de Game Over (Enter -> PlayScene, Escape -> MenuScene)
│   ├── Enemy.h              # Enemigo (Vulture) con dt, RNG std::mt19937, spawn seguro y hitbox ajustada
│   ├── Entity.h             # Interfaz base abstracta de entidades
│   ├── Game.h               # Singleton Meyers y game loop principal (60 FPS, dt acotado, quit(), limpieza de caché)
│   ├── Global.h             # Estado global y persistencia de highScore en ./highscore.dat (<fstream>)
│   ├── MenuScene.h          # Menú visual "Swamp Escape" (Play/Records/Exit, subvista de Records, MenuBGM.wav)
│   ├── PlayScene.h          # Escena principal (combate, efectos de polvo, GameBGM.wav, HUD de puntaje y corazones)
│   ├── ResourceManager.h    # Caché centralizada de sf::Texture y sf::Font con validación y std::runtime_error
│   └── Terrain.h            # [Inactivo] Plataforma / terreno con Collider
├── src/                     # Implementaciones (.cpp) compiladas como unidades independientes
│   ├── Animation.cpp
│   ├── BaseScene.cpp
│   ├── Character.cpp
│   ├── Collider.cpp         # [Excluido del build hasta su integración]
│   ├── EndScene.cpp
│   ├── Enemy.cpp
│   ├── Game.cpp
│   ├── Global.cpp
│   ├── MenuScene.cpp
│   ├── PlayScene.cpp
│   ├── ResourceManager.cpp
│   └── Terrain.cpp          # [Excluido del build hasta su integración]
└── assets/                  # Sprites, menú, efectos, fuentes (.ttf), tilesets y música (.wav)
```

### Flujo de Ejecución
1. `main.cpp` carga `./highscore.dat` (`Global::loadHighScore()`), crea `std::make_unique<MenuScene>()` y arranca `Game::create(sf::VideoMode({576, 324}), std::move(scene), "Swamp Escape")` dentro de un bloque `try/catch` para reportar errores de carga de `ResourceManager`.
2. `Game::run()` ejecuta el bucle principal a 60 FPS (`elapsed <= 0.05 s`), procesa eventos SFML 3.0 y realiza transiciones diferidas moviendo `std::unique_ptr<BaseScene>`. Al cerrar la ventana o invocar `Game::quit()`, libera `nextScene`, `currentScene` y vacía `ResourceManager` antes de terminar.
3. Transiciones de escena:
   - `MenuScene` (`MenuBGM.wav`): menú navegable con `W`/`S` o `Up`/`Down` y `Enter` (`Play` -> `PlayScene`, `Records` -> subvista de récord con `back-sel.png`, `Exit` -> `Game::quit()`).
   - `PlayScene` (`GameBGM.wav`): al derrotar enemigos con `J` suma `+15` puntos y lanza efecto `Run_dust_8x38.png`; al recibir daño pierde 1 vida (`Woodcutter_hurt.png` + 1 s de invulnerabilidad con parpadeo); al llegar a `HP == 0` guarda `highscore.dat` si aplica, reproduce `Woodcutter_death.png` y pasa a `EndScene`.
   - `EndScene`: `Enter` -> `PlayScene` | `Escape` -> `MenuScene`.

---

## 3. Assets Integrados

- **Menú (`assets/menu-tiles/`):** `swampescape-logo.png` (250x125), `play-sel.png`/`play-unsel.png`, `records-sel.png`/`records-unsel.png`, `exit-sel.png`/`exit-unsel.png`, `back-sel.png` (160x80).
- **Personaje (`assets/characters/1 Woodcutter/`):** `Woodcutter_idle.png` (4f), `Woodcutter_run.png` (6f), `Woodcutter_jump.png` (6f), `Woodcutter_attack1.png` (6f, frames activos 3-4), `Woodcutter_hurt.png` (3f), `Woodcutter_death.png` (6f).
- **Efectos (`assets/characters/4 Effects/`):** `Run_dust_8x38.png` (6 frames de 38x8, reproducido al eliminar enemigos).
- **Enemigo (`assets/desert-enemys/4 Vulture/`):** `Vulture_walk.png` (4f, orientación nativa izquierda).
- **Escenario (`assets/swamp-game-tileset/2 Background/`):** `Background.png` (576x324).
- **Fuentes (`assets/font/`):** `Cave-Story.ttf` y `pixelated.ttf`.
- **Música (`assets/music/`):** `MenuBGM.wav` (`MenuScene`) y `GameBGM.wav` (`PlayScene`).

---

## 4. Auditoría Técnica

### 4.1 Modernización Inicial (C++17 + SFML 3.0 + CMake)
- Eliminados todos los `#include "...cpp"` y `using namespace` en cabeceras; compilación por unidades de traducción con `CMakeLists.txt` (`find_package` + fallback `FetchContent` de SFML `3.0.0`).
- Migración completa a la API de SFML 3.0 (`sf::VideoMode({576, 324})`, `pollEvent()` con `std::optional`, `sf::Keyboard::Key::*`, `std::optional<sf::Sprite>`/`sf::Text`, `sf::IntRect({pos}, {size})`, `findIntersection()`, `openFromFile()`, `setLooping(true)`).

### 4.2 Fase 1 — Saneamiento Técnico
- **Memoria y escenas:** `std::unique_ptr` en `Game` (singleton Meyers) y `BaseScene`; detención explícita de `bgm` en destructores; `break;` tras colisión y soporte de `Escape` en `EndScene`.
- **Física y controles:** Eliminados los `sf::Clock` internos de `Character` y `Enemy`; movimiento, salto (`isGrounded`, suelo `y = 210`, `gravity = 980 px/s²`, `jumpSpeed = -420 px/s`) y animaciones guiados únicamente por `elapsed` (`dt`), con ejes desacoplados.
- **Animación, RNG y hitboxes:** `faceR = true` inicializado, reinicio seguro de `Animation`, orientación nativa corregida para `Vulture_walk.png`, RNG compartido `std::mt19937` con spawn seguro (`160 px`) y `getHitbox()` recortado a píxeles reales en `Character` y `Enemy`.

### 4.3 Fase 2 — Recursos, Identidad, Combate y HUD
- **`ResourceManager` centralizado:** Singleton con `std::unordered_map<std::string, sf::Texture>` y `std::unordered_map<std::string, sf::Font>`; valida `loadFromFile`/`openFromFile` y lanza `std::runtime_error` descriptivo ante errores. `Character`, `Enemy`, `MenuScene`, `PlayScene` y `EndScene` consumen recursos compartidos sin duplicarlos por instancia.
- **Identidad *Swamp Escape*, menú y récords:** Ventana titulada `"Swamp Escape"`, menú visual navegable por flanco de tecla con logo y botones de `menu-tiles/`, subvista de Récords con `back-sel.png`, `MenuBGM.wav` / `GameBGM.wav`, y persistencia automática de `Global::highScore` en `./highscore.dat`.
- **Combate funcional (`J`):** Cooldown de ataque (`0.55 s`) y `Character::getAttackHitbox()` (`std::optional<sf::FloatRect>`) activa exclusivamente en los frames 3 y 4 del barrido de hacha (`Woodcutter_attack1.png`). Impactar enemigos los elimina con `remove()`, suma `+15` puntos al `score` y reproduce `Run_dust_8x38.png`.
- **Sistema de vida (`HP = 3`) y HUD:** `Character` inicia con `3` vidas, `invulnerableTimer = 1.0 s` con parpadeo alpha tras recibir daño, `Woodcutter_hurt.png` cuando sobrevive al golpe, `Woodcutter_death.png` al llegar a `HP == 0` antes de pasar a `EndScene`, y HUD de corazones en la esquina superior derecha de `PlayScene`.

### 4.4 Deuda Técnica Pendiente (Futuras Iteraciones)
- **Módulos inactivos:** `Terrain` (`Terrain.h`/`Terrain.cpp`) y `Collider` (`Collider.h`/`Collider.cpp`) son compatibles con C++17 y SFML 3.0, pero siguen excluidos de `CMakeLists.txt` hasta integrarse como plataformas jugables en `PlayScene`.
- **Efectos de sonido (SFX):** Actualmente hay música de fondo (`MenuBGM.wav`, `GameBGM.wav`); añadir SFX cortos (salto, golpe de hacha, daño, enemigo derrotado) con `sf::SoundBuffer` en `ResourceManager` mejoraría la retroalimentación.
- **Variedad de enemigos / oleadas:** Actualmente `PlayScene` solo instancia `Vulture`; existen otros assets en `assets/desert-enemys/` disponibles para futuros tipos de enemigos.

---

## 5. Compilación y Ejecución (Windows)

Con **MinGW-w64 + Ninja** (entorno instalado en esta máquina):

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\JungleArcade.exe
```

Con **Visual Studio (MSVC)**:

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\JungleArcade.exe
```

*(La carpeta `assets/` se copia automáticamente junto al ejecutable tras compilar, por lo que puedes ejecutarlo tanto desde la raíz del proyecto como desde el directorio del binario).*

---

## 6. Convenciones de Desarrollo
- Mantener las cabeceras en `headers/include/` y las implementaciones en `src/`.
- No incluir archivos `.cpp` ni escribir `using namespace` en archivos `.h`.
- Obtener toda `sf::Texture` y `sf::Font` mediante `ResourceManager::getInstance()`.
- Usar `std::unique_ptr` para propiedad de escenas y entidades; no introducir `new`/`delete` manuales.
- Escalar toda física, temporizadores y animaciones con `elapsed` (`dt`).
