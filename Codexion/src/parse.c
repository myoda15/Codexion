/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:43:10 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:43:10 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	usage(char *reason)
{
	fprintf(stderr, "Error: %s\n", reason);
	fprintf(stderr, "Usage: ./codexion number_of_coders time_to_burnout "
		"time_to_compile time_to_debug time_to_refactor "
		"number_of_compiles_required dongle_cooldown fifo|edf\n");
	return (1);
}

/* Only digits, at least one, and not bigger than INT_MAX.
** Returns -1 if the string is not a valid non-negative integer. */
static long	parse_number(char *str)
{
	long	value;
	int		i;

	value = 0;
	i = 0;
	while (str[i] >= '0' && str[i] <= '9' && value <= INT_MAX)
	{
		value = value * 10 + (str[i] - '0');
		i++;
	}
	if (i == 0 || str[i] != '\0' || value > INT_MAX)
		return (-1);
	return (value);
}

static void	fill_config(t_sim *sim, long *values)
{
	sim->n_coders = values[0];
	sim->time_to_burnout = values[1];
	sim->time_to_compile = values[2];
	sim->time_to_debug = values[3];
	sim->time_to_refactor = values[4];
	sim->compiles_required = values[5];
	sim->dongle_cooldown = values[6];
}

static int	parse_scheduler(char *name, t_sim *sim)
{
	if (strcmp(name, "fifo") == 0)
		sim->scheduler = FIFO;
	else if (strcmp(name, "edf") == 0)
		sim->scheduler = EDF;
	else
		return (1);
	return (0);
}

int	parse_args(int argc, char **argv, t_sim *sim)
{
	long	values[7];
	int		i;

	if (argc != 9)
		return (usage("wrong number of arguments (8 are needed)"));
	i = 0;
	while (i < 7)
	{
		values[i] = parse_number(argv[i + 1]);
		if (values[i] < 0)
			return (usage("arguments must be non-negative integers"));
		i++;
	}
	if (values[0] == 0)
		return (usage("there must be at least 1 coder"));
	if (parse_scheduler(argv[8], sim) != 0)
		return (usage("scheduler must be fifo or edf"));
	fill_config(sim, values);
	return (0);
}
