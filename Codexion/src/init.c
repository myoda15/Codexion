/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:44:02 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:44:02 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Coder N (ids start at 1) uses dongle N-1 on the left and N on the right.
** The last coder uses dongle 0 on the right: the table is a circle. */
static void	init_coders_and_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->n_coders)
	{
		sim->coders[i].id = i + 1;
		sim->coders[i].left = i;
		sim->coders[i].right = (i + 1) % sim->n_coders;
		sim->coders[i].compiles = 0;
		sim->coders[i].last_compile = sim->start;
		sim->coders[i].sim = sim;
		sim->dongles[i].taken = 0;
		sim->dongles[i].free_at = 0;
		sim->dongles[i].queue.size = 0;
		i++;
	}
}

static int	free_arrays(t_sim *sim)
{
	free(sim->coders);
	free(sim->dongles);
	return (1);
}

/* If 0 compiles are required, every coder has already "compiled at least
** 0 times": the simulation is over before it starts (stop = 1). */
int	init_sim(t_sim *sim)
{
	sim->coders = malloc(sizeof(t_coder) * sim->n_coders);
	sim->dongles = malloc(sizeof(t_dongle) * sim->n_coders);
	if (!sim->coders || !sim->dongles)
		return (free_arrays(sim));
	if (pthread_mutex_init(&sim->mutex, NULL) != 0)
		return (free_arrays(sim));
	if (pthread_cond_init(&sim->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&sim->mutex);
		return (free_arrays(sim));
	}
	sim->stop = (sim->compiles_required == 0);
	sim->seq = 0;
	sim->start = now_ms();
	init_coders_and_dongles(sim);
	return (0);
}

void	destroy_sim(t_sim *sim)
{
	pthread_mutex_destroy(&sim->mutex);
	pthread_cond_destroy(&sim->cond);
	free_arrays(sim);
}
