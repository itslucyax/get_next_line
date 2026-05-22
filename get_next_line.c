/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: luciamar <luciamar@student.42urduliz.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/22 10:42:33 by luciamar          #+#    #+#             */
/*   Updated: 2026/05/22 10:42:33 by luciamar         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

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
	static char	*stash;
	char		*line;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	stash = read_and_fill(fd, stash);
	if (!stash)
		return (NULL);
	line = extract_line(stash);
	stash = update_stash(stash);
	return (line);
}
