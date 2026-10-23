include(FetchContent)

# toml++: parser TOML header-only. Se usa para los archivos de mapa (y mas
# adelante para la configuracion del juego, que el enunciado exige en TOML).
FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(tomlplusplus)
