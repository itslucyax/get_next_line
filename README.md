*Este proyecto ha sido creado como parte del currículo de 42 por [tu_login].*

# Get Next Line

## Descripción

`get_next_line` es una función en C que lee una línea desde un file descriptor cada vez que es llamada. Permite leer el contenido de un archivo (o stdin) línea a línea mediante llamadas sucesivas, gestionando internamente el estado entre llamadas mediante una variable estática.

**Prototipo:**
```c
char *get_next_line(int fd);
```

Devuelve la línea leída (incluyendo `\n` si existe) o `NULL` en caso de error o fin de archivo. Llamarla repetidamente en un bucle permite recorrer el archivo completo línea a línea sin cargarlo entero en memoria.

---

## Instrucciones

### Compilación

```bash
cc -Wall -Werror -Wextra -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c -o programa
```

El `BUFFER_SIZE` puede ser cualquier valor positivo entero. Si no se especifica en tiempo de compilación, el valor por defecto definido en el header es 42. Durante la evaluación, la Moulinette modificará este valor para probar el comportamiento con distintos tamaños de buffer.

```bash
# Ejemplos de compilación con distintos tamaños:
cc -Wall -Werror -Wextra -D BUFFER_SIZE=1    get_next_line.c get_next_line_utils.c -o gnl_bs1
cc -Wall -Werror -Wextra -D BUFFER_SIZE=42   get_next_line.c get_next_line_utils.c -o gnl_bs42
cc -Wall -Werror -Wextra -D BUFFER_SIZE=9999 get_next_line.c get_next_line_utils.c -o gnl_bs9999
```

### Uso básico

```c
#include "get_next_line.h"
#include <fcntl.h>
#include <stdio.h>

int main(void)
{
    int     fd;
    char    *line;

    fd = open("archivo.txt", O_RDONLY);
    if (fd == -1)
        return (1);
    while ((line = get_next_line(fd)) != NULL)
    {
        printf("%s", line);
        free(line);         // importante: liberar cada línea tras usarla
    }
    close(fd);
    return (0);
}
```

### Lectura desde stdin

```c
char *line;

while ((line = get_next_line(0)) != NULL)  // fd=0 es stdin
{
    printf("Leído: %s", line);
    free(line);
}
```

### Archivos entregados

| Archivo | Descripción |
|---------|-------------|
| `get_next_line.c` | Función principal y funciones internas |
| `get_next_line_utils.c` | Funciones auxiliares: `ft_strlen`, `ft_strchr`, `ft_memcpy`, `ft_substr` |
| `get_next_line.h` | Header con prototipo, includes y definición de `BUFFER_SIZE` |
| `get_next_line_bonus.c` | Versión bonus con soporte para múltiples fd simultáneos |
| `get_next_line_utils_bonus.c` | Funciones auxiliares para la parte bonus |
| `get_next_line_bonus.h` | Header para la parte bonus con `MAX_FD` |

---

## Algoritmo

### Visión general

El problema central de GNL es que `read()` no sabe de líneas: lee bloques de bytes de tamaño fijo. Si pedimos un bloque de 42 bytes y la línea termina en el byte 10, los 32 bytes restantes pertenecen a la siguiente línea y no podemos "devolverlos" al sistema.

La solución es un **stash**: una variable estática que actúa como acumulador entre llamadas. Todo lo que se lee de más se guarda ahí para la próxima invocación.

```
Archivo: "Hola\nMundo\n"    BUFFER_SIZE = 8

Llamada 1:
  read() → "Hola\nMun"    (8 bytes, nos pasamos)
  stash  = "Hola\nMun"
  hay \n → extraemos "Hola\n", stash queda = "Mun"
  return "Hola\n"

Llamada 2:
  stash ya tiene "Mun", no tiene \n → leemos más
  read() → "do\n"
  stash  = "Mundo\n"
  hay \n → extraemos "Mundo\n", stash queda = ""
  return "Mundo\n"

Llamada 3:
  stash vacío → read() devuelve 0 (EOF)
  return NULL
```

### Estructura del código

El código se divide en cuatro funciones:

**`grow_stash(fd, stash, &bytes_read)`** — núcleo del rendimiento.
Reserva un bloque de `strlen(stash) + BUFFER_SIZE + 1` bytes, copia el stash existente al inicio y lee directamente del fd al final del bloque, evitando un buffer intermedio. Esto garantiza una sola llamada a `malloc` y una sola llamada a `read` por iteración.

**`read_and_fill(fd, stash)`** — bucle de lectura.
Llama a `grow_stash` repetidamente hasta que el stash contiene un `\n` o se llega a EOF. Busca el `\n` únicamente en el bloque recién leído, no en todo el stash, para mantener eficiencia con líneas largas.

**`extract_line(stash)`** — construcción de la línea a devolver.
Cuenta los caracteres hasta el `\n` incluido y devuelve ese tramo con `ft_substr`.

**`update_stash(stash)`** — preparación para la siguiente llamada.
Libera el stash actual y devuelve un nuevo string con todo lo que había después del `\n`. Si no había nada, devuelve `NULL`.

### Decisión de diseño: por qué `grow_stash` en lugar de `strjoin`

Una implementación habitual usa `ft_strjoin(stash, buf)` en el bucle. Esto funciona correctamente pero tiene un problema de rendimiento: cada llamada a `strjoin` recorre y copia el stash completo desde el principio, lo que en líneas muy largas con `BUFFER_SIZE=1` produce un comportamiento O(n²) y puede causar timeout en la Moulinette.

Con `grow_stash`, el stash viejo se copia una sola vez al nuevo bloque reservado, y `read()` escribe directamente al final de ese bloque. El número total de bytes copiados sigue siendo O(n), pero sin el factor constante adicional de la doble copia que introduce `strjoin`.

### Parte bonus: múltiples file descriptors

La única diferencia con la parte obligatoria es el tipo de la variable estática:

```c
// Obligatoria: un solo fd
static char *stash;

// Bonus: un stash por cada fd posible
static char *stash[MAX_FD];  // MAX_FD = 1024
```

Cada posición del array corresponde a un fd. `stash[3]` es el acumulador del fd 3, `stash[4]` el del fd 4, etc. Esto permite alternar llamadas entre distintos fd sin que se mezcle su estado de lectura.

---

## Casos borde cubiertos

| Caso | Comportamiento |
|------|---------------|
| Archivo vacío | Devuelve `NULL` en la primera llamada |
| Última línea sin `\n` | Devuelve el contenido sin `\n` al final |
| `fd` inválido (`-1`) | Devuelve `NULL` inmediatamente |
| `BUFFER_SIZE = 1` | Funciona correctamente, más lento por más syscalls |
| `BUFFER_SIZE` muy grande | Funciona; si `malloc` falla, devuelve `NULL` |
| `read()` devuelve error (`-1`) | Limpia el stash y devuelve `NULL` |
| Llamadas tras EOF | Siguen devolviendo `NULL` correctamente |
| stdin (`fd = 0`) | Funciona igual que con cualquier fd |

---

## Recursos

- `man 2 read` — documentación de la syscall read
- `man 2 open` — apertura de file descriptors
- `man 3 malloc` / `man 3 free` — gestión de memoria dinámica
- [Linux man-pages: file descriptors](https://man7.org/linux/man-pages/man2/open.2.html)
- [Static variables in C — cppreference](https://en.cppreference.com/w/c/language/storage_duration)
- [Understanding read() syscall](https://man7.org/linux/man-pages/man2/read.2.html)

### Uso de IA

Se utilizó IA (Claude) como herramienta de apoyo para:
- Entender conceptos de variables estáticas y su ciclo de vida.
- Identificar el problema de rendimiento O(n²) con `strjoin` en el bucle y buscar alternativas.
- Revisar casos borde y posibles memory leaks.
- Preparar preguntas frecuentes de defensa.

El código fue escrito, entendido y probado de forma propia. Toda decisión de diseño fue razonada y validada antes de implementarse.