/*
 * heap.c - Max-heap (priority queue) for TOPK ranking
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap.h"

/* Creates a max-heap with the given capacity */
APriQueue heap_create(int capacity)
{
	APriQueue new_heap = NULL;

	new_heap = malloc(sizeof(PriQueue));
	if (!new_heap) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	/* The element array is 1-indexed, so allocate capacity + 1 */
	new_heap->elem = malloc((capacity + 1) * sizeof(Item));
	if (!new_heap->elem) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}
	new_heap->maxHeapSize = capacity;
	new_heap->size = 0;
	return new_heap;
}

/*
 * Moves the element at position i up towards the root while it has a higher
 * priority than its parent. On equal priority, the file with the
 * alphabetically smaller id wins
 */
void sift_up(APriQueue heap, int i)
{
	Item temp;
	int parent = 0, higher = 0, equal = 0;

	/* The parent of node i is at position i / 2 */
	parent = i / 2;

	while (i > 1) {
		higher = heap->elem[i].priority > heap->elem[parent].priority;
		equal = heap->elem[i].priority == heap->elem[parent].priority &&\
		 strcmp(heap->elem[i].file_node->id, \
			heap->elem[parent].file_node->id) < 0;

		 /* The element is already in place */
		if (!higher && !equal)
			break;

		/* Swap the element with its parent and keep climbing */
		temp = heap->elem[i];
		heap->elem[i] = heap->elem[parent];
		heap->elem[parent] = temp;

		i = parent;
		parent = i / 2;
	}
}

/* Inserts a file into the heap, using its score as the priority */
void heap_insert(APriQueue heap, TFileNode file)
{
	if (heap->size == heap->maxHeapSize) {
		fprintf(stderr, "Heap full\n");
		return;
	}

	/*
	 * Append at the end and sift the element up to its correct position
	 */
	heap->size++;
	heap->elem[heap->size].file_node = file;
	heap->elem[heap->size].priority = file->score;

	sift_up(heap, heap->size);
}

/*
 * Moves the element at position i down towards the leaves while one of its
 * children has a higher priority. On equal priority, the file with the
 * alphabetically smaller id wins
 */
void sift_down(APriQueue heap, int i)
{
	int left = 0, right = 0, best = 0;
	Item temp;

	while (1) {
		/*
		 * Initialise the left and right children, assuming the root
		 * is the best
		 */
		left = 2 * i;
		right = 2 * i + 1;
		best = i;

		if (left <= heap->size && \
		   heap->elem[left].priority > heap->elem[best].priority)
			best = left;

		if (left <= heap->size && \
		   heap->elem[left].priority == heap->elem[best].priority && \
		   strcmp(heap->elem[left].file_node->id, \
			heap->elem[best].file_node->id) < 0)
			best = left;

		if (right <= heap->size && \
		   heap->elem[right].priority > heap->elem[best].priority)
			best = right;

		if (right <= heap->size && \
		   heap->elem[right].priority == heap->elem[best].priority && \
		   strcmp(heap->elem[right].file_node->id, \
			heap->elem[best].file_node->id) < 0)
			best = right;

		if (best == i)
			break;

		/*
		 * Swap with the higher-priority child and keep descending
		 */
		temp = heap->elem[i];
		heap->elem[i] = heap->elem[best];
		heap->elem[best] = temp;

		i = best;
	}
}

/*
 * Removes and returns the element with the highest priority. Moves the last
 * element to position 1 and sifts it down to its place
 */
TFileNode heap_extract_max(APriQueue heap)
{
	TFileNode max = NULL;

	if (heap->size == 0)
		return NULL;

	max = heap->elem[1].file_node;

	/* Replace the root with the last element and restore the heap */
	heap->elem[1] = heap->elem[heap->size];
	heap->size--;

	if (heap->size > 0)
		sift_down(heap, 1);

	return max;
}

/* Frees the heap's memory */
void heap_free(APriQueue heap)
{
	if (!heap)
		return;

	free(heap->elem);
	free(heap);
	heap = NULL;
}
