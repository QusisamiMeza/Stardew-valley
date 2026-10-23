# Stardew-valley

## Instalación

Dependencias del sistema (Ubuntu/Debian):

```zsh
bash install.sh
```

Hooks de pre-commit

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
./build/server/server <puerto> [dir_de_mapas]   # ej: ./build/server/server 8080
```

Si se omite el directorio de mapas se usa `assets/maps` (relativo a donde se
ejecute el servidor). El server valida todos los `.toml` al arrancar y no
levanta si el directorio esta mal o falta el mapa por defecto.

### Handshake y lobby multipartida

Al conectar, el cliente queda en el lobby (todavia no recibe snapshots) hasta
mandar uno de estos comandos:

- `CREATE_GAME{player_name, game_name, map_name}`: crea una partida NUEVA con
  ese codigo (`game_name`, unico; vacio o repetido responde `INVALID_NAME`) y
  el mapa pedido (`map_name` vacio = mapa por defecto; inexistente responde
  `GAME_NOT_FOUND`). El creador queda adentro.
- `JOIN_GAME{player_name, game_code}`: une a la partida existente con ese
  codigo (inexistente responde `GAME_NOT_FOUND`; nombre vacio/repetido o
  llena responde `INVALID_NAME`/`GAME_FULL`).

La `JoinResponse` confirma el `game_code` y el `assigned_player_id`; recien
a partir de `SUCCESS` el servidor manda `WORLD_SNAPSHOT`. Cada partida tiene
su propio mundo, su tick (16 ms) y sus jugadores; una partida vacia se
mantiene hasta apagar el server (el codigo sigue siendo valido para retomar).

En otra terminal, levantar el cliente con la IP/host y el puerto del servidor:

```zsh
./build/client/client <ip> <puerto> # ej: ./build/client/client localhost 8080
```

## Testing

Para compilar y ejecutar la suite de pruebas unitarias del proyecto desarrolladas con GoogleTest, se utilizan las herramientas estándar de CMake y CTest.

### Compilacion de tests

Para configurar el entorno de construcción habilitando los tests y compilar todos los archivos de prueba registrados:

```zsh
cmake -B build -DBUILD_TESTS=ON # Se puede omitir -DBUILD_TESTS=ON si en el CMakeLists.txt esta puesto
cmake --build build
```

### Ejecución 

Los archivos que serán testeados se encuentran en `Stardew-Valley/tests/CMakeLists.txt` en la seccion:

```zsh
add_executable(run_tests
    protocol_test.cpp 
    ${COMMON_SOURCES}
)
```
> Todos los .cpp colocados ahi se ejecutaran a la vez en los tests, ir sacando y agregando para testear de a uno

Luego, para testear:

```zsh
cmake -B build -DBUILD_TESTS=ON
cmake --build build
./build/tests/run_tests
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