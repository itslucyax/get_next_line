#include "get_next_line.h"

/*
**extract_line: extrae desde el inicio de stash hasta el primer \n (incluido)
**Si no hay \n devuelve todo el contenido (ultimo bloque antes de E0F).
*/
static	char	*extract_line(char	*stash)
{
	size_t	len;

	len = 0;
	while (stash[len] && stash[len] != '\n')
		len++;
	if (stash[len] == '\n')
		len++;
	return (ft_substr(stash, 0, len));
}

/*
**update_satsh devuelve lo que queda en stash DESPUES del primer \n.
**Si no hay nada despues libera y devuelve NULL.
*/
static	char	*update_stash(char *stash)
{
	char	*newline;
	char	*new_stash;

	newline = ft_strchr(stash, '\n');
	if (!newline || !*(newline + 1))
	{
		free(stash);
		return (NULL);
	}
	new_stash = ft_substr(stash, (newline - stash) + 1, ft_strlen(stash));
	free(stash);
	return (new_stash);
}

/*
**Lee del fd en bloques de BUFFER_SIZE y los acumula en stash.
**Para cuando encuentra un \n o no llega a E0F
*/
static char	*read_and_fill(int fd, char *stash)
{
	char	*buf;
	char	*tmp;
	int		bytes_read;
 
	buf = malloc(BUFFER_SIZE + 1);
	if (!buf)
		return (NULL);
	bytes_read = 1;
	while (!stash || !ft_strchr(stash, '\n'))
	{
		bytes_read = read(fd, buf, BUFFER_SIZE);
		if (bytes_read <= 0)
			break ;
		buf[bytes_read] = '\0';
		tmp = ft_strjoin(stash, buf);
		free(stash);
		stash = tmp;
		if (!stash) 
			break ;
	}
	free(buf);
	if (bytes_read < 0 || !stash || !*stash)
		return (free(stash), NULL);
	return (stash);
}

/* Funcion principal. Usa una variable estatica para recordar
** lo que se leyo de mas en la llamada anterior. */
char	*get_next_line(int fd)
{
	static char	*stash; // persiste entre llamadas, empieza en NULL automaticamente
	char		*line;
 
	if (fd < 0 || BUFFER_SIZE <= 0) // fd invalido o buffer mal configurado
		return (NULL);
	stash = read_and_fill(fd, stash); // lee hasta tener un '\n' o llegar a EOF
	if (!stash)
		return (NULL);
	line = extract_line(stash);   // extrae la primera linea del stash
	stash = update_stash(stash);  // guarda el resto para la proxima llamada
	return (line);
}
/*
**get_next_line lee del fd acumulado en stash (variable estatica)
**Cuando encuentra \n o E0F, extrae y devuelve la linea
*/
char	*get_next_line(int fd)
{
	static char	*stash;
	char	*buf;
	char	*tmp;
	int		bytes_read;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	buf = malloc(BUFFER_SIZE + 1);
	if (!buf)
		return (NULL);
	bytes_read = 1;
	while (!stash || !ft_strchr(stash, '\n'))
	{
		bytes_read = read(fd, buf, BUFFER_SIZE);
		if (bytes_read <= 0)
			break ;
		buf[bytes_read] = '\0';
		tmp = ft_strjoin(stash, buf);
		free(stash);
		stash = tmp;
		if (!stash)
		{
			free(buf);
			return (NULL);
		}
	}
	free(buf);
	if (!stash || (!ft_strchr(stash, '\n') && bytes_read <= 0 && !*stash))
	{
		free(stash);
		stash = NULL;
		return (NULL);
	}
	if (bytes_read <= 0 && !ft_strchr(stash, '\n'))
	{
		tmp = stash;
		stash = NULL;
		return (tmp);
	}
	tmp = extract_line(stash);
	stash = update_stash(stash);
	return (tmp);
}
