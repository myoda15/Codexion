/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:45:47 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:45:47 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Waits until BOTH dongles can be taken, then takes them at the same time
** (never one alone: no hold-and-wait, so no deadlock).
** Returns 0 if the simulation stopped while waiting. */
static int	take_dongles(t_coder *me)
{
	t_sim	*sim;
	int		ok;

	sim = me->sim;
	pthread_mutex_lock(&sim->mutex);
	add_request(sim, me);
	while (!sim->stop && !can_take(sim, me))
		wait_turn(sim, me);
	remove_request(sim, me);
	ok = !sim->stop;
	if (ok)
	{
		sim->dongles[me->left].taken = 1;
		sim->dongles[me->right].taken = 1;
		me->last_compile = now_ms();
		print_log(sim, me->last_compile, me->id, "has taken a dongle");
		print_log(sim, me->last_compile, me->id, "has taken a dongle");
		print_log(sim, me->last_compile, me->id, "is compiling");
		pthread_cond_broadcast(&sim->cond);
	}
	pthread_mutex_unlock(&sim->mutex);
	return (ok);
}

/* Puts both dongles back on the table. They stay unavailable until
** free_at (cooldown). Wakes up the coders waiting for dongles. */
static void	release_dongles(t_coder *me)
{
	t_sim	*sim;
	long	now;

	sim = me->sim;
	pthread_mutex_lock(&sim->mutex);
	now = now_ms();
	sim->dongles[me->left].taken = 0;
	sim->dongles[me->left].free_at = now + sim->dongle_cooldown;
	sim->dongles[me->right].taken = 0;
	sim->dongles[me->right].free_at = now + sim->dongle_cooldown;
	me->compiles++;
	print_log(sim, now, me->id, "is debugging");
	pthread_cond_broadcast(&sim->cond);
	pthread_mutex_unlock(&sim->mutex);
}

/* Only 1 coder = only 1 dongle on the table: the coder takes it but can
** never get a second one, so it waits until the monitor sees the burnout. */
static void	*lone_coder(t_coder *me)
{
	pthread_mutex_lock(&me->sim->mutex);
	print_log(me->sim, now_ms(), me->id, "has taken a dongle");
	while (!me->sim->stop)
		wait_turn(me->sim, me);
	pthread_mutex_unlock(&me->sim->mutex);
	return (NULL);
}

void	*coder_routine(void *arg)
{
	t_coder	*me;
	t_sim	*sim;

	me = (t_coder *)arg;
	sim = me->sim;
	if (sim->n_coders == 1)
		return (lone_coder(me));
	while (take_dongles(me))
	{
		sleep_ms(sim, sim->time_to_compile);
		release_dongles(me);
		sleep_ms(sim, sim->time_to_debug);
		pthread_mutex_lock(&sim->mutex);
		print_log(sim, now_ms(), me->id, "is refactoring");
		pthread_mutex_unlock(&sim->mutex);
		sleep_ms(sim, sim->time_to_refactor);
	}
	return (NULL);
}
