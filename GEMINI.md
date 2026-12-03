# GEMINI.md — Contexto y Auditoría Técnica (`Small-Videogame` / *Swamp Escape*)

## 1. Resumen Ejecutivo

**Swamp Escape** (`Small-Videogame`) es un videojuego arcade 2D de acción y plataformas desarrollado originalmente en C++11 y SFML 2.x como proyecto académico de Ciencias de la Computación.

Tras la modernización y las Fases 1, 2 y 3, el proyecto cuenta con:
- **Lenguaje:** C++17 (`CMAKE_CXX_STANDARD 17`, sin extensiones propietarias, compilación limpia con `-Wall -Wextra`).
- **Motor multimedia:** **SFML 3.0** (`SFML::Graphics`, `SFML::Window`, `SFML::System`, `SFML::Audio`).
- **Sistema de compilación:** **CMake** (`CMakeLists.txt`), con detección automática de SFML 3 (`find_package`) y respaldo automático con `FetchContent` (`SFML 3.0.0`).
- **Arquitectura y jugabilidad:** Gestión de memoria con `std::unique_ptr`, caché centralizada (`ResourceManager`), menú visual *Swamp Escape* con música y récords persistentes (`./highscore.dat`), selección de personaje jugable (`Woodcutter`, `GraveRobber`, `SteamMan`) con estadísticas diferenciadas, escenario de pantano con parallax de 5 capas, suelo y plataformas one-way (`Terrain`/`Collider`), combate con `J`, sistema de vidas dinámico y HUD pixel art, enemigos data-driven (`Vulture`, `Hyena`, `Scorpio`) y jefe de pantano (`Battle turtle`) cada 120 puntos con barra de vida.

---

## 2. Arquitectura del Proyecto

```text
Small-Videogame/
├── CMakeLists.txt           # Configuración CMake (C++17 + SFML 3.0 + todos los módulos activos + copia de assets)
├── GEMINI.md                # Este documento de contexto técnico
├── main.cpp                 # Punto de entrada: carga highscore.dat, crea MenuScene y arranca "Swamp Escape" (576x324)
├── headers/include/         # Cabeceras públicas (.h) desacopladas, con prefijos sf:: y std::
│   ├── Animation.h          # Spritesheet horizontal, reinicio seguro, orientación nativa y soporte one-shot
│   ├── BaseScene.h          # Escena base polimórfica (entidades en std::unique_ptr y borrado diferido)
│   ├── Character.h          # Jugador data-driven (plataformas one-way, combate J, vapor SteamMan, HP dinámico, knockback/displace)
│   ├── CharacterData.h      # Enum CharacterType y tabla CharacterConfig (Woodcutter, GraveRobber, SteamMan)
│   ├── CharacterSelectScene.h # Selector animado de 3 personajes con barras de stats (VIDA/VELOCIDAD/FUERZA) y retorno con ESC
│   ├── Collider.h           # Colisionador AABB con origen superior izquierdo (sf::FloatRect) y resolución de aterrizaje
│   ├── EndScene.h           # Pantalla de Game Over (Enter -> PlayScene conservando personaje, Escape -> MenuScene)
│   ├── Enemy.h              # Sistema data-driven EnemyType (Vulture, Hyena, Scorpio, BattleTurtle) con IA, repulsión y animaciones
│   ├── Entity.h             # Interfaz base abstracta de entidades
│   ├── Game.h               # Singleton Meyers y game loop (60 FPS, dt acotado, quit(), limpieza de ResourceManager)
│   ├── Global.h             # Estado global (highScore persistente en ./highscore.dat y selectedCharacter)
│   ├── MenuScene.h          # Menú visual "Swamp Escape" (Play -> CharacterSelectScene, Records, Exit, MenuBGM.wav)
│   ├── PlayScene.h          # Escenario parallax (5 capas), plataformas, props, oleadas, jefe cada 120 pts y HUD
│   ├── ResourceManager.h    # Caché centralizada de sf::Texture y sf::Font con validación y std::runtime_error
│   └── Terrain.h            # Generador de suelo y plataformas con tiles 32x32 vía ResourceManager y Collider
├── src/                     # Implementaciones (.cpp) compiladas como unidades independientes (todas activas)
│   ├── Animation.cpp
│   ├── BaseScene.cpp
│   ├── Character.cpp
│   ├── CharacterSelectScene.cpp
│   ├── Collider.cpp
│   ├── EndScene.cpp
│   ├── Enemy.cpp
│   ├── Game.cpp
│   ├── Global.cpp
│   ├── MenuScene.cpp
│   ├── PlayScene.cpp
│   ├── ResourceManager.cpp
│   └── Terrain.cpp
└── assets/                  # Sprites, menú, efectos, fuentes (.ttf), tilesets, enemigos, jefes y música (.wav)
```

### Flujo de Ejecución y Mecánicas
1. `main.cpp` carga `./highscore.dat`, crea `MenuScene` y ejecuta `Game::create(sf::VideoMode({576, 324}), std::move(scene), "Swamp Escape")` dentro de un bloque `try/catch`.
2. **Selección de personaje (`CharacterSelectScene`, `CharacterData.h`, `Global::selectedCharacter`):**
   - Al pulsar `PLAY` en `MenuScene`, se abre `CharacterSelectScene` mostrando a **Woodcutter** (`maxHP = 4`, `moveSpeed = 180`, `jumpSpeed = -420`, `attackDamage = 2`), **GraveRobber** (`maxHP = 3`, `moveSpeed = 235`, `jumpSpeed = -460`, `attackDamage = 1`, cooldown rápido `0.34 s`) y **SteamMan** (`maxHP = 3`, `moveSpeed = 155`, `jumpSpeed = -395`, `attackDamage = 3`, mayor alcance de ataque y efecto de vapor `SteamMan_steam_14x28.png`).
   - Navegación con `A`/`D` o `Izquierda`/`Derecha` (animaciones `idle` en vivo y vista previa `attack1` al enfocar), confirmación con `Enter`/`Space` (guarda `Global::selectedCharacter` e inicia `PlayScene`) y regreso a `MenuScene` con `Escape`. Al reintentar desde `EndScene`, se conserva el personaje elegido.
3. **Escenario y plataformas (`PlayScene`, `Terrain`, `Collider`):**
   - Fondo parallax de 5 capas (`Layers/1.png`–`5.png`) con desplazamiento horizontal suave en bucle vinculado a la posición X del jugador.
   - Suelo continuo en `y = 260` (18 tiles de `32x32`: `Tile_01/02/03` + fila inferior `Tile_12`, altura sólida `64 px`) y 3 plataformas elevadas one-way (`Tile_07/08/09`: izquierda `x=[48..176], y=196`, derecha `x=[400..528], y=196`, central `x=[224..352], y=132`).
   - El jugador (`Character`) atraviesa plataformas elevadas al saltar desde abajo (`velocity.y < 0`), aterriza al descender (`velocity.y >= 0`) y puede descender a través de ellas pulsando `S`/`Down`.
   - Props ambientales estáticos de `3 Objects/` (`Willows/1.png`, `Trees/1.png`, `Trees/2.png`, `Bushes/1,4,5,7.png`) ubicados detrás de las entidades.
3. **Enemigos data-driven (`EnemyType`) y combate:**
   - **`Vulture`** (volador): rebota sobre la arena (`y <= 205`), `HP = 1`, `+15 pts`, animaciones `walk`/`attack`/`hurt`/`death` (`48x48`).
   - **`Hyena`** (corredor terrestre rápido): gravedad y aterrizaje en suelo/plataformas, persigue al jugador y puede saltar hacia plataformas, `HP = 1`, `+20 pts`.
   - **`Scorpio`** (patrullero terrestre resistente): gravedad y plataformas, patrulla y persigue a media distancia, `HP = 2` (con invulnerabilidad breve `0.32 s` tras golpe), `+25 pts`.
   - **`BattleTurtle`** (jefe de pantano): aparece cada múltiplo de `120` puntos (`120, 240, 360...`) sin solapar jefes activos; sprite `72x72` escalado `1.15x`, `HP = 8`, barra de vida centrada en la parte superior del HUD, embestida de ataque (`Battle_turtle_attack2.png`), y `+100 pts` al ser derrotado.

---

## 3. Assets Integrados

- **Menú (`assets/menu-tiles/`):** `swampescape-logo.png`, `play-sel/unsel.png`, `records-sel/unsel.png`, `exit-sel/unsel.png`, `back-sel.png`.
- **Escenario (`assets/swamp-game-tileset/`):**
  - `2 Background/Layers/1.png`–`5.png` (5 capas parallax `576x324`) y `Background.png` (menú/Game Over).
  - `1 Tiles/`: `Tile_01.png`, `Tile_02.png`, `Tile_03.png`, `Tile_12.png` (suelo), `Tile_07.png`, `Tile_08.png`, `Tile_09.png` (plataformas elevadas).
  - `3 Objects/`: `Willows/1.png`, `Trees/1.png`, `Trees/2.png`, `Bushes/1.png`, `Bushes/4.png`, `Bushes/5.png`, `Bushes/7.png`.
- **Personajes (`assets/characters/`):**
  - `1 Woodcutter/`, `2 GraveRobber/` y `3 SteamMan/`: `idle` (4f), `run` (6f), `jump` (6f), `attack1` (6f, frames activos 3-4), `hurt` (3f), `death` (6f).
- **Efectos (`assets/characters/4 Effects/`):** `Run_dust_8x38.png` (6f de 38x8) y `SteamMan_steam_14x28.png` (4f de 28x14, vapor al atacar o correr con `SteamMan`).
- **Enemigos (`assets/desert-enemys/`):** `4 Vulture/`, `2 Hyena/`, `3 Scorpio/` (cada uno con `walk`, `attack`, `hurt`, `death`, orientación nativa izquierda).
- **Jefe (`assets/swamp-bosses/2 Battle turtle/`):** `Battle_turtle_walk.png`, `Battle_turtle_attack2.png`, `Battle_turtle_hurt.png`, `Battle_turtle_death.png` (`72x72`, orientación nativa izquierda).
- **Fuentes (`assets/font/`):** `Cave-Story.ttf` y `pixelated.ttf`.
- **Música (`assets/music/`):** `MenuBGM.wav` (`MenuScene`) y `GameBGM.wav` (`PlayScene`).

---

## 4. Auditoría Técnica

### 4.1 Modernización Inicial (C++17 + SFML 3.0 + CMake)
- Desacoplamiento completo de cabeceras/fuentes, eliminación de `using namespace` en `.h`, migración integral a API SFML 3.0 y build reproducible con `CMakeLists.txt` (`find_package` + `FetchContent` de SFML `3.0.0`).

### 4.2 Fase 1 — Saneamiento Técnico
- Memoria segura con `std::unique_ptr` en `Game` (singleton Meyers) y `BaseScene`; detención explícita de `bgm`; `break;` tras colisión; retorno a menú con `Escape` en `EndScene`.
- Física y animaciones dependientes únicamente de `elapsed` (`dt` acotado a `0.05 s`), ejes de control desacoplados, reinicio seguro de `Animation`, orientación nativa corregida, RNG `std::mt19937` con spawn seguro y hitboxes ajustadas.

### 4.3 Fase 2 — Recursos, Identidad, Combate y HUD
- `ResourceManager` centralizado para `sf::Texture` y `sf::Font` con validación y excepciones descriptivas.
- Identidad *Swamp Escape*, menú visual navegable con subvista de Récords, persistencia en `./highscore.dat`, `MenuBGM.wav`/`GameBGM.wav`.
- Combate con `J` (cooldown y frames activos 3-4), efecto `Run_dust_8x38.png`, sistema de vidas (`HP = 3`) con hurt, invulnerabilidad + parpadeo, muerte animada y HUD de corazones.

### 4.4 Fase 3 — Escenario Parallax, Plataformas, Enemigos Data-Driven y Jefe
- **Parallax y plataformas:** 5 capas parallax en bucle sin bordes negros; `Collider` y `Terrain` refactorizados con origen superior izquierdo (`sf::FloatRect`) y activados en `CMakeLists.txt`; suelo continuo y 3 plataformas elevadas one-way integradas en `Character` y `Enemy`; props estáticos del pantano.
- **Enemigos data-driven (`EnemyType`):** Tabla de especificaciones (`EnemySpec`) soportando `Vulture` (volador), `Hyena` (perseguidor rápido con saltos) y `Scorpio` (patrullero resistente con `HP = 2`), con animaciones completas `walk`/`attack`/`hurt`/`death`, física terrestre e invulnerabilidad por golpe (`0.32 s`).
- **Jefe de pantano (`BattleTurtle`):** Aparece cada múltiplo de `120` puntos, mayor tamaño/hitbox (`72x72` x `1.15`), `HP = 8`, ataque con embestida, barra de vida visible en la zona superior central del HUD y recompensa de `+100` puntos al caer.
- **Pulido de HUD y colisión repelente:**
  - Corazones del HUD en `PlayScene` dibujados en estilo **pixel art nítido** (cuadrícula 9x8 / interior 7x6 en bloques `sf::RectangleShape` a escala entera 2x con borde oscuro y brillo blanco de 1 px; carmesí llenos y gris oscuro vacíos).
  - Colisión repelente con separación física inmediata de hitboxes (respetando `[0, 576]`, incluso mientras el jugador es invulnerable), knockback mutuo (`Character::displace()` / `Character::applyKnockback()` con `vx = ±260`, `vy = -140` y fricción rápida; `Enemy::displace()` / `Enemy::applyRepulsion()` en `-dirX`) y orientación automática de `faceR` hacia el atacante para contraatacar con `J`.
- **Selector de personajes (`CharacterSelectScene` y `CharacterData.h`):**
  - `Character` refactorizado a arquitectura data-driven con `CharacterType` (`Woodcutter`, `GraveRobber`, `SteamMan`), persistencia en `Global::selectedCharacter`, daño y vidas reflejados dinámicamente en combate y HUD, y efecto `SteamMan_steam_14x28.png` para `SteamMan`.
  - Nueva escena `CharacterSelectScene` integrada entre `MenuScene` y `PlayScene` con tarjetas animadas en vivo, vista previa de ataque, barras de `VIDA`/`VELOCIDAD`/`FUERZA`, `MenuBGM.wav` y retorno con `Escape`.

### 4.5 Oportunidades de Mejora Futura
- **Efectos de sonido (SFX):** Añadir `sf::SoundBuffer` en `ResourceManager` para salto, golpe de hacha, daño, derrota de enemigo y aparición de jefe.
- **Proyectiles y variedad de jefes:** Reutilizar `Bullet1.png`–`Bullet4.png` de `Battle turtle` para ataques a distancia o alternar jefes con `1 Centipede/` y `3 Big bloated/`.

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

---

## 6. Convenciones de Desarrollo
- Mantener las cabeceras en `headers/include/` y las implementaciones en `src/`.
- No incluir archivos `.cpp` ni escribir `using namespace` en archivos `.h`.
- Obtener toda `sf::Texture` y `sf::Font` mediante `ResourceManager::getInstance()`.
- Usar `std::unique_ptr` para propiedad de escenas y entidades; hitboxes siempre con origen en esquina superior izquierda (`sf::FloatRect`).
- Escalar toda física, temporizadores y animaciones con `elapsed` (`dt`).
