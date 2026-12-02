# Stardew-valley

**Página web del trabajo práctico:** [link](https://qusisamimeza.github.io/Stardew-valley-web/)

Trabajo Práctico Final de *Taller de Programación* (FIUBA): juego de granja
multijugador cliente-servidor, con un lanzador en Qt, la vista del juego en SDL2
y un editor de mapas.

## Documentación

- [Manual de usuario](doc/documentacion/manual_de_usuario.pdf)
- [Manual de proyecto](doc/documentacion/manual_de_proyecto.pdf)

## Instalación

El instalador (Ubuntu/Debian) instala las dependencias del sistema, compila el
proyecto, corre los tests unitarios e instala el juego:

```zsh
./install.sh
```

| Qué | Dónde |
|---|---|
| Binarios (`stardew-valley-server`, `stardew-valley-client`, `stardew-valley-editor`) | `~/.local/bin` |
| Assets (sprites, audio, mapas, `collision.toml`) | `~/.local/share/stardew-valley` |
| Configuración del juego (`default_config.toml`) | `~/.config/stardew-valley` |

Si los tests fallan, no se instala nada. La compilación del instalador usa
`build-install/`, separada del `build/` de desarrollo.

Los binarios instalados leen y guardan mapas en `~/.local/share/stardew-valley/maps`;
los compilados en `build/` usan `assets/` del repositorio (se puede cambiar con
`-DSTARDEW_ASSETS_DIR=...` y `-DSTARDEW_CONFIG_DIR=...` al configurar CMake).

```zsh
stardew-valley-server 8080
stardew-valley-client
stardew-valley-editor
```

Para desinstalar (borra binarios, assets —incluidos los mapas creados con el
editor instalado—, configuración y `build-install/`; no toca `build/`):

```zsh
./uninstall.sh
./uninstall.sh -y         # sin confirmación; no toca las dependencias
./uninstall.sh -y --deps  # sin confirmación; desinstala también las dependencias
```

### Hooks de pre-commit

```zsh
pipx install pre-commit   # o: pip install --user pre-commit
pre-commit install
```

## Ejecución del servidor y cliente

Compilar desde la raíz del proyecto:

```zsh
cmake -B build
cmake --build build
```

Levantar el servidor indicando el puerto (se cierra escribiendo `q`):

```zsh
./build/server/server <puerto> [dir_de_mapas] [dir_de_saves] [config.toml] [datos.toml]
# ej: ./build/server/server 8080 assets/maps saves assets/config/default_config.toml assets/config/game_data.toml
```

Si se omite el directorio de mapas se usa `<STARDEW_ASSETS_DIR>/maps`, y si se
omite el archivo de config se usa `<STARDEW_CONFIG_DIR>/default_config.toml`
(en desarrollo, `assets/maps` y `assets/config` del repositorio). El server valida todos los `.toml` al arrancar y no
levanta si el directorio esta mal o falta el mapa por defecto. Si se omite el
directorio de saves se usa `saves` (relativo al cwd); pasar `""` desactiva la
persistencia.

En el archivo de configuración se ajustan la velocidad del dia, la vida, energia,
velocidad y daño del jugador, los enemigos, las trampas, los precios y el
maximo de jugadores por partida. Las claves que falten toman su valor por
defecto; una clave desconocida o un valor fuera de rango hacen que el server no
arranque e indique el archivo y la clave. El archivo se lee solo al arrancar:
para que un cambio tome efecto hay que reiniciar el server.

Si se omiten los datos del juego se usa `<STARDEW_CONFIG_DIR>/game_data.toml`.
Ahi se define como se comporta cada tipo, sin precios:

- `[minerals]`: golpes para romper la roca, sala desde la que aparece,
  probabilidad de romperse o de alertar orcos y peso de aparicion.
- `[crops]`: riegos por dia, dias hasta la cosecha, dias de rebrote y si
  tolera que le falte un riego.
- `[animals]`: cada cuantos dias produce y cuantos entran en la granja.
- `[starting_inventory]`: semillas de cada cultivo para un jugador nuevo.
- `[robin]`: lista ordenada de lo que vende Robin (muestra 7 por dia).

Sigue las mismas reglas que la configuracion: todo es opcional, un valor
invalido impide arrancar y se lee solo al iniciar el server. Los nombres de
cada tipo y lo que produce no se configuran, porque los usa el cliente.

### Lobby multipartida

Al conectar, el cliente queda en el lobby (todavia no recibe snapshots) hasta
mandar uno de estos comandos:

- `CREATE_GAME{player_name, game_name, map_name}`: crea una partida NUEVA con
  ese codigo (`game_name`, unico). Vacio, solo espacios o demasiado largo
  responde `INVALID_NAME`; si ya hay una partida activa o un save con ese
  codigo responde `GAME_ALREADY_EXISTS`. El mapa pedido se elige con
  `map_name` (vacio = mapa por defecto; inexistente responde `GAME_NOT_FOUND`).
  El creador queda adentro.
- `JOIN_GAME{player_name, game_code}`: une a la partida existente con ese
  codigo (inexistente responde `GAME_NOT_FOUND`; llena responde `GAME_FULL`;
  nombre vacio/malformado responde `INVALID_NAME`; nombre ya usado en la
  partida responde `PLAYER_NAME_TAKEN`; token/identidad ajena responde
  `NOT_AUTHORIZED`).

La `JoinResponse` confirma el `game_code` y el `assigned_player_id`; recien
a partir de `SUCCESS` el servidor manda `WORLD_SNAPSHOT`. Cada partida tiene
su propio mundo, su tick (16 ms) y sus jugadores; una partida vacia se
mantiene hasta apagar el server (el codigo sigue siendo valido para retomar).

### Persistencia y reanudacion

Las partidas se guardan en el directorio de saves (por defecto `saves/`,
relativo al cwd) como `<hex del nombre>.toml`, por ejemplo `mi-granja` se
guarda como `6d692d6772616e6a61.toml`. El contenido TOML conserva nombre,
mapa, apariencia, inventario, oro y granja de cada jugador.

- El directorio se crea solo si falta, incluso si fue borrado con el server
  corriendo.
- La escritura es atomica (archivo temporal + rename): no quedan `.toml` a
  medio escribir.
- Los saves con nombre interno inconsistente y el archivo `.toml` sin nombre
  se ignoran al listar, pero no se borran automaticamente.
- El guardado es automático al cerrar el día: el reloj se detiene y todos los
  jugadores conectados deben enviar `END_DAY_OK`. Recién entonces se aplica el
  nuevo día y se escribe el save. Uniones, desconexiones y habilitar multiplayer
  no escriben saves: si el server se apaga antes del cierre de día, se pierde
  lo ocurrido desde el último guardado.
- Si no queda ningún jugador conectado, la partida se congela: el reloj no
  avanza hasta que alguien se una de nuevo.
- Apagar con `q` + Enter detiene las partidas sin guardar el día en curso.
  `Ctrl+C` puede terminar el proceso sin guardar.
- `saves/` no se versiona (esta en `.gitignore`).

En otra terminal, levantar el cliente. El host y el puerto del servidor (por
ejemplo `localhost` y `8080`) se ingresan en la ventana de conexión:

```zsh
./build/client/client
```

El editor de mapas se levanta con:

```zsh
./build/stardew_editor
```

Por defecto, esto levanta el cliente asociándolo automáticamente a tu usuario de Linux (obtenido de la variable `$USER`). El servidor utiliza este usuario para identificar tu cuenta y listar tus partidas.

Para ejecutar múltiples clientes concurrentes en la misma máquina (por ejemplo, para probar multijugador) sin que colisionen por tener la misma cuenta conectada, se puede especificar un usuario distinto definiendo `USER` al iniciar:

```zsh
USER=jugador2 ./build/client/client
```

## Testing

Para compilar y ejecutar la suite de pruebas unitarias del proyecto desarrolladas con GoogleTest, se utilizan las herramientas estándar de CMake y CTest.

### Compilacion de tests

Para configurar el entorno de construcción habilitando los tests y compilar todos los archivos de prueba registrados:

```zsh
cmake -B build   # BUILD_TESTS está activado por defecto (-DBUILD_TESTS=OFF para omitirlos)
cmake --build build
```

### Ejecución

Las pruebas cubren el protocolo de comunicación y están en `tests/protocol_test.cpp`.
Los archivos de prueba se registran en `tests/CMakeLists.txt`:

```cmake
add_executable(run_tests
    protocol_test.cpp
)
```

Para ejecutarlas:

```zsh
./build/tests/run_tests
# o bien
ctest --test-dir build
```



## Referencias

* **Thread y Queue<T>**: Las clases `Thread` y `Queue<T>` provienen del repositorio de multithreading de la cátedra (*Taller de Programación I - FIUBA*), desarrollado por Martín Di Paola.
  * **Repositorio original**: [https://github.com/eldipa/hands-on-threads](https://github.com/eldipa/hands-on-threads)
  * **Licencia**: GPL v2
* **Socket, Resolver, ResolverError y LibError**: La implementación de las clases `Socket` y `Resolver` utilizadas en este proyecto provienen del repositorio oficial de la cátedra (*Taller de Programación I - FIUBA*), desarrollado por Martín Di Paola.
  * **Repositorio original**: [https://github.com/eldipa/sockets-en-cpp](https://github.com/eldipa/sockets-en-cpp)
  * **Licencia**: GPL v2.0

* **libSDL2pp**: Wrapper de C++ sobre SDL2 utilizado en el cliente para el manejo de ventana, renderizado, texturas, texto y audio, desarrollado por Dmitry Marakasov.
  * **Repositorio original**: [https://github.com/libSDL2pp/libSDL2pp](https://github.com/libSDL2pp/libSDL2pp)
  * **Licencia**: zlib

* **toml++**: Biblioteca utilizada para leer y escribir los archivos de configuración, datos del juego, mapas y partidas guardadas, desarrollada por Mark Gillard.
  * **Repositorio original**: [https://github.com/marzer/tomlplusplus](https://github.com/marzer/tomlplusplus)
  * **Licencia**: MIT

* **GoogleTest**: Framework de pruebas unitarias de Google.
  * **Repositorio original**: [https://github.com/google/googletest](https://github.com/google/googletest)
  * **Licencia**: BSD-3-Clause
