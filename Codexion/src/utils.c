/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:49:21 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:49:21 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	now_ms(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

int	is_stopped(t_sim *sim)
{
	int	stop;

	pthread_mutex_lock(&sim->mutex);
	stop = sim->stop;
	pthread_mutex_unlock(&sim->mutex);
	return (stop);
}

/* A long usleep can wake up several ms late (the OS groups timers).
** So we sleep in steps: half of the time left, never more than 10 ms.
** The last steps are tiny (precise end) and a stop is seen quickly. */
void	sleep_ms(t_sim *sim, long ms)
{
	long	end;
	long	left;
	long	step;

	end = now_ms() + ms;
	left = ms;
	while (left > 0 && !is_stopped(sim))
	{
		step = left * 500;
		if (step > 10000)
			step = 10000;
		usleep(step);
		left = end - now_ms();
	}
}

/* Called with the mutex locked: pthread_cond_timedwait releases it while
** sleeping and locks it again before returning. The coder wakes up when
** someone takes/releases dongles or stops the simulation (broadcast), or
** by itself: halfway to the end of its dongles' cooldown (same idea as
** sleep_ms), or after 10 ms if no cooldown is running. */
void	wait_turn(t_sim *sim, t_coder *me)
{
	struct timespec	until;
	long			now;
	long			wake;

	now = now_ms();
	wake = sim->dongles[me->left].free_at;
	if (sim->dongles[me->right].free_at > wake)
		wake = sim->dongles[me->right].free_at;
	if (wake > now)
		wake = now + (wake - now + 1) / 2;
	else
		wake = now + 10;
	until.tv_sec = wake / 1000;
	until.tv_nsec = (wake % 1000) * 1000000;
	pthread_cond_timedwait(&sim->cond, &sim->mutex, &until);
}

/* Called with the mutex locked, so two lines can never be mixed and
** nothing is printed after the simulation stopped. */
void	print_log(t_sim *sim, long time, int id, char *msg)
{
	if (!sim->stop)
		printf("%ld %d %s\n", time - sim->start, id, msg);
}
