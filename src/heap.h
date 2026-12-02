/*
 * heap.h - Max-heap (priority queue) for TOPK ranking
 */
#ifndef HEAP_H
#define HEAP_H

#include "struct.h"

APriQueue heap_create(int capacity);
void heap_insert(APriQueue heap, TFileNode file);
void sift_up(APriQueue heap, int i);
void sift_down(APriQueue heap, int i);
TFileNode heap_extract_max(APriQueue heap);
void heap_free(APriQueue heap);

#endif
