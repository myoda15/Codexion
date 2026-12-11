/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:48:40 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:48:40 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* A coder burns out if it did not START compiling within time_to_burnout
** ms since the start of its last compile (or the start of the simulation).
** Called with the mutex locked: the message is printed BEFORE stop = 1,
** so "burned out" is always the last line. */
static int	someone_burned_out(t_sim *sim)
{
	int		i;
	long	now;

	now = now_ms();
	i = 0;
	while (i < sim->n_coders)
	{
		if (now - sim->coders[i].last_compile >= sim->time_to_burnout)
		{
			print_log(sim, now, sim->coders[i].id, "burned out");
			return (1);
		}
		i++;
	}
	return (0);
}

static int	everyone_done(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->n_coders)
	{
		if (sim->coders[i].compiles < sim->compiles_required)
			return (0);
		i++;
	}
	return (1);
}

/* Checks every 0.5 ms. When the simulation must end: stop = 1 and wake up
** every waiting coder so that all threads can finish. */
void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	int		end;

	sim = (t_sim *)arg;
	end = 0;
	while (!end)
	{
		pthread_mutex_lock(&sim->mutex);
		end = (sim->stop || someone_burned_out(sim) || everyone_done(sim));
		if (end)
		{
			sim->stop = 1;
			pthread_cond_broadcast(&sim->cond);
		}
		pthread_mutex_unlock(&sim->mutex);
		if (!end)
			usleep(500);
	}
	return (NULL);
}
