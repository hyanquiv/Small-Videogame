# GEMINI.md — Contexto y Auditoría Técnica (`Small-Videogame`)

## 1. Resumen Ejecutivo

**Small-Videogame** (*Jungle Arcade* / *Mario Bros RP*) es un videojuego arcade 2D desarrollado originalmente en C++11 y SFML 2.x como proyecto académico de Ciencias de la Computación.

Tras la modernización y la Fase 1 de saneamiento técnico, el proyecto utiliza:
- **Lenguaje:** C++17 (`CMAKE_CXX_STANDARD 17`, sin extensiones propietarias, compilación limpia con `-Wall -Wextra`).
- **Motor multimedia:** **SFML 3.0** (`SFML::Graphics`, `SFML::Window`, `SFML::System`, `SFML::Audio`).
- **Sistema de compilación:** **CMake** (`CMakeLists.txt`), con detección automática de SFML 3 instalada en el sistema (`find_package`) y descarga automática de `SFML 3.0.0` vía `FetchContent` como respaldo.
- **Arquitectura segura:** Gestión de memoria con `std::unique_ptr`, física y animaciones independientes de los FPS (`elapsed`), RNG moderno (`std::mt19937`) y hitboxes ajustadas a los píxeles reales de cada sprite.

---

## 2. Arquitectura del Proyecto

```text
Small-Videogame/
├── CMakeLists.txt           # Configuración CMake (C++17 + SFML 3.0 + copia de assets)
├── GEMINI.md                # Este documento de contexto técnico
├── main.cpp                 # Punto de entrada: crea MenuScene con std::make_unique y arranca Game (576x324)
├── headers/include/         # Cabeceras públicas (.h) desacopladas, con prefijos sf:: y std::
│   ├── Animation.h          # Animación por spritesheet horizontal, reinicio seguro y orientación nativa
│   ├── BaseScene.h          # Escena base polimórfica (propietaria de entidades vía std::unique_ptr)
│   ├── Character.h          # Personaje jugable (física con dt, controles desacoplados, hitbox ajustada)
│   ├── Collider.h           # [Inactivo] Colisionador AABB con resolución de empuje
│   ├── EndScene.h           # Escena de Game Over (Enter -> PlayScene, Escape -> MenuScene)
│   ├── Enemy.h              # Enemigo (Vulture) con dt, RNG std::mt19937, spawn seguro y hitbox ajustada
│   ├── Entity.h             # Interfaz base abstracta de entidades
│   ├── Game.h               # Singleton Meyers y game loop principal (60 FPS, dt acotado, escenas con unique_ptr)
│   ├── Global.h             # Estado compartido entre escenas (highScore)
│   ├── MenuScene.h          # Pantalla de inicio
│   ├── PlayScene.h          # Escena principal de juego (spawn con dt, colisiones, puntaje, BGM con stop en dtor)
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
│   └── Terrain.cpp          # [Excluido del build hasta su integración]
└── assets/                  # Sprites, fuentes (.ttf), tilesets y música (.wav)
```

### Flujo de Ejecución
1. `main.cpp` crea `std::make_unique<MenuScene>()` y llama a `Game::create(sf::VideoMode({576, 324}), std::move(scene), "Jungle Arcade")` seguido de `g.run()`.
2. `Game::run()` ejecuta el bucle principal a 60 FPS: procesa eventos SFML 3.0 (`window.pollEvent()` con `std::optional`), calcula un `elapsed` acotado a `0.05 s`, actualiza la escena activa, renderiza y realiza transiciones diferidas moviendo `std::unique_ptr<BaseScene>`. Al cerrar la ventana, libera `currentScene` y `nextScene` antes de salir para detener audio y destruir recursos ordenadamente.
3. Transiciones de escena:
   - `MenuScene` (`Enter`) -> `PlayScene`
   - `PlayScene` (colisión con enemigo, detiene `bgm` en `~PlayScene()`) -> `EndScene`
   - `EndScene` (`Enter`) -> `PlayScene` | `EndScene` (`Escape`) -> `MenuScene`
4. `PlayScene` crea un `Character` (suelo en `y = 210`) y genera un nuevo `Enemy` cada 20 s de tiempo acumulado (`elapsed`), evitando que los enemigos aparezcan encima de la posición del jugador; el puntaje incrementa con `elapsed` y actualiza `Global::highScore`.

---

## 3. Auditoría Técnica

### 3.1 Problemas Resueltos en la Modernización (C++17 + SFML 3.0 + CMake)
- **Compilación monolítica acoplada eliminada:** Se suprimieron todos los `#include "...cpp"` en `main.cpp`, `Game.h`, `PlayScene.h`, `Character.h`, `Enemy.h` y `Terrain.h`. Cada `.cpp` compila como unidad de traducción independiente y enlaza vía CMake.
- **Higiene de cabeceras:** Se eliminaron `using namespace std;` y `using namespace sf;` de todos los archivos `.h`, usando prefijos explícitos `std::` y `sf::`.
- **Headers estándar y polimorfismo seguro:** Se añadieron los encabezados estándar faltantes (`<algorithm>`, `<cmath>`, `<cstdlib>`, `<ctime>`, `<optional>`, `<memory>`, `<random>`) y destructores virtuales (`virtual ~BaseScene() = default;`, `virtual ~Entity() = default;`).
- **Migración completa a SFML 3.0:** `sf::VideoMode({576, 324})`, bucle de eventos con `std::optional` e `is<sf::Event::Closed>()`, teclas con alcance fuerte `sf::Keyboard::Key::*`, transformaciones con vectores 2D, `std::optional<sf::Sprite>` / `std::optional<sf::Text>`, `sf::IntRect({pos}, {size})` y `.position`/`.size`, `findIntersection()`, `sf::Font::openFromFile(...)` y `sf::Music::setLooping(true)`.
- **Build reproducible multiplataforma:** `CMakeLists.txt` configura C++17, compila `main.cpp` y los `.cpp` activos de `src/` y copia automáticamente `assets/` junto al ejecutable.

### 3.2 Problemas Resueltos en la Fase 1 de Saneamiento Técnico
- **Gestión de memoria segura (`std::unique_ptr`) y flujo de escenas:**
  - `Game` usa singleton Meyers y `std::unique_ptr<BaseScene>` para `currentScene` y `nextScene`, liberando todas las escenas y recursos al cerrar la ventana.
  - `BaseScene` posee sus entidades en `std::vector<std::unique_ptr<Entity>>`; `remove()` borra diferidamente liberando la memoria sin fugas.
  - `PlayScene::~PlayScene()` detiene `bgm` explícitamente al cambiar de escena o salir; el bucle de colisión incluye `break;` tras disparar `EndScene` para evitar múltiples transiciones en un mismo frame.
  - `EndScene` permite volver a `MenuScene` con `Escape` además de reiniciar `PlayScene` con `Enter`.
- **Física independiente de FPS y controles responsivos:**
  - Se eliminaron los `sf::Clock` internos de `Character` y `Enemy`; tanto física como animaciones usan únicamente `elapsed` (`dt`, acotado a `50 ms` en `Game::update()`).
  - `Character` implementa `velocity` (`sf::Vector2f`), `gravity` (`980 px/s²`), `jumpSpeed` (`-420 px/s`), `moveSpeed` (`180 px/s`) y bandera `isGrounded` con suelo en `y = 210`.
  - Ejes de control desacoplados: permite movimiento horizontal en el aire (`A`/`D` o flechas), salto con `W`/`Up`/`Space` solo desde el suelo, y ataque (`J`) sin bloquear el desplazamiento.
- **Corrección de bugs en `Animation` y RNG de `Enemy`:**
  - `bool faceR = true;` inicializado explícitamente en `Character` y `Enemy`.
  - `Animation` rastrea la textura activa y reinicia `currentFrame = 0` y `totalTime = 0.0f` cuando cambia `nFrames` o la textura, evitando frames fuera de rango.
  - `Animation::updateAnim()` soporta orientación nativa (`nativeFacesRight`), corrigiendo la orientación de `Enemy` (`Vulture_walk.png` mira nativamente a la izquierda) y sincronizando `faceR` con `vellEnemy.x >= 0`.
  - `Enemy` reemplaza `srand(time(0))` por un generador compartido `std::mt19937` y garantiza una distancia mínima de spawn (`160 px`) respecto a la posición del jugador.
- **Hitboxes ajustadas:**
  - `Character::getHitbox()` y `Enemy::getHitbox()` devuelven `sf::FloatRect` recortados al cuerpo real de cada sprite (compensando el volteo horizontal y descartando márgenes transparentes de 48x48), usados en `Character::collidesWithEnemy()`.

### 3.3 Deuda Técnica Conocida (Pendiente para Futuras Iteraciones)
- **Módulos inactivos:** `Terrain` (`Terrain.h`/`Terrain.cpp`) y `Collider` (`Collider.h`/`Collider.cpp`) son compatibles con C++17 y SFML 3.0, pero siguen excluidos de `CMakeLists.txt` hasta integrarse en `PlayScene` (plataformas y resolución de colisión AABB).
- **Mecánica de ataque:** La tecla `J` ejecuta la animación de ataque de `Woodcutter`, pero aún no aplica daño ni derrota a los enemigos (pendiente definir hitbox de ataque / cooldown).
- **Gestión centralizada de recursos:** Cada entidad carga sus propias texturas desde disco (`loadFromFile`) en su constructor; para muchos enemigos simultáneos convendrá introducir una caché de recursos (`ResourceManager`).

---

## 4. Compilación y Ejecución (Windows)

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

## 5. Convenciones de Desarrollo
- Mantener las cabeceras en `headers/include/` y las implementaciones en `src/`.
- No incluir archivos `.cpp` ni escribir `using namespace` en archivos `.h`.
- Usar `std::unique_ptr` para propiedad de escenas y entidades; no introducir `new`/`delete` manuales.
- Declarar `sf::Texture` y `sf::Font` **antes** que `std::optional<sf::Sprite>` y `std::optional<sf::Text>` en los miembros de clase.
- Comprobar siempre el valor de retorno de `loadFromFile` / `openFromFile` (`[[nodiscard]]` en SFML 3.0).
- Escalar toda física, temporizadores y animaciones con `elapsed` (`dt`).
