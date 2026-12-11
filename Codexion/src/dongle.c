/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:47:13 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:47:13 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* A dongle is available if nobody holds it and its cooldown is over. */
static int	available(t_sim *sim, int dongle)
{
	return (!sim->dongles[dongle].taken
		&& now_ms() >= sim->dongles[dongle].free_at);
}

/* The coder could start compiling right now (both dongles available). */
static int	ready(t_sim *sim, t_coder *coder)
{
	return (available(sim, coder->left) && available(sim, coder->right));
}

/* The coder needs a dongle that another coder is compiling with. */
static int	needs_busy_dongle(t_sim *sim, t_coder *coder)
{
	return (sim->dongles[coder->left].taken
		|| sim->dongles[coder->right].taken);
}

/* Does this dongle let `me` take it?
** - yes if `me` is the first of its queue (fifo/edf decides who is first);
** - if the other coder is first, `me` may only BORROW the dongle when the
**   first one is stuck (its other dongle is being used by someone) AND the
**   dongle comes back (compile + cooldown) before the first one burns out.
**   So the dongle is not wasted, and the first one is never harmed. */
static int	dongle_lets(t_sim *sim, int dongle, t_coder *me)
{
	t_coder	*first;

	first = &sim->coders[sim->dongles[dongle].queue.items[0].id - 1];
	if (first == me)
		return (1);
	return (needs_busy_dongle(sim, first)
		&& now_ms() + sim->time_to_compile + sim->dongle_cooldown
		< first->last_compile + sim->time_to_burnout);
}

/* A coder can take its 2 dongles if both are available, both let it,
** and it is not already burned out (then the monitor will announce it). */
int	can_take(t_sim *sim, t_coder *me)
{
	return (ready(sim, me)
		&& now_ms() - me->last_compile < sim->time_to_burnout
		&& dongle_lets(sim, me->left, me)
		&& dongle_lets(sim, me->right, me));
}
