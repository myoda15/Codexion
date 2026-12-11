/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:46:20 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:46:20 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Returns 1 if request a must be served before request b.
** Smaller key first; same key -> the one that arrived first (seq). */
int	has_priority(t_req a, t_req b)
{
	if (a.key != b.key)
		return (a.key < b.key);
	return (a.seq < b.seq);
}

/* The coder enters the queue (heap) of its 2 dongles.
** fifo: key = arrival number -> first arrived, first served.
** edf : key = burnout deadline -> earliest deadline, first served. */
void	add_request(t_sim *sim, t_coder *coder)
{
	t_req	req;

	req.id = coder->id;
	req.seq = sim->seq;
	sim->seq++;
	if (sim->scheduler == EDF)
		req.key = coder->last_compile + sim->time_to_burnout;
	else
		req.key = req.seq;
	heap_push(&sim->dongles[coder->left].queue, req);
	heap_push(&sim->dongles[coder->right].queue, req);
}

void	remove_request(t_sim *sim, t_coder *coder)
{
	heap_remove(&sim->dongles[coder->left].queue, coder->id);
	heap_remove(&sim->dongles[coder->right].queue, coder->id);
}
