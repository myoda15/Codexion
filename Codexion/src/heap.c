/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:47:58 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:47:58 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Binary min-heap stored in an array:
** parent of i = (i - 1) / 2, children of i = 2 * i + 1 and 2 * i + 2.
** has_priority() (scheduler.c) decides the order. */

static void	swap_req(t_req *a, t_req *b)
{
	t_req	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

static void	sift_up(t_heap *heap, int i)
{
	while (i > 0 && has_priority(heap->items[i], heap->items[(i - 1) / 2]))
	{
		swap_req(&heap->items[i], &heap->items[(i - 1) / 2]);
		i = (i - 1) / 2;
	}
}

static void	sift_down(t_heap *heap, int i)
{
	int	child;

	while (2 * i + 1 < heap->size)
	{
		child = 2 * i + 1;
		if (child + 1 < heap->size
			&& has_priority(heap->items[child + 1], heap->items[child]))
			child++;
		if (!has_priority(heap->items[child], heap->items[i]))
			return ;
		swap_req(&heap->items[i], &heap->items[child]);
		i = child;
	}
}

void	heap_push(t_heap *heap, t_req req)
{
	if (heap->size >= QUEUE_SIZE)
		return ;
	heap->items[heap->size] = req;
	heap->size++;
	sift_up(heap, heap->size - 1);
}

/* Removes the request of coder `id`: the last item takes its place and
** is moved up or down until the heap is in order again. */
void	heap_remove(t_heap *heap, int id)
{
	int	i;

	i = 0;
	while (i < heap->size && heap->items[i].id != id)
		i++;
	if (i == heap->size)
		return ;
	heap->size--;
	if (i == heap->size)
		return ;
	heap->items[i] = heap->items[heap->size];
	sift_down(heap, i);
	sift_up(heap, i);
}
