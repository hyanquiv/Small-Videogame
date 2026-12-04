# GEMINI.md — Contexto y Auditoría Técnica (`Small-Videogame` / *Swamp Escape*)

## 1. Resumen Ejecutivo

**Swamp Escape** (`Small-Videogame`) es un videojuego arcade 2D de acción y plataformas desarrollado originalmente en C++11 y SFML 2.x como proyecto académico de Ciencias de la Computación.

Tras la modernización y las Fases 1, 2, 3 y 4, el proyecto cuenta con:
- **Lenguaje:** C++17 (`CMAKE_CXX_STANDARD 17`, sin extensiones propietarias, compilación limpia con `-Wall -Wextra`).
- **Motor multimedia:** **SFML 3.0** (`SFML::Graphics`, `SFML::Window`, `SFML::System`, `SFML::Audio`).
- **Sistema de compilación:** **CMake** (`CMakeLists.txt`), con detección automática de SFML 3 (`find_package`) y respaldo automático con `FetchContent` (`SFML 3.0.0`).
- **Arquitectura y jugabilidad:** Gestión de memoria con `std::unique_ptr`, caché centralizada (`ResourceManager` con soporte opcional de suavizado/mipmap para logos de alta resolución y `setSmooth(false)` en `pixelated.ttf`), sintetizador procedural de 8 SFX (`SoundManager` en PCM 16-bit mono a `44100 Hz`), menú principal *Swamp Escape* reconstruido desde cero en estilo pixel art homogéneo (conservando únicamente `swampescape-logo.png`), récords persistentes **por personaje** en `./highscore.dat`, selector de personaje jugable (`Woodcutter`, `GraveRobber`, `SteamMan`), recorrido curado de `2304x324` **sin respawn infinito** con scroll lateral (`sf::View`), parallax de 5 capas, plataformas one-way (`Terrain`/`Collider`), cajas destructibles y santuario de curación previo al jefe, combate estilo **Souls** (combos encadenados `attack1`–`attack3`, **Parry** con desvio de proyectiles y **x2 puntos por Parry Kill**, **Dodge Roll** con `LShift`/`K` e i-frames, estamina y curación por baja), enemigos con aggro por proximidad y **dirección de ataque bloqueada**, sub-jefe de élite **`Battle Turtle`** con doble cañón, y sala final bloqueada (`x >= 1728`) contra el jefe **`Centipede`** con barra estilo Souls, carga tipo tren + plataforma temporal y moneda animada de victoria (`Coin.png`).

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
│   ├── Character.h          # Jugador data-driven (combos 1-2-3, Dodge Roll LShift/K, estamina 100, límites de arena)
│   ├── CharacterData.h      # Enum CharacterType y tabla CharacterConfig (Woodcutter, GraveRobber, SteamMan + attack1..3)
│   ├── CharacterSelectScene.h # Selector animado de 3 personajes con barras de stats, récord personal e insignia ESC VOLVER
│   ├── Collider.h           # Colisionador AABB con origen superior izquierdo (sf::FloatRect) y resolución de aterrizaje
│   ├── EndScene.h           # Pantalla de Game Over y Victoria (puntaje final, récord del personaje y badge NUEVO RECORD)
│   ├── Enemy.h              # Enemigos data-driven (Vulture, Hyena, Scorpio, Mummy, BattleTurtle, Centipede), aggro, dirección bloqueada y eventos de jefe
│   ├── Entity.h             # Interfaz base abstracta de entidades
│   ├── Game.h               # Singleton Meyers y game loop (60 FPS, dt acotado, quit(), limpieza de ResourceManager y SoundManager)
│   ├── Global.h             # Estado global (highScores por personaje en ./highscore.dat, selectedCharacter, masterVolume e isMuted)
│   ├── MenuScene.h          # Menú pixel art construido desde cero (solo conserva swampescape-logo.png; JUGAR, RECORDS, CONTROLES, SALIR)
│   ├── PlayScene.h          # Nivel 2304x324 sin respawn, proyectiles desviables, sala de jefe Centipede, plataforma temporal, Coin.png y pausa
│   ├── ResourceManager.h    # Caché centralizada de sf::Texture (con smooth/mipmap opcional) y sf::Font (setSmooth(false))
│   ├── SoundManager.h       # Síntesis procedural de 8 SFX (44100 Hz PCM 16-bit mono) y pool rotativo de 8 sf::Sound
│   └── Terrain.h            # Generador de suelo y plataformas con tiles 32x32 y activación dinámica (isActive/setActive)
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
└── assets/                  # Sprites, logo del menú, efectos, fuente pixelated.ttf, tilesets, enemigos, jefes y música (.wav)
```

### Flujo de Ejecución y Mecánicas
1. `main.cpp` carga `./highscore.dat`, inicializa `SoundManager`, crea `MenuScene` y ejecuta `Game::create(sf::VideoMode({576, 324}), std::move(scene), "Swamp Escape")`.
2. **Menú principal pixel art desde cero (`MenuScene`) y Récords por personaje (`Global`):**
   - Conserva únicamente `assets/menu-tiles/swampescape-logo.png` ampliado y centrado arriba; los 4 botones (`JUGAR`, `RECORDS`, `CONTROLES`, `SALIR`) y el botón `VOLVER` se dibujan con `sf::RectangleShape` (doble borde oscuro/verde-dorado, biseles, remaches, sombra y flechas animadas `>` `<`) y `pixelated.ttf`.
   - `Global::highScores` guarda y lee `./highscore.dat` de forma independiente para `WOODCUTTER`, `GRAVEROBBER` y `STEAMMAN` (con retrocompatibilidad para el formato numérico legado). La vista `RECORDS` muestra los 3 puntajes máximos etiquetados junto al sprite `idle` animado de cada héroe.
3. **Selección de personaje (`CharacterSelectScene`, `CharacterData.h`):**
   - Muestra a **Woodcutter** (`maxHP = 4`, `moveSpeed = 180`, `jumpSpeed = -420`, `attackDamage = 2`), **GraveRobber** (`maxHP = 3`, `moveSpeed = 235`, `jumpSpeed = -460`, `attackDamage = 1`) y **SteamMan** (`maxHP = 3`, `moveSpeed = 155`, `jumpSpeed = -395`, `attackDamage = 3`, efecto de vapor), junto con su récord personal y la insignia pixel art `< ESC VOLVER`.
4. **Recorrido sin respawn infinito (`0..1728`), IA refinada y `Battle Turtle`:**
   - Población fija y curada de enemigos (`Hyena`, `Vulture`, `Scorpio`, `Mummy`) en las Zonas 1–3, cajas destructibles (`Boxes/1`–`3`), santuario de curación (`Chest` + `Rune` en `x = 1648`, justo antes de la puerta del jefe) y el sub-jefe de élite **`Battle Turtle`** (`HP = 10`, `+100 pts`) custodiando la Zona 3.
   - **Aggro por proximidad y dirección bloqueada:** Los enemigos alternan entre `Idle` (`*_idle.png`) y patrulla corta local hasta que el jugador entra en su radio de interés (`~260 px` horizontal, `120 px` vertical), perdiendo interés si se aleja. Al iniciar un ataque, bloquean estrictamente su dirección `faceR` y trayectoria (*Attack Commitment*) hasta concluirlo.
   - **Doble cañón de `Battle Turtle`:** Dispara exclusivamente en 2 ángulos con la **bala clara adelante** (cañón frontal/líder, capa delantera) y la **bala opaca detrás** (cañón trasero, capa trasera con `16 px` de retraso longitudinal en salva paralela y `7.5 px` de desplazamiento perpendicular paralelo): **horizontal** (`Battle_turtle_attack4.png` con `Bullet2.png` clara líder y `Bullet1.png` opaca trasera) y **diagonal a 45° hacia arriba** (`Battle_turtle_attack3.png` con `Bullet4.png` clara líder y `Bullet3.png` opaca trasera). Alterna entre **Disparo Sincrónico (salva paralela simultánea)** y **Disparo Asíncrono (ráfaga alternada en 2 tiempos con `0.40 s` de retardo** manteniendo la dirección bloqueada, cancelándose el segundo disparo si muere o recibe *Parry stun*). Sus proyectiles se esquivan rodando o se desvían con un **Parry** devolviendo daño al enemigo.
   - **Bonificación por Parry Kill (`x2`):** Matar a un enemigo con un choque de Parry, durante/tras el aturdimiento por Parry o con un proyectil desviado otorga **el doble de puntos** y muestra `"+XX PARRY KILL!"`.
5. **Sala Final y Jefe `Centipede` (`1728..2304`) + Victoria (`Coin.png`):**
   - Al cruzar `x >= 1728`, la entrada izquierda se sella visual y físicamente, encerrando la cámara `sf::View` en la arena fija de `576x324` (`cameraX = 2016`), sin entrada de enemigos exteriores.
   - **Barra de vida estilo Souls:** Barra larga carmesí con estela retardada dorada y nombre `"CENTIPEDE"` (`24 HP`) fijada en la parte inferior de `window.getDefaultView()`.
   - **Patrones de `Centipede` (sin `Centipede_attack1.png`):**
     - `Centipede_attack2` (golpe vertical lento) y `Centipede_attack3` (mordida adelantada lenta), con amplio telegraph y dirección bloqueada.
     - `Centipede_attack4` (**Carga tipo Tren + Plataforma Temporal**): al preparar la carga aparece una plataforma elevada temporal en el centro de la sala (`x = 1952..2080, y = 198`) con tiles del pantano para esquivar por arriba; Centipede embiste de extremo a extremo y al estamparse contra la pared opuesta queda **aturdido ~1.85 s** para castigarlo, desapareciendo luego la plataforma temporal.
   - **Recompensa y Victoria:** Al completar `Centipede_death.png`, suelta la moneda animada `Coin.png`; al recogerla suma `+300 pts`, guarda el récord del personaje activo y muestra la pantalla de **VICTORIA!** en `EndScene`.

---

## 3. Assets Integrados

- **Menú (`assets/menu-tiles/`):** Únicamente `swampescape-logo.png` (se eliminaron los PNGs de botones y el script generador Python).
- **Escenario (`assets/swamp-game-tileset/`):**
  - `2 Background/Layers/1.png`–`5.png` (5 capas parallax `576x324`) y `Background.png` (menú/selector/fin).
  - `1 Tiles/`: `Tile_01/02/03/12.png` (suelo), `Tile_07/08/09.png` (6 plataformas permanentes + 1 plataforma temporal en la sala del jefe).
  - `3 Objects/`: `Willows/1`–`3.png`, `Trees/1`–`3.png`, `Bushes/1,4,5,7,8.png`, `Fence/1`–`3.png`, `Pointers/1`–`3.png`, `Boxes/1`–`3.png` (cajas destructibles).
  - `4 Animated objects/`: `Chest.png` (4f, `32x32`), `Rune.png` (4f, `16x16`) y `Coin.png` (4f, `10x10`, premio de victoria).
- **Personajes (`assets/characters/`):** `1 Woodcutter/`, `2 GraveRobber/` y `3 SteamMan/` (`idle`, `run`, `jump`, `attack1`–`attack3`, `hurt`, `death`) + `4 Effects/` (`Run_dust_8x38.png`, `SteamMan_steam_14x28.png`).
- **Enemigos (`assets/desert-enemys/`):** `2 Hyena/`, `3 Scorpio/`, `4 Vulture/`, `5 Mummy/` (`idle`, `walk`, `attack`, `hurt`, `death`, orientación nativa izquierda).
- **Sub-jefe (`assets/swamp-bosses/2 Battle turtle/`):** `Battle_turtle_idle.png`, `Battle_turtle_walk.png`, `Battle_turtle_attack3.png`, `Battle_turtle_attack4.png`, `Battle_turtle_hurt.png`, `Battle_turtle_death.png` y proyectiles `Bullet1.png`–`Bullet4.png`.
- **Jefe Final (`assets/swamp-bosses/1 Centipede/`):** `Centipede_idle.png`, `Centipede_walk.png`, `Centipede_attack2.png`, `Centipede_attack3.png`, `Centipede_attack4.png`, `Centipede_hurt.png`, `Centipede_death.png` (`72x72`, sin usar `Centipede_attack1.png`).
- **Fuentes (`assets/font/`):** `pixelated.ttf` (fuente única unificada con `setSmooth(false)` en `ResourceManager`).
- **Música (`assets/music/`):** `MenuBGM.wav` (`MenuScene`, `CharacterSelectScene`) y `GameBGM.wav` (`PlayScene`).

---

## 4. Auditoría Técnica

### 4.1 Modernización y Fases 1–3
- **Modernización + Fase 1:** C++17, SFML 3.0, CMake (`find_package` + `FetchContent`), `std::unique_ptr`, `dt` acotado (`0.05 s`), orientación nativa y `Animation` robusta.
- **Fase 2:** `ResourceManager`, identidad *Swamp Escape*, combate con `J`, sistema de HP/invulnerabilidad, HUD pixel art de corazones y música `.wav`.
- **Fase 3:** Nivel de `2304x324` con parallax de 5 capas, plataformas one-way (`Terrain`/`Collider`), selector de 3 personajes (`CharacterSelectScene`), combos de 3 golpes (`attack1`–`attack3`), *screen shake* (`sf::View`) + *hit-stop*, combate estilo Souls (**Parry**, **Dodge Roll**, estamina, curación por baja), sintetizador procedural de 8 SFX (`SoundManager`), control global de volumen/mute, menú de pausa en `PlayScene`, panel de controles en `MenuScene` y unificación total a `pixelated.ttf`.

### 4.2 Fase 4 — Rediseño del Menú, Récords por Personaje, IA Refinada, `Battle Turtle` y Jefe `Centipede`
- **Menú Principal reconstruido desde cero:** Se eliminaron `generate_controls_buttons.py` y todos los PNG de botones en `assets/menu-tiles/` y `build/assets/menu-tiles/` (conservando solo `swampescape-logo.png`, cargado con `smooth = true` y mipmaps en `ResourceManager` para un reescalado limpio desde `2126x1263`). `MenuScene` dibuja todos los botones (`JUGAR`, `RECORDS`, `CONTROLES`, `SALIR`, `VOLVER`) y paneles con `sf::RectangleShape` + `pixelated.ttf` e indicadores animados `>` `<`. `CharacterSelectScene` sustituyó `back-sel.png` por una insignia pixel art `< ESC VOLVER`.
- **Récords por personaje (`Global` + `highscore.dat` + `EndScene`):** Persistencia independiente para `WOODCUTTER`, `GRAVEROBBER` y `STEAMMAN`, vista `RECORDS` con sprites `idle` animados y nueva pantalla de **VICTORIA!** en `EndScene` con puntaje final, récord del personaje y badge `NUEVO RECORD PERSONAL!`.
- **Nivel sin respawn infinito e IA con dirección bloqueada:** Se eliminó el generador infinito de `PlayScene` en favor de una distribución curada; `Enemy` añade estado `Idle` + patrulla local, aggro por proximidad (`~260x120 px`), bloqueo estricto de `faceR`/trayectoria al iniciar cualquier ataque (*Attack Commitment*) y bonificación `x2` (`+XX PARRY KILL!`) al eliminar enemigos mediante Parry o proyectiles desviados.
- **Sub-jefe `Battle Turtle` con doble cañón paralelo y 2 modos de disparo:** Situado antes de la sala del jefe (`x = 1510`) con dos ángulos exclusivamente: horizontal (`Battle_turtle_attack4` + `Bullet2` clara adelante / `Bullet1` opaca detrás) y diagonal a 45° hacia arriba (`Battle_turtle_attack3` + `Bullet4` clara adelante / `Bullet3` opaca detrás). La bala opaca se desplaza `16 px` detrás en paralelo (`7.5 px` perpendicular hacia arriba/fondo) y se dibuja en capa trasera antes que la clara en `PlayScene`. Alterna entre **Disparo Sincrónico (salva paralela)** y **Disparo Asíncrono (ráfaga en 2 tiempos con `0.40 s` de intervalo**, cancelado si Battle Turtle muere o es aturdida por *Parry*); todos los proyectiles son esquivables con Dodge Roll y desviables con Parry hacia el enemigo.
- **Sala Final y Jefe `Centipede`:** Bloqueo de arena (`1728..2304`, cámara fija `576x324`), barra de vida estilo Souls en la parte inferior con estela retardada de daño, ataques lentos telegrafiados (`Centipede_attack2` y `Centipede_attack3`), carga tipo tren (`Centipede_attack4`) con plataforma temporal central (`Terrain::setActive`) y aturdimiento de `1.85 s` al estamparse contra la pared, más caída de la moneda animada `Coin.png` que dispara la pantalla de **Victoria**.

### 4.3 Oportunidades de Mejora Futura
- **Segundo nivel / jefe alternativo:** Integrar a `3 Big bloated/` como segundo jefe o modo *Boss Rush* seleccionable tras completar la victoria con los 3 personajes.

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
