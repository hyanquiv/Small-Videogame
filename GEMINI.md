# GEMINI.md — Contexto y Auditoría Técnica (`Small-Videogame` / *Swamp Escape*)

## 1. Resumen Ejecutivo

**Swamp Escape** (`Small-Videogame`) es un videojuego arcade 2D de acción y plataformas desarrollado originalmente en C++11 y SFML 2.x como proyecto académico de Ciencias de la Computación.

Tras la modernización y las Fases 1, 2 y 3, el proyecto cuenta con:
- **Lenguaje:** C++17 (`CMAKE_CXX_STANDARD 17`, sin extensiones propietarias, compilación limpia con `-Wall -Wextra`).
- **Motor multimedia:** **SFML 3.0** (`SFML::Graphics`, `SFML::Window`, `SFML::System`, `SFML::Audio`).
- **Sistema de compilación:** **CMake** (`CMakeLists.txt`), con detección automática de SFML 3 (`find_package`) y respaldo automático con `FetchContent` (`SFML 3.0.0`).
- **Arquitectura y jugabilidad:** Gestión de memoria con `std::unique_ptr`, caché centralizada (`ResourceManager`), sintetizador procedural de efectos de sonido (`SoundManager` en PCM 16-bit mono a `44100 Hz` con pool de 8 canales `sf::Sound`), menú visual *Swamp Escape* con música y récords persistentes (`./highscore.dat`), selección de personaje jugable (`Woodcutter`, `GraveRobber`, `SteamMan`), escenario expandido de `2304x324` con scroll lateral (`sf::View`), parallax de 5 capas, 7 plataformas one-way (`Terrain`/`Collider`), cajas destructibles y santuario animado (`Chest`/`Rune`), combate estilo **Souls** (combos encadenados de 3 golpes `attack1`–`attack3`, **Parry por prioridad de golpe**, **Dodge Roll** con `LShift`/`K` e i-frames, estamina y curación por baja), *screen shake* y *hit-stop*, enemigos con preparación legible (`Vulture`, `Hyena`, `Scorpio`, `Mummy`) y jefe de pantano (`Battle turtle`) cada 120 puntos.

---

## 2. Arquitectura del Proyecto

```text
Small-Videogame/
├── CMakeLists.txt           # Configuración CMake (C++17 + SFML 3.0 + todos los módulos activos + copia de assets)
├── GEMINI.md                # Este documento de contexto técnico
├── generate_controls_buttons.py # Generador Python (Pillow) de controls-sel.png y controls-unsel.png (160x80)
├── main.cpp                 # Punto de entrada: carga highscore.dat, crea MenuScene y arranca "Swamp Escape" (576x324)
├── headers/include/         # Cabeceras públicas (.h) desacopladas, con prefijos sf:: y std::
│   ├── Animation.h          # Spritesheet horizontal, reinicio seguro, orientación nativa y soporte one-shot
│   ├── BaseScene.h          # Escena base polimórfica (entidades en std::unique_ptr y borrado diferido)
│   ├── Character.h          # Jugador data-driven (combos 1-2-3, Dodge Roll LShift/K, estamina 100, curación rally, vapor SteamMan)
│   ├── CharacterData.h      # Enum CharacterType y tabla CharacterConfig (Woodcutter, GraveRobber, SteamMan + attack1..3)
│   ├── CharacterSelectScene.h # Selector animado de 3 personajes con barras de stats (VIDA/VELOCIDAD/FUERZA) y retorno con ESC
│   ├── Collider.h           # Colisionador AABB con origen superior izquierdo (sf::FloatRect) y resolución de aterrizaje
│   ├── EndScene.h           # Pantalla de Game Over (Enter -> PlayScene conservando personaje, Escape -> MenuScene)
│   ├── Enemy.h              # Enemigos data-driven (Vulture, Hyena, Scorpio, Mummy, BattleTurtle), telegraph, attackHitbox y stun
│   ├── Entity.h             # Interfaz base abstracta de entidades
│   ├── Game.h               # Singleton Meyers y game loop (60 FPS, dt acotado, quit(), limpieza de ResourceManager)
│   ├── Global.h             # Estado global (highScore en ./highscore.dat, selectedCharacter, masterVolume e isMuted)
│   ├── MenuScene.h          # Menú visual "Swamp Escape" (Play -> CharacterSelectScene, Records, Controles, Exit, MenuBGM.wav)
│   ├── PlayScene.h          # Nivel 2304x324 con scroll lateral, pausa (Esc/P), Parry, cajas/cofre, parallax, shake y HUD
│   ├── ResourceManager.h    # Caché centralizada de sf::Texture y sf::Font con validación y std::runtime_error
│   ├── SoundManager.h       # Síntesis procedural de 8 SFX (44100 Hz PCM 16-bit mono) y pool rotativo de 8 sf::Sound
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
│   ├── SoundManager.cpp
│   └── Terrain.cpp
└── assets/                  # Sprites, menú, efectos, fuentes (.ttf), tilesets, enemigos, jefes y música (.wav)
```

### Flujo de Ejecución y Mecánicas
1. `main.cpp` carga `./highscore.dat`, crea `MenuScene` y ejecuta `Game::create(sf::VideoMode({576, 324}), std::move(scene), "Swamp Escape")` dentro de un bloque `try/catch`.
2. **Selección de personaje (`CharacterSelectScene`, `CharacterData.h`, `Global::selectedCharacter`):**
   - Al pulsar `PLAY` en `MenuScene`, se abre `CharacterSelectScene` mostrando a **Woodcutter** (`maxHP = 4`, `moveSpeed = 180`, `jumpSpeed = -420`, `attackDamage = 2`), **GraveRobber** (`maxHP = 3`, `moveSpeed = 235`, `jumpSpeed = -460`, `attackDamage = 1`, cooldown rápido `0.34 s`) y **SteamMan** (`maxHP = 3`, `moveSpeed = 155`, `jumpSpeed = -395`, `attackDamage = 3`, mayor alcance de ataque y efecto de vapor `SteamMan_steam_14x28.png`).
   - Navegación con `A`/`D` o `Izquierda`/`Derecha` (animaciones `idle` en vivo y vista previa `attack1` al enfocar), confirmación con `Enter`/`Space` (guarda `Global::selectedCharacter` e inicia `PlayScene`) y regreso a `MenuScene` con `Escape`. Al reintentar desde `EndScene`, se conserva el personaje elegido.
3. **Escenario expandido (`2304x324`) y plataformas (`PlayScene`, `Terrain`, `Collider`):**
   - Mundo de 4 pantallas de ancho (`2304x324`) seguido suavemente por `worldView` (`sf::View` de `576x324`, `cameraX` acotada a `[288, 2016]`) combinada con *screen shake* y HUD fijo en `window.getDefaultView()`.
   - Fondo parallax de 5 capas (`Layers/1.png`–`5.png`) sincronizado con `cameraX`, suelo continuo de `74` tiles (`Tile_01/02/03` + `Tile_12`), **7 plataformas elevadas one-way** (`Tile_07/08/09`), decoración ambiental (`Willows/1`–`3`, `Trees/1`–`3`, `Bushes/`, `Fence/1`–`3`, `Pointers/1`–`3`), **6 cajas destructibles** (`Boxes/1`–`3`: `+10 pts`, `+25` estamina) y un **santuario animado** (`Chest.png` + `Rune.png` al final en `x = 2164`: curación completa y `+150 pts`).
4. **Combate estilo Souls y enemigos (`EnemyType`):**
   - **Parry por prioridad de golpe:** `PlayScene` evalúa `player->getAttackHitbox()` antes del daño enemigo; en choque simultáneo anula daño al jugador (`0.25 s` de inmunidad frente a ese enemigo), aturde al enemigo (`0.65 s` con retroceso y tinte dorado), reembolsa `+20` de estamina, dispara *hit-stop* (`0.04 s`) + *screen shake* (`6.5f`), destello blanco/dorado y texto flotante `"PARRY!"`.
   - **Dodge Roll (`LShift` o `K`):** `0.32 s` de duración, `0.55 s` de cooldown, `360 px/s`, coste `30` de estamina, i-frames totales atravesando enemigos sin colisión repelente, cancelación responsiva y rastro de polvo (`Run_dust_8x38.png`).
   - **Estamina y Curación por baja (*Rally*):** Barra pixel art verde (`100`, regeneración `28/s` tras `0.45 s`; atacar cuesta `20`, rodar `30`) debajo de los corazones; derrotar a un enemigo restaura `+1 HP` (hasta `maxHP`) con destello verde y texto `"+1 HP"`.
   - **Enemigos distribuidos por las 4 zonas** con fase de preparación (*telegraph*) legible y `getAttackHitbox()`: `Vulture` (`HP 1`, `+15`), `Hyena` (`HP 1`, `+20`), `Scorpio` (`HP 2`, `+25`), `Mummy` (`HP 3`, `+35`, espada curva) y el jefe `BattleTurtle` (`HP 8`, `+100`) cada múltiplo de `120` puntos.

---

## 3. Assets Integrados

- **Menú (`assets/menu-tiles/`):** `swampescape-logo.png`, `play-sel/unsel.png`, `records-sel/unsel.png`, `controls-sel/unsel.png`, `exit-sel/unsel.png`, `back-sel.png`.
- **Escenario (`assets/swamp-game-tileset/`):**
  - `2 Background/Layers/1.png`–`5.png` (5 capas parallax `576x324`) y `Background.png` (menú/Game Over).
  - `1 Tiles/`: `Tile_01.png`, `Tile_02.png`, `Tile_03.png`, `Tile_12.png` (suelo), `Tile_07.png`, `Tile_08.png`, `Tile_09.png` (plataformas elevadas).
  - `3 Objects/`: `Willows/1`–`3.png`, `Trees/1`–`3.png`, `Bushes/1,4,5,7,8.png`, `Fence/1`–`3.png`, `Pointers/1`–`3.png`, `Boxes/1`–`3.png` (cajas destructibles).
  - `4 Animated objects/`: `Chest.png` (4f de 32x32) y `Rune.png` (4f de 16x16) para el santuario final.
- **Personajes (`assets/characters/`):**
  - `1 Woodcutter/`, `2 GraveRobber/` y `3 SteamMan/`: `idle` (4f), `run` (6f), `jump` (6f), `attack1`/`attack2`/`attack3` (6f cada una, frames activos 3-4), `hurt` (3f), `death` (6f).
- **Efectos (`assets/characters/4 Effects/`):** `Run_dust_8x38.png` (6f de 38x8: impactos, destello de Parry y rastro de Dodge Roll) y `SteamMan_steam_14x28.png` (4f de 28x14, vapor al atacar o correr con `SteamMan`).
- **Enemigos (`assets/desert-enemys/`):** `4 Vulture/`, `2 Hyena/`, `3 Scorpio/`, `5 Mummy/` (cada uno con `walk`, `attack`, `hurt`, `death`, orientación nativa izquierda).
- **Jefe (`assets/swamp-bosses/2 Battle turtle/`):** `Battle_turtle_walk.png`, `Battle_turtle_attack2.png`, `Battle_turtle_hurt.png`, `Battle_turtle_death.png` (`72x72`, orientación nativa izquierda).
- **Fuentes (`assets/font/`):** `pixelated.ttf` (fuente única unificada en todo el juego con `setSmooth(false)` en `ResourceManager`); `Cave-Story.ttf` permanece en disco como legado sin referencias activas.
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
- **Combos de 3 golpes (`attack1`–`attack3`) y *Screen Shake* (`sf::View`):**
  - Máquina de estados en `Character` con `comboStep` (`1 -> 2 -> 3`), ventana de encadenamiento (`comboWindowTimer = 0.35 s`), buffer de entrada (`queuedNextAttack`) y detección de flanco (`justPressedJ`) que evita auto-encadenar al mantener `J` presionado.
  - Escalado por golpe: **Golpe 1** (`attack1`, daño `1x`, impulso `+40 px/s`), **Golpe 2** (`attack2`, daño `1.25x`/`+1`, impulso `+65 px/s`), **Golpe 3 / Remate** (`attack3`, daño `2x`, hitbox `+25%` más ancha, impulso `+95 px/s`, mayor retroceso en `Enemy` con seguimiento por `swingId`, bonificación `+50%` de puntaje al derrotar y recuperación `>= 0.35 s`).
  - *Screen shake* en `PlayScene` mediante `worldView` (`sf::View` centrada en `{288, 162}` con desplazamiento aleatorio `std::mt19937` y decaimiento lineal según el golpe: `2.5 / 0.08 s`, `4.0 / 0.11 s`, `7.0 / 0.18 s`), *hit-stop* sutil en impactos, HUD fijo con `window.getDefaultView()` y cartel visual `COMBO x2` / `COMBO x3!`.
- **Combate estilo Souls y Nivel Expandido (`2304x324`):**
  - **Parry por prioridad de golpe:** `PlayScene` evalúa la hitbox de ataque del jugador antes que el daño enemigo; al chocar simultáneamente con un enemigo en fase amenazante, anula daño (`0.25 s` de inmunidad frente a ese enemigo), aturde al enemigo (`Enemy::applyParryStun()`, `0.65 s`), reembolsa `+20` de estamina, activa *hit-stop* (`0.04 s`) + *screen shake* (`6.5f`), destello blanco/dorado y texto `"PARRY!"`.
  - **Dodge Roll (`LShift` / `K`), Estamina y Curación (*Rally*):** `Character` incorpora esquiva (`0.32 s`, cooldown `0.55 s`, `360 px/s`, i-frames atravesando enemigos, cancelación responsiva y rastro de polvo), estamina (`100`, regeneración `28/s` tras `0.45 s`, coste `30` rodar / `20` atacar, barra verde pixel art en HUD) y curación `+1 HP` con destello verde al derrotar enemigos.
  - **Nivel con scroll lateral (`2304x324`):** Cámara `worldView` con seguimiento suave (`[288, 2016]`), parallax de 5 capas, 7 plataformas elevadas, props completos (`Willows`, `Trees`, `Bushes`, `Fence`, `Pointers`), 6 cajas destructibles (`Boxes/1`–`3`), santuario animado (`Chest.png` + `Rune.png`) y enemigos (`Hyena`, `Scorpio`, `Mummy`, `Vulture`) con preparación (*telegraph*) legible repartidos en las 4 zonas.
- **Audio Procedural (`SoundManager`) y Control de Volumen Global (`Global`):**
  - `Global::masterVolume` (`80.0f` por defecto, `0–100`), `Global::isMuted` y `Global::getEffectiveVolume()` gobiernan de forma unificada el volumen de todos los SFX (`SoundManager::play()`) y de la música (`MenuScene::bgm`, `CharacterSelectScene::bgm`, `PlayScene::bgm`).
  - `SoundManager` sintetiza 8 `sf::SoundBuffer` en memoria (PCM 16-bit mono a `44100 Hz`, `{sf::SoundChannel::Mono}`) durante el arranque en `main.cpp`, con pool rotativo de 8 canales `sf::Sound`, variación aleatoria de tono (`0.95`–`1.05`) y cierre ordenado en `Game::run()` (`SoundManager::shutdown()`).
  - Efectos integrados: `Parry` (choque metálico resonante `1480 Hz`/`2210 Hz` + transitorio de `15 ms`), `Slash` (barrido descendente `420 -> 110 Hz`, tono más grave en `attack3`), `Hit` (golpe seco `140 -> 45 Hz` en enemigos y cajas), `Roll` (whoosh filtrado de `0.18 s`), `Heal` (arpegio `Do5-Mi5-Sol5` en curación rally y santuario), `Hurt` (diente de sierra `190 -> 65 Hz` distorsionado), y blips UI `MenuSelect` (`660 Hz`) / `MenuConfirm` (`880 Hz`).
- **Menú de Pausa en `PlayScene` (`isPaused`):**
  - Activación por flanco con `Escape` o `P` (mientras el jugador vive): congela la simulación completa (física, enemigos, temporizadores, cámara/shake y puntuación) y pausa/reanuda `PlayScene::bgm`.
  - Overlay pixel art fijo (`window.getDefaultView()`) con velo oscuro, panel de doble borde, título `"PAUSA"` y 4 opciones navegables con `W`/`S` o `Arriba`/`Abajo`: **Continuar**, **Volumen / Mutear** (`A`/`D` o `Izq`/`Der` en pasos de `10%`, `Enter`/`M` para silenciar con barra visual de 10 segmentos), **Reiniciar** (`PlayScene` manteniendo personaje) y **Volver al Menú** (`MenuScene`).
- **Panel de Controles en `MenuScene` (`MenuSubState::Controls`):**
  - Navegación principal ampliada a 4 opciones (`PLAY` → `RECORDS` → `CONTROLES` → `EXIT`) mediante sprites consistentes cargados vía `ResourceManager`.
  - Subestado `MenuSubState::Controls` con marco pixel art de doble borde, tabla en dos columnas (insignias de teclas para movimiento, salto, Dodge Roll, combo 3 golpes/Parry y pausa), recordatorio de las reglas Souls (`+1 HP` al matar / estamina al hacer Parry), sprite `back-sel.png` y retorno al menú con `Enter`, `Escape` o `Backspace`.
- **Homogeneización Visual, Tipografía `pixelated.ttf`, Logo Ampliado y Assets de Controles:**
  - Script `generate_controls_buttons.py` en la raíz que genera `assets/menu-tiles/controls-sel.png` y `assets/menu-tiles/controls-unsel.png` (`160x80`, tablón pixel art idéntico a `play`/`records`/`exit`, texto `"CONTROLES"` centrado, tono apagado en `unsel` y brillo verde-dorado + adornos laterales en `sel`), cargados como sprites nativos en `MenuScene` y copiados automáticamente a `build/assets/menu-tiles/`.
  - Logo `swampescape-logo.png` ampliado a escala `1.35f` en `MenuScene` (origen visual `{105.0f, 54.5f}` centrado en `{288.0f, 68.0f}`) con reacomodo vertical equilibrado de los 4 botones (`y = 158, 195, 232, 269`) sin solapamientos.
  - Unificación total a `assets/font/pixelated.ttf` con `setSmooth(false)` en `ResourceManager::getFont()` (eliminando toda referencia a `Cave-Story.ttf`) y escalado general de textos (~20–25%+) en el HUD y textos flotantes de `PlayScene`, menú de pausa, `CharacterSelectScene`, `MenuScene` (Récords y Controles) y `EndScene`.

### 4.5 Oportunidades de Mejora Futura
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
