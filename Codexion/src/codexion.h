/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mande-so <mande-so@student.42lisboa.com>   +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/11 18:41:05 by mande-so          #+#    #+#             */
/*   Updated: 2026/12/11 18:41:05 by mande-so         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <limits.h>
# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

/* A dongle is shared by exactly 2 coders, so at most 2 coders wait for it. */
# define QUEUE_SIZE 2

typedef enum e_sched
{
	FIFO,
	EDF
}	t_sched;

/* One request of a coder, waiting in the queue of a dongle.
** key: priority (smaller = served first). seq: arrival number. */
typedef struct s_req
{
	int		id;
	long	key;
	long	seq;
}	t_req;

/* Binary min-heap: items[0] is always the request served first. */
typedef struct s_heap
{
	t_req	items[QUEUE_SIZE];
	int		size;
}	t_heap;

typedef struct s_dongle
{
	int		taken;
	long	free_at;
	t_heap	queue;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	int				left;
	int				right;
	int				compiles;
	long			last_compile;
	pthread_t		thread;
	struct s_sim	*sim;
}	t_coder;

/* mutex protects EVERYTHING that is shared (dongles, queues, coders'
** counters, stop flag) and also stdout. cond wakes up waiting coders. */
typedef struct s_sim
{
	int				n_coders;
	long			time_to_burnout;
	long			time_to_compile;
	long			time_to_debug;
	long			time_to_refactor;
	long			compiles_required;
	long			dongle_cooldown;
	t_sched			scheduler;
	long			start;
	long			seq;
	int				stop;
	t_coder			*coders;
	t_dongle		*dongles;
	pthread_t		monitor;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
}	t_sim;

int		parse_args(int argc, char **argv, t_sim *sim);
int		init_sim(t_sim *sim);
void	destroy_sim(t_sim *sim);

void	*coder_routine(void *arg);
void	*monitor_routine(void *arg);

int		has_priority(t_req a, t_req b);
void	add_request(t_sim *sim, t_coder *coder);
void	remove_request(t_sim *sim, t_coder *coder);
int		can_take(t_sim *sim, t_coder *coder);

void	heap_push(t_heap *heap, t_req req);
void	heap_remove(t_heap *heap, int id);

long	now_ms(void);
int		is_stopped(t_sim *sim);
void	sleep_ms(t_sim *sim, long ms);
void	wait_turn(t_sim *sim, t_coder *me);
void	print_log(t_sim *sim, long time, int id, char *msg);

#endif
