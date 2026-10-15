## Stardew Valley - Taller de Programación - Cátedra Veiga

El trabajo final de la materia Taller de Programación, cátedra Veiga, para el 2do cuatrimestre del 2026 será una versión reducida de Stardew Valley.

## Índice

- [Stardew Valley - Taller de Programación - Cátedra Veiga](#page-0)

- [Índice](#page-0)

- [Introducción - Stardew Valley, el juego original](#page-0)

- [Juego multijugador](#page-0)

- [Iniciando una partida](#page-0)

- [Iniciar una partida](#page-0)

- [Partida multiplayer](#page-0)

- [Unirse a una partida](#page-0)

- [Retomar una partida](#page-0)

- [Un día en el juego](#page-0)

- [Objetos iniciales](#page-0)

- [Inventario y Cofres](#page-0)

- [Cuevas y Mazmorras](#page-0)

- [Minería](#page-0)

- [Carbón](#page-0)

- [Lapislázuli](#page-0)

- [Plata](#page-0)

- [Oro](#page-0)

- [Enemigos](#page-0)

- [Esqueletos](#page-0)

- [Orcos](#page-0)

- [Vampiros](#page-0)

- [Skulls/Calaveras](#page-0)

- [Trampas](#page-0)

- [Oro](#page-0)

- [Niveles](#page-0)

- [Granja](#page-0)

- [Cultivos](#page-0)

- [Cuidados y calidad](#page-0)

- [Frutilla](#page-0)

- [Cebolla de verdeo](#page-0)

- [Papa](#page-0)

- [Calabaza](#page-0)

- [Animales](#page-0)

- [Vacas](#page-0)

- [Gallinas](#page-0)

- [Decoración](#page-0)


## [Pueblo](#page-0)

- [Mercado](#page-0)

- [Marnie](#page-0)

- [Clint](#page-0)

- [Pierre](#page-0)

- [Robin](#page-0)

- [Centro comunitario](#page-0)

- [Set de cultivos](#page-0)

- [Set de metales](#page-0)

- [Set de productos animales](#page-0)

- [Set de pelea](#page-0)

- [Set de dinero](#page-0)

- [Centro comunitario y multijugador](#page-0)

- [Persistencia](#page-0)

- [Chat](#page-0)

- [Comunicación con Comerciantes](#page-0)

- [Mensajes entre jugadores](#page-0)

- [Dar regalos](#page-0)

- [Mapa](#page-0)

- [Música y sonidos](#page-0)

- [Configuración](#page-0)

- [Archivos .toml](#page-0)

- [in-game](#page-0)

- Botón de salida in-game [URL 🔗](#page-0)

- [Editor](#page-0)

- [Cheats](#page-0)

- [Entregables](#page-0)

- [Algunas consideraciones](#page-0)

- [Assets](#page-0)

- [Detalles técnicos pedidos](#page-0)

- [Restricciones técnicas](#page-0)

- [Uso de IA](#page-0)


## Introducción - Stardew Valley, el juego original

Stardew Valley es un juego de simulación de granja publicado en el 2016 y que desde entonces se ha convertido en uno de los juegos más trascendentales del género.

En este trabajo final de la materia Taller de Programación, cátedra Veiga, implementaremos una versión reducida de dicho juego.

Los pilares a implementar son los siguientes:

- Granjas: el jugador podrá plantar sus cosechas y tener animales.

- Mazmorras y cavernas: el jugador podrá acceder a cavernas, donde habrá minerales preciosos que podrá picar, y monstruos que podrá derrotar.

- Pueblo y Centro Comunitario: el jugador podrá interactuar con mercaderes y completar los sets del centro comunitario.

El juego terminará cuando se completen todos los sets del centro comunitario.

## Juego multijugador

El juego podrá jugarse de manera single o multiplayer, de manera cooperativa. El juego single player es igual al multiplayer, pero con la única particularidad de que hay un solo jugador dueño de la granja. Para jugar con amigos, cada partida contará con un id único de invitación, que se le enviará a los demás jugadores que desean participar. Éstos ingresarán ese código para unirse a la partida.

Al unirse un nuevo jugador a la partida, se spawneará en la granja con una cama propia, su propio inventario y su propio set de herramientas, de los cuales ya hablaremos más adelante. También se separarán las monedas de oro de cada personaje, es decir, no hay billetera común; cada jugador tiene su billetera.


## Iniciando una partida

En la pantalla principal, el jugador podrá elegir entre empezar una partida nueva o retomar una ya creada.

## Iniciar una partida

Al iniciar una partida, se llevará al jugador a través de pantallas de customización del personaje, así como la elección de su mundo. Se le deberá mostrar las opciones de mundos disponibles, y se le deberá dejar nombrar su partida, así como su personaje.

## Partida multiplayer

Una vez arrancada una partida, es posible convertirla en multiplayer. Para eso, se debe ir a la configuración, y elegir la opción Código Multiplayer.

Una vez seleccionada la opción, se genera el código que se le pasará a los demás jugadores, que ellos ingresarán en su menú principal. Este código es único a esta partida.

## Unirse a una partida

Para que el jugador pueda unirse a una partida multiplayer, deberá ingresar el código compartido por el jugador creador de la partida. Esta acción lo llevará a la misma pantalla inicial de customización del personaje, pero sin poder customizar la granja. Una vez aceptados los cambios, será spawneado en la granja con todos los objetos iniciales, descrita en la sección Objetos iniciales.

## Retomar una partida

Para retomar una partida, en la pantalla principal debe haber un botón que muestre las partidas actuales. Se debe mostrar:

- El nombre de la partida

- El nombre del personaje

- La imagen del personaje

- Si la partida es o no multiplayer

Al cliquear en la opción deseada, se debe cargar esa partida. Un jugador puede acceder a cualquier partida, ya sea que la haya creado él o que lo hayan invitado. No es requisito que el creador de la partida esté conectado para que el jugador pueda acceder a la misma.


## Un día en el juego

Cada día de juego dura 20 horas, de 6 am a 2 am. En tiempo real, son 14 minutos.

El jugador despierta en su cama con su vida y energía a tope. Al despertar, el jugador tiene varias opciones para decidir qué hacer con su día:

- Atender a sus cultivos y animales

- Ir al mercado a comprar y vender productos

- Ir a las cavernas/mazmorras

Para llevar a cabo sus objetivos, el jugador cuenta con varias herramientas:

- Pico: que utiliza para picar minerales

- Regadera: que usa para regar sus cultivos

- Pala: que sirve para tratar la tierra antes de cultivar

- Espada: que utiliza para defenderse en la mazmorra

Cada acción que el jugador haga, ya sea hablar con un comerciante, atacar y defenderse de enemigos o cuidar a sus plantas y animales, lo cansarán, bajando de a poco su nivel de energía. Al llegar al 10%, el jugador caminará a la mitad de velocidad, y si se llega al 0% de energía, el jugador caerá inconsciente donde esté, y su día terminará automáticamente.

Cuando el jugador pelee contra enemigos, cada golpe que reciba disminuirá su nivel de vida. Al llegar al 20% de vida, el jugador será la mitad de efectivo que antes, y si llega al 0% de vida, el jugador caerá inconsciente donde esté y su día terminará automáticamente.

Al llegar la noche, el jugador debe encontrarse en su cama para al día siguiente volver a regenerar toda su vida y energía. En caso contrario, si cayó inconsciente por falta de energía o vida, o no llegó a tiempo a estar en su cama a las 2 am, éste despertará en su cama al día siguiente con la mitad de la vida y energía.

Para que el día termine, todos los jugadores conectados en la partida deben dar el Ok antes de comenzar el siguiente día. El día termina cuando el reloj llegue automáticamente a las 2 am o si todos los jugadores cayeron inconscientes antes de las 2 am.

## Objetos iniciales

Al iniciar una partida, el jugador es spawneado en su granja con los siguientes objetos:

- sus herramientas: pico, regadera, pala y espada

- una cantidad inicial de monedas de oro entre 0 y 100, elegido de manera aleatoria

- su cama

Todos los demás objetos serán conseguidos a lo largo del juego. Estos objetos no pueden ser vendidos ni eliminados del juego.

## Inventario y Cofres


Para llevar todas sus herramientas, y todo objeto que consiga en el mapa, el jugador contará con un inventario. El límite de tamaño es de 9 objetos distintos (los del mismo tipo y calidad se apilan hasta 50 unidades). Todo jugador se spawnea con su propio inventario.

A su vez, también se le ofrece al jugador guardar los objetos que no quiere llevar en su inventario en cofres. Éstos son objetos que están colocados en un lugar seguro en el mundo (la granja del jugador) y que mantienen su propio inventario. El límite de tamaño es de 30 objetos distintos (los del mismo tipo y calidad se apilan hasta 50 unidades). Los cofres se pueden adquirir en el mercado, Robin los ofrece en su catálogo.


## Cuevas y Mazmorras

## Minería

En la caverna se pueden encontrar piedras con diferentes minerales incrustados. Para conseguir el material, se debe minar/picar la piedra.

Los materiales disponibles son:

- Carbón

- Lapislázuli

- Plata

- Oro

A continuación, se detalla cada uno.

## Carbón

- Frecuencia de aparición: alta, material muy común

- Tiempo hasta conseguir el material: poco

- Precio de venta: 10 monedas de oro

## Lapislázuli

- Frecuencia de aparición: media, material medianamente común

- Tiempo hasta conseguir el material: medio

- Hay un 15% de probabilidad de que al picar el material, éste se rompa y no se pueda obtener el producto

- Precio de venta: 40 monedas de oro

## Plata

- Frecuencia de aparición: baja, material poco común

- Tiempo hasta conseguir el material: alto

- Hay un 10% de probabilidad de que al obtener este material, se avecine una manada de orcos

- Precio de venta: 50 monedas de oro

## Oro

- Frecuencia de aparición: muy baja, material extremadamente raro

- Tiempo hasta conseguir el material: muy alto

- Este material sólo aparece a partir de la 5ta sala de la caverna

- Precio de venta: 80 monedas de oro

## Enemigos

En la caverna, también está la posibilidad de encontrarse con enemigos. Éstos varían en su forma de ataque, la dificultad para derrotarlas, y cualidades especiales.


## Esqueletos

- Combate: cuerpo a cuerpo

- Dificultad: baja

- Spawnean: solos

- Particularidad: al morir, reviven pasado un tiempo

## Orcos

- Combate: cuerpo a cuerpo

- Dificultad: media

- Spawnean: en grupos de 3 a 6

- Particularidad: al morir hay un 20% de probabilidad de que droppen plata

## Vampiros

- Combate: cuerpo a cuerpo

- Dificultad: alta

- Spawnean: en pareja, una vampira y un vampiro

- La vampira es más rápida, y el vampiro es golpea más fuerte.

- Al morir uno de los dos, el otro entra en frenesí y duplica su habilidad especial (la vampira es más rápida aún y el vampiro es más fuerte aún)

- Particularidad: al morir, si un jugador muere o resulta gravemente herido cerca, cae sangre en la zona y reviven luego de unos segundos

## Skulls/Calaveras

- Combate: a distancia, lanzan llamas

- Dificultad: no pueden ser asesinados, el jugador debe huir

- Tipos de llama:

- Azules: básicas

- Verdes: hacen el doble de daño que las azules, pero son la mitad de rápidas

- Spawnean: solos, y sólo hay uno por cuarto

## Trampas

- Pinches en el suelo: se activan por tiempo

- Lanzallamas en las paredes: se activan por tiempo

## Oro

- Todos los enemigos pueden droppear oro al morir

- También es posible encontrar oro en cofres abandonados en la mazmorra

## Niveles

Toda mazmorra tendrá 10 niveles. Al ingresar a la mazmorra, siempre se ingresa al nivel 1 de la mazmorra. Cada nivel tendrá una puerta o escalera que lleve al siguiente nivel, y una puerta que lleve a la salida de la mazmorra.


La mazmorra y sus niveles son un set, y se eligen a la hora de crear el juego. Para una misma partida, la geografía de los niveles de la mazmorra no cambia, pero los puntos de spawn sí pueden variar entre vez y vez que se ingresa. Esto permite que los mismos cuartos tengan diferentes enemigos en diferentes momentos, y que siga siendo interesante derrotar a los enemigos, incluso cuando ya se completó la mazmorra con anterioridad.


## Granja

La granja es la zona del mapa donde estará la casa del jugador, donde se cultivarán sus plantas y donde vivirán los animales. Es el único sitio donde:

- el jugador puede dormir (en su cama), tratar el suelo y plantar sus cultivos, y decorar

- los animales pueden vivir

## Cultivos

Hay cuatro tipos de cultivos disponibles:

- Frutilla

- Cebolla de verdeo

- Papa

- Calabaza

Cada una tiene sus particularidades, que será detallado próximamente.

## Cuidados y calidad

Para plantar un nuevo cultivo, primero se debe tratar la tierra. Para eso, se debe cavar el suelo. Suelo no tratado no puede ser cultivado.

Los cuatro cultivos disponibles deben ser regados cuando así lo necesiten, que le deberá ser notificado al usuario. Se incluyen íconos en el set de assets para hacerle saber al usuario.

La calidad del producto final depende de:

- qué tan rápido fue regada la planta cuando lo necesitaba

- qué tan rápido fue cultivada la planta una vez que estaba lista

- un multiplicador de "suerte"

Cada producto tiene 5 estados de calidad disponibles, con sus multiplicadores de precio:

- base -- sin particularidad visual -- 1

- bueno -- símbolo plateado -- 1,25

- excelente -- símbolo dorado -- 2

- increíble -- símbolo violeta -- 4

- perfecta -- contorno blanco -- 8

## Frutilla

- Cada cuánto debe ser regada: 2 veces por día

- Cuánto tarda en estar lista para ser cosechada: 4 días (luego rinde una cosecha extra cada 2 días sin volverse a plantar)

- Precio base: 25 monedas de oro * multiplicador de calidad

## Cebolla de verdeo


- Cada cuánto debe ser regada: 3 vez por día

- Cuánto tarda en estar lista para ser cosechada: 2 días

- Precio base: 12 monedas de oro * multiplicador de calidad

## Papa

- Cada cuánto debe ser regada: 2 vez por día, tolera saltear algún riego

- Cuánto tarda en estar lista para ser cosechada: 3 días

- Precio base: 18 monedas de oro * multiplicador de calidad

## Calabaza

- Cada cuánto debe ser regada: 1 vez por día

- Cuánto tarda en estar lista para ser cosechada: 7 días

- Precio base: 50 monedas de oro * multiplicador de calidad

## Animales

Hay dos animales disponibles para la granja:

- Vacas

- Gallinas

Éstos pueden ser comprados y vendidos en el mercado.

## Vacas

- Viven en la granja

- Cuando estén listas para ser ordeñadas, se le debe notificar al usuario. Se obtendrá leche como producto final

- Frecuencia de producción: cada dos días

- Precio base del animal: 80 monedas de oro

- Precio de venta de producto: 30 monedas de oro

- Cantidad tope de vacas por granja: 5

## Gallinas

- Viven en la granja

- Todos los días pondrán huevos, sin interacción del usuario necesaria

- Precio base del animal: 20 monedas de oro

- Precio de venta de producto: 3 monedas de oro

- Cantidad tope de gallinas por granja: 10

## Decoración

El jugador tendrá la posibilidad de decorar su granja y cabaña como lo desee. Para eso, podrá comprar muebles y demás objetos decorativos a la comerciante Robin, en el pueblo.

Los objetos comprados deben aparecer en el inventario, y se deben poder colocar en la granja desde el mismo juego.


Recordar que en términos de muebles, el jugador sólo comienza con la cama. Cualquier otro objeto es

considerado decoración y se adquirirá in-game.


## Pueblo

El centro del pueblo incluye el mercado y el centro comunitario.

## Mercado

Aquí, se encontrarán NPCs neutros que venderán y comprarán productos de los jugadores. Los NPCs disponibles son:

- Marnie, la ganadera

- Clint, el herrero

- Pierre, el comerciante

- Robin, la carpintera

## Marnie

Marnie, amante de los animales y la tía de corazón de todo el pueblo, es el NPC que compra y vende animales de granja.

## Clint

Él es herrero, su padre era herrero, su abuelo era herroro, y a que no adivinás qué era su tátara abuelo...

Clint, el herrero, compra todos los minerales que consigas en la caverna/mazmorra.

## Pierre

Dueño de Pierre's General Store, Pierre tiene los mejores (y únicos) precios de semillas. También compra los productos producidos en la granja (cultivos y productos animales).

## Robin

Amigable y talentosa, Robin crea en su taller productos de decoración, incluyendo cofres, que los vende al jugador para su granja y casa. Su catálogo cambia cada día, alternando de a 7 productos por día.

## Centro comunitario

Llenar el centro comunitario es el objetivo del juego. Éste consta de varias habitaciones que pide diferentes requisitos.

Una vez completado el centro comunitario, el juego debe mostrar una pantalla especial felicitando al jugador por haber terminado el juego.

## Set de cultivos

Para completar el set de cultivos, se debe ofrecer:

- 3 frutillas increíble o perfecta

- 3 cebollas de verdeo increíble o perfecta


- 3 papas increíble o perfecta

- 3 cabalazas increíble o perfecta

Conseguirlo le regala al jugador 5 semillas de cada producto.

## Set de metales

Para completar el set de metales, se debe ofrecer:

- 10 orbes de carbón

- 7 orbes de lapislázuli

- 5 orbes de plata

- 3 orbes de oro

Conseguirlo le regala al jugador 500 monedas de oro.

## Set de productos animales

Para completar el set de productos animales, se debe ofrecer:

- 5 tarros de leche

- 10 huevos

Conseguirlo le regala al jugador una vaca y dos gallinas, o el precio de compra correspondiente a cada animal si ya alcanzó su tope en la granja.

## Set de pelea

Para completar el set de pelea, el jugador debe haber vencido a:

- 3 esqueletos, cada uno de diferente habitación consecutiva

- 2 vampiros de la misma pareja

- 4 orcos del mismo grupo

- sobrevivir a 1 calavera sin haber recibido daño de ningún enemigo en esa sala

Conseguirlo le mejora la vida y la energía al personaje en un 25%.

## Set de dinero

Para completar el set de dinero, el jugador debe donar 10.000 monedas de oro.

Conseguirlo hace que al día siguiente todos los productos del mercado estén a un 50% de descuento, y que todos los productos que el jugador quiera vender se vendan al doble de precio.

## Centro comunitario y multijugador

En caso de que se esté jugando con amigos, una vez que uno completa el set, se considera completado para todos, y todos obtienen el premio. A su vez, cada item dentro del set se considera como donado/completado si al menos uno de los integrantes cumple la condición.

Por ejemplo, si el jugador A venció a 3 esqueletos y a 2 vampiros de la misma pareja, el jugador B a 4 orcos del mismo grupo, y el jugador C cumple la última condición, no importa si es al mismo tiempo, en la


misma caverna o en el mismo día, se considera que se cumplen las condiciones para tener el set de pelea completado.


## Persistencia

Para que el jugador pueda retomar su partida en el futuro, se pide que se implemente persistencia en múltiples archivos. El juego no ofrecerá la opción de guardar la partida en cualquier momento, sino que seguirá el diseño del juego original y guardará la partida automáticamente al terminar el día. Cuando el jugador cliquee la opción Ok, el juego automáticamente guardará la partida.

Se recomienda tener un archivo por partida, y que éste sea reescrito por completo en cada guardado.

## Chat

Para que el jugador pueda comunicarse con los NPCs y con otros jugadores se debe implementar un chat in-game que permite:

- Comunicarse con los comerciantes

- Mandar mensaje a todos los jugadores de la partida (broadcast)

- Mandar mensaje a un jugador especial de la partida

## Comunicación con Comerciantes

Para comprar y vender en el mercado, el jugador debe acercarse al comerciante y arrancar la interacción. Para eso, debe cliquear en el comerciante, que lo saludará y le dirá qué comandos reconoce. Acto seguido, se debe enviar por chat un comando, que empieza con la barra / seguido de la palabra clave del comando. Algunos comandos esperados serían:

- /consultar_catalogo

- /comprar vacas 2

- /vender orbe_oro 5

Si el comerciante ofrece ese producto o está dispuesto a comprarlo (ver la sección Mercado para más información), al recibir este comando, automáticamente efectuará la compra/venta y le comunicará al usuario del éxito de la transacción.

Si el comerciante no ofrece ese producto o no está dispuesto a comprarlo, rechazará el pedido dándole un mensaje explicativo al usuario.

## Mensajes entre jugadores

El jugador puede enviar dos tipos de mensaje a otros jugadores:

- públicos, de tipo broadcast, que le llegan a todos los jugadores conectados

- privados, a un solo usuario, que le llega sólo si ese jugador está conectado

Para enviar un mensaje público sólo se debe escribir el texto y apretar Enter. Un ejemplo de mensaje público se vería así:

Pandamos: Hola, gente!


En este caso, el usuario Pandamos envió el mensaje general "Hola, gente!" y los dos jugadores conectados, dipa y MateCapo, lo verán.

Para enviar un mensaje privado, se debe arrobar al usuario y luego enviarle el mensaje. Un ejemplo de mensaje privado se vería así:

Pandamos: @dipa vamos a las mazmorras?

En este caso, el usuario Pandamos envió el mensaje "vamos a las mazmorras?" solamente al jugador "dipa". El jugador MateCapo no vería el mensaje de ninguna forma, y el jugador dipa sólo lo vería si estuviese él conectado también.

## Dar regalos

Un jugador debe poder hacerle un regalo a otro. Cualquier objeto que esté en el inventario, salvo las herramientas de trabajo y la cama, puede ser regalado.

Para dar un regalo, el jugador que regala debe tener seleccionado el objeto en el inventario, acercarse al otro usuario y cliquearlo. El receptor del regalo puede elegir si aceptarlo o rechazarlo. Si lo acepta, se transferirá el objeto de un inventario a otro.

## Mapa

Se debe ofrecer al usuario la posibilidad de ver el mapa general del juego. Se debe ver dónde está el jugador actual y todos los demás jugadores en tiempo real.

Los puntos de interés, como la granja, el mercado, el centro comunitario y la entrada a la mazmorra, se deben ver claramente.


## Música y sonidos

Se espera que el juego cuente con música de fondo apropiada al estilo de juego, y efectos de sonido que acompañen las acciones. Se deja en libertad del alumno qué tracks utilizar, y en qué momentos.

Como recomendación, sería buena idea tener música de fondo especial para el pueblo, la granja y la mazmorra, y tener efectos de sonido para cada acción del jugador (regar, atacar, moverse, cuidar animales, etc.)

## Configuración

El juego deberá poder ser configurable por el jugador, tanto en el propio juego como a través de archivos .toml,

## Archivos .toml

Se debe tener un archivo .toml que parametrice valores numéricos del juego. Entre ellos, se debe incluir:

- Qué tan rápido pasa un día: lento, medio, rápido

- Precios de compra y venta de todos los productos del juego

- Vida y energía inicial del jugador

- Cantidad máxima de jugadores por partida

- Vida de todos los tipos de enemigo

- Cuánto daño hace el arma del jugador

- Cuánto daño hace cada enemigo

No es necesario implementar un parser toml, investigar librerías ya existentes.

## in-game

El juego debe ofrecer una pantalla de settings dentro del mismo juego, y los cambios se deben tomar en tiempo de ejecución.

Los cambios mínimos a agregar deben ser:

- Control de volumen de sonido

- Control de volumen de música

- Opción para convertir al juego en multiplayer, con botón Código Multiplayer

## Botón de salida in-game

Dentro del propio juego se debe ofrecer un botón para salir del juego, y éste debe cerrar del lado del cliente de manera elegante. Cuidado, sólo porque se cierre el cliente no quiere decir que se debe cerrar el servidor también.


Por lo tanto, la manera elegante de cerrar cada programa es:

- Cliente: con el botón

- Servidor: ingresando q por terminal

Si el cliente se cierra, el servidor debe seguir ejecutándose. Pero si el servidor se cierra, todos los clientes deben automáticamente cerrarse también.


## Editor

Para los grupos de cuatro integrantes, se pide además que se implemente un editor. Éste es un programa separado del cliente-servidor ya descritos. No es necesario ejecutar el cliente o el servidor para ejecutar el editor, son programas ajenos.

El editor permitirá crear nuevos mapas que el jugador creador de partida podrá seleccionar en el juego. Un mapa consta de:

- La granja, incluyendo la posición de la cabaña

- La caverna/mazmorra con todos sus niveles

- El pueblo, con el mercado, los comerciantes y el centro comunitario

El usuario debe poder crear su propio mundo, nombrarlo, y crear luego una nueva partida con ese mapa recién definido.

El editor debe verificar que el mapa creado sea válido. No puede faltar alguno de los componentes esenciales, como la caverna o los NPCs.

También se debe permitir editar mapas ya creados en el editor.

## Cheats

Se pide implementar cheats para que el jugador y los propios desarrolladores puedan probar funcionalidad con más facilidad.

Todo cheat es bienvenido, pero los que recomendamos fuertemente son los siguientes:

- Vida X cantidad (permite probar las condiciones de 10% y 0%, así como niveles muy altos de vida)

- Energía X cantidad (permite probar las condiciones de 10% y 0%, así como niveles muy altos de energía)

- Agregar o quitar oro

- Completar bundle del centro comunitario específico

- Completar todos los bundles del centro comunitario

- Pasar de nivel en la mazmorra automáticamente

- Cuidar de todos los cultivos automáticamente

- Cuidar de todos los animales automáticamente


## Entregables

En conjunto con el proyecto funcionando y cumpliendo el presente enunciado, se deben completar los siguientes entregables:

- Documentación (véase los detalles en la página web oficial de la materia):

- Manual del usuario

- Documentación técnica

- Manual de proyecto

- Instalador (sea un makefile, cmake o un script the shell) que debe:

- Descargar las dependencias del proyecto e instalarlas (por ejemplo SDL)

- Compilar el proyecto

- Correr los test unitarios

- Copiar/mover binarios a ~/.local/bin, los assets (como imágenes, audios) a ~/.local/share/NAME/ y los archivos de configuración a ~/.config/NAME/, donde NAME es el nombre del TP que el grupo decida darle. Nota: dentro de ~/.local/share/NAME/ o de ~/.config/NAME/ pueden haber tantas subcarpetas como lo necesiten/deseen.

- Repositorio en Github con el código, el instalador, documentación y todo el material necesario para la compilación y ejecución.

- Un video promocional de cómo se juega mostrando todos los features implementados (incluyendo al editor). Debe ser orientado a la audiencia potencialmente compradora del juego, es decir, vendan su juego.

## Algunas consideraciones

## Assets

Los assets presentados con este tp son una combinación de assets propios de Stardew Valley y de otros bundles. No tienen que usar todo objeto incluído, y siéntanse libres de buscar más assets y agregarlos a su propio juego. La apariencia del juego es parte de la presentación, y todo detalle visual ayudará a que su juego y proyecto sean mejor recibidos.

## Detalles técnicos pedidos

El diseño de la arquitectura y la toma de decisiones en cuestiones técnicas, así como la iniciativa de los alumnos en consultar con su corrector y llevar adelante el proyecto es parte de lo que se evalúa. Este trabajo está pensado para que tengan libertad en las clases, entidades y protocolo a implementar. Es su trabajo tomar todo lo aprendido en la materia y en la carrera hasta ahora y aplicarlo en el proyecto.

Con eso dicho, sí imponemos algunas condiciones técnicas, que son esenciales en la materia:

- 1. Arquitectura cliente-servidor: el juego debe estar planteado en una arquitectura cliente-servidor, donde el servidor tiene un gameloop y controla el universo, incluyendo todas las entidaes, el paso


del tiempo, y la persistencia. El cliente debe ser dummy, donde lo único que hace es enviarle al servidor la acción que quiere tomar el usuario, y renderizar por pantalla lo que el servidor le envía como la verdad absoluta. El cliente no tendrá lógica de negocios ni tomará decisiones, eso es trabajo únicamente del servidor. Esto aplica para partidas single y multiplayer por igual.

- 2. Protocolo custom: se pide que los alumnos implementen su propio protocolo como en trabajos anteriores. Está prohibido el uso de HTTP u otros protocolos estándar.

- 3. Prestarle atención a la experiencia de usuario.: el aspecto visual del proyecto, qué tan agradable y sencillo de usar es, es extremadamente importante en cualquier proyecto, y éste no es la excepción. El juego debe ser intuitivo, el usuario siempre tiene que saber qué puede hacer, y el aspecto visual debería ser atractivo, con las animaciones bien hechas, los sprites mostrándose correctamente, la música y sonido acompañando las animaciones, etc.

- 4. Implementar lo pedido por enunciado: lo que está explícito en este enunciado, se debe hacer de la manera que se pide, incluso si se desvía de lo que ofrece el juego original. Este enunciado debe ser tratado como un contrato de lo esperado en el proyecto final, y lo acordado entre las partes. Aunque hay espacio para la creatividad, el contrato es ley, y se evaluará que sea implementado.

- 5. Ante dudas, consultar con su corrector: el enunciado es ambiguo en ciertas secciones, y esto es a propósito. Parte de la experiencia de este trabajo es hablar y negociar con el docente en los detalles más técnicos de la implementación. Aprovechen la gran oportunidad que es tener a un docente dedicándoles tiempo exclusivamente a ustedes una vez por semana, y charlen lo que haga falta.

## Restricciones técnicas

La siguiente es una lista de restricciones técnicas exigidas:

- 1. Compilación y uso de tools: el proyecto debe poderse compilar y ejecutar en un Ubuntu 24.04 (o en su versión más ligera Xubuntu 24.04). Este es el mismo entorno que fue usado durante la cursada por el Cercom.

- 2. Unit tests: el protocolo de comunicación debe estar testeado con GoogleTests u otro framework de testing para C++. Los tests pueden mockear los sockets o no, queda a criterio de los alumnos.

- 3. Lenguaje y estándar:: el sistema se debe realizar en C++ (C++20) con el estándar POSIX 2008 utilizando librerías SDL y Qt. Se permite el uso de QTCreator.

- 4. Formato de archivos de configuración: los archivos de configuración deben ser en el formato TOML.

- 5. Sockets bloqueantes: todo socket utilizado en este TP debe ser bloqueante (es el comportamiento por defecto).

## Uso de IA

El uso de Inteligencia Artificial para este trabajo es el mismo que para trabajos anteriores. El trabajo es de autoría de los alumnos, y se espera que puedan defender todas las decisiones de diseño y técnicas.
