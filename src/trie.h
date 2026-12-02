/*
 * trie.h - Trie and keyword reference list
 */
#ifndef TRIE_H
#define TRIE_H

#include <stdio.h>
#include "struct.h"

PTrie_node trie_create_node();
refList alloc_node();
void insert_list(PTrie_node trie, TFileNode file);
void trie_insert(PTrie_node trie, char *word, TFileNode file);
refList trie_find(PTrie_node trie, char *word);
void remove_from_list(PTrie_node node, TFileNode file);
int remove_recursive(PTrie_node node, char *word,
	int depth, TFileNode file);
void trie_remove_ref(PTrie_node trie, char *word, TFileNode file);
void trie_print(PTrie_node trie, char *word, int depth, FILE *file_output);
PTrie_node trie_find_node(PTrie_node trie, char *prefix);
void trie_free(PTrie_node trie);

#endif
