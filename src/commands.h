/*
 * commands.h - Command handlers for the file index
 */
#ifndef COMMANDS_H
#define COMMANDS_H

#include <stdio.h>
#include "struct.h"

void handle_add(DList list, PTrie_node trie, FILE *file_output,
	char *id, int score, int num_words, char **words);
void handle_del(DList list, PTrie_node trie,
	FILE *file_output, char *id);
void handle_addkw(DList list, PTrie_node trie, FILE *file_output,
			char *id, char *keyword);
void handle_delkw(DList list, PTrie_node trie, FILE *file_output,
			char *id, char *keyword);
void handle_find(PTrie_node trie, FILE *file_output, char *keyword);
void handle_topk(PTrie_node trie, FILE *file_output,
	char *keyword, int num_files);
void id_prefix(PTrie_node node, char ***ids, int *count, int *capacity);
void handle_prefix(PTrie_node trie, FILE *file_output, char *prefix);
void handle_print(PTrie_node trie, FILE *file_output);
void parse_add(char *buffer, DList list, PTrie_node trie, FILE *file_output);
void do_instrs(int num_instrs, FILE *file_input, FILE *file_output,
	DList list, PTrie_node trie);

#endif
