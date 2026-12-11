/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:42:31 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:42:31 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Used only if a thread could not be created: stops the coders already
** running so that they can be joined. */
static void	stop_now(t_sim *sim)
{
	pthread_mutex_lock(&sim->mutex);
	sim->stop = 1;
	pthread_cond_broadcast(&sim->cond);
	pthread_mutex_unlock(&sim->mutex);
}

/* One thread per coder + one monitor thread, then wait for all of them. */
static int	run_simulation(t_sim *sim)
{
	int	started;
	int	error;
	int	i;

	started = 0;
	while (started < sim->n_coders
		&& pthread_create(&sim->coders[started].thread, NULL,
			coder_routine, &sim->coders[started]) == 0)
		started++;
	error = (started < sim->n_coders
			|| pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0);
	if (error)
		stop_now(sim);
	i = 0;
	while (i < started)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
	if (!error)
		pthread_join(sim->monitor, NULL);
	return (error);
}

int	main(int argc, char **argv)
{
	t_sim	sim;
	int		error;

	if (parse_args(argc, argv, &sim) != 0)
		return (1);
	if (init_sim(&sim) != 0)
	{
		fprintf(stderr, "Error: initialization failed\n");
		return (1);
	}
	error = run_simulation(&sim);
	destroy_sim(&sim);
	if (error)
		fprintf(stderr, "Error: could not create the threads\n");
	return (error);
}
