/*
 * commands.c - ADD, DEL, ADDKW, DELKW, FIND, PREFIX, TOPK and PRINT handlers
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"
#include "trie.h"
#include "heap.h"
#include "commands.h"

/*
 * ADD: adds a new file with the given score and keywords. Prints EXISTS if
 * the file already exists
 */
void handle_add(DList list, PTrie_node trie, FILE *file_output,
			char *id, int score, int num_words, char **words)
{
	TFileNode inserted_file = NULL;

	if (!list || list_find(list, id)) {
		fprintf(file_output, "EXISTS\n");
		return;
	}

	list_insert(list, id, score);
	inserted_file = list_find(list, id);

	/*
	 * Add each unique word to the trie and to the file's keyword list
	 */
	for (int i = 0; i < num_words; i++) {
		if (file_has_keyword(inserted_file, words[i]))
			continue;

		file_add_keyword(inserted_file, words[i]);
		trie_insert(trie, words[i], inserted_file);
	}

	fprintf(file_output, "OK\n");
}

/*
 * DEL: removes a file and all its references from the trie. Prints NOT
 * FOUND if the file does not exist
 */
void handle_del(DList list, PTrie_node trie, FILE *file_output, char *id)
{
	TFileNode file_to_delete = NULL;

	file_to_delete = list_find(list, id);
	if (!file_to_delete) {
		fprintf(file_output, "NOT FOUND\n");
		return;
	}

	/*
	 * Remove the file's reference from every one of its keywords in the
	 * trie
	 */
	for (int i = 0; i < file_to_delete->words_num; i++) {
		trie_remove_ref(trie, file_to_delete->words_list[i], file_to_delete);
	}

	list_remove(list, id);

	fprintf(file_output, "OK\n");
}

/* ADDKW: adds a new keyword to an existing file */
void handle_addkw(DList list, PTrie_node trie, FILE *file_output,
			   char *id, char *keyword)
{
	TFileNode file_reference = NULL;

	file_reference = list_find(list, id);
	if (!file_reference) {
		fprintf(file_output, "NOT FOUND\n");
		return;
	}

	/* Add the keyword only if the file does not have it yet */
	if (!file_has_keyword(file_reference, keyword)) {
		file_add_keyword(file_reference, keyword);
		trie_insert(trie, keyword, file_reference);
	}

	fprintf(file_output, "OK\n");
}

/* DELKW: removes a keyword from an existing file */
void handle_delkw(DList list, PTrie_node trie, FILE *file_output,
			   char *id, char *keyword)
{
	TFileNode file_reference = NULL;

	file_reference = list_find(list, id);
	if (!file_reference) {
		fprintf(file_output, "NOT FOUND\n");
		return;
	}

	if (file_has_keyword(file_reference, keyword)) {
		trie_remove_ref(trie, keyword, file_reference);
		file_remove_keyword(file_reference, keyword);
	}

	fprintf(file_output, "OK\n");

	/* If the file has no keywords left, remove it from the file list */
	if (!file_reference->words_num) {
		list_remove(list, file_reference->id);
	}

}

/*
 * FIND: prints how many files contain the given word, followed by their ids
 * in alphabetical order
 */
void handle_find(PTrie_node trie, FILE *file_output, char *keyword)
{
	refList list_file_with_word = NULL, temp = NULL;
	char **id_list = NULL, *aux = NULL;
	int count = 0;

	list_file_with_word = trie_find(trie, keyword);
	if (!list_file_with_word) {
		fprintf(file_output, "EMPTY\n");
		return;
	}

	/* Count how many files contain the word */
	temp = list_file_with_word;
	while (temp) {
		count++;
		temp = temp->next;
	}

	id_list = malloc(count * sizeof(char *));
	if (!id_list) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	/* Collect the ids and sort them alphabetically */
	temp = list_file_with_word;

	for (int i = 0; i < count; i++) {
		id_list[i] = temp->file_node->id;
		temp = temp->next;
	}

	for (int i = 0; i < count - 1; i++) {
		for (int j = i + 1; j < count; j++) {
			if (strcmp(id_list[i], id_list[j]) > 0) {
				aux = id_list[i];
				id_list[i] = id_list[j];
				id_list[j] = aux;
			}
		}
	}

	fprintf(file_output, "%d", count);

	for (int i = 0; i < count; i++)
		fprintf(file_output, " %s", id_list[i]);

	fprintf(file_output, "\n");
	free(id_list);
}

/*
 * TOPK: prints the num_files highest-scoring files that contain the given
 * word, using the heap for efficient extraction
 */
void handle_topk(PTrie_node trie, FILE *file_output,
	char *keyword, int num_files)
{
	APriQueue heap = NULL;
	refList list_file_with_word = NULL, temp = NULL;
	TFileNode file = NULL;
	int count = 0, limit = 0;

	list_file_with_word = trie_find(trie, keyword);
	if (!list_file_with_word) {
		fprintf(file_output, "EMPTY\n");
		return;
	}

	/* Count the available files to size the heap */
	temp = list_file_with_word;
	while (temp) {
		count++;
		temp = temp->next;
	}

	/*
	 * Insert all files into the heap and extract the first `limit` in
	 * descending order
	 */
	heap = heap_create(count);
	temp = list_file_with_word;
	while (temp) {
		heap_insert(heap, temp->file_node);
		temp = temp->next;
	}

	/* Never extract more than exist */
	limit = (num_files < count) ? num_files : count;

	fprintf(file_output, "%d", limit);
	for (int i = 0; i < limit; i++) {
		file = heap_extract_max(heap);
		fprintf(file_output, " %s", file->id);
	}

	fprintf(file_output, "\n");
	heap_free(heap);
}

/*
 * PRINT: prints every word in the trie with its files, or EMPTY if the trie
 * is empty
 */
void handle_print(PTrie_node trie, FILE *file_output)
{
	char buffer[100];
	int non_empty = 0;

	/*
	 * Check whether the trie has at least one child (i.e. it is not
	 * empty)
	 */
	for (int i = 0; i < 26; i++) {
		if (trie->next_arr[i]) {
			non_empty = 1;
			break;
		}
	}

	if (!non_empty) {
		fprintf(file_output, "EMPTY\n");
		return;
	}

	trie_print(trie, buffer, 0, file_output);
}

/*
 * Recursively collects all unique ids in the given subtree. The array grows
 * on demand
 */
void id_prefix(PTrie_node node, char ***ids, int *count, int *capacity)
{
	refList temp = NULL;
	char **grown = NULL;
	int found = 0;

	if (!node)
		return;

	if (node->is_word) {
		temp = node->word_files;

		while (temp) {
			/* Make sure no duplicates are added */
			found = 0;
			for (int i = 0; i < *count; i++) {
				if (!strcmp((*ids)[i], temp->file_node->id)) {
					found = 1;
					break;
				}
			}

			if (!found) {
				if (*count == *capacity) {
					*capacity = *capacity ? *capacity * 2 : 8;
					grown = realloc(*ids, *capacity * sizeof(char *));
					if (!grown) {
						fprintf(stderr, "Memory allocation fail\n");
						exit(1);
					}
					*ids = grown;
				}
				(*ids)[(*count)++] = temp->file_node->id;
			}

			temp = temp->next;
		}
	}

	for (int i = 0; i < 26; i++) {
		id_prefix(node->next_arr[i], ids, count, capacity);
	}
}

/*
 * PREFIX: prints all files that have at least one keyword starting with the
 * given prefix, sorted alphabetically by id
 */
void handle_prefix(PTrie_node trie, FILE *file_output, char *prefix)
{
	PTrie_node node = NULL;
	char **ids = NULL, *aux = NULL;
	int count = 0, capacity = 0, i = 0, j = 0;

	node = trie_find_node(trie, prefix);
	if (!node) {
		fprintf(file_output, "EMPTY\n");
		return;
	}

	id_prefix(node, &ids, &count, &capacity);

	if (count == 0) {
		fprintf(file_output, "EMPTY\n");
		free(ids);
		return;
	}

	/* Sort alphabetically */
	for (i = 0; i < count - 1; i++) {
		for (j = i + 1; j < count; j++)
			if (strcmp(ids[i], ids[j]) > 0) {
				aux = ids[i];
				ids[i] = ids[j];
				ids[j] = aux;
			}
		}

	fprintf(file_output, "%d", count);

	for (i = 0; i < count; i++) {
		fprintf(file_output, " %s", ids[i]);
	}

	fprintf(file_output, "\n");

	free(ids);
}

void parse_add(char *buffer, DList list, PTrie_node trie, FILE *file_output)
{
	char **words = NULL, *rest  = NULL, id[100], temp[100];
	int num_words = 0, score = 0;

	/* Read what follows ADD */
	sscanf(buffer + 4, "%s %d %d", id, &score, &num_words);

	words = malloc(num_words * sizeof(char *));
	if (!words) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	/* Skip the id and the ADD token */
	rest = buffer + strlen(id) + 4;

	/* Skip the score */
	while (*rest == ' ')
		rest++;

	while (*rest && *rest != ' ')
		rest++;

	/* Skip num_words */
	while (*rest == ' ')
		rest++;
	while (*rest && *rest != ' ')
		rest++;

	/* rest now points at the first keyword */
	while (*rest == ' ')
		rest++;

	/* Read all keywords into the `words` array of strings */
	for (int i = 0; i < num_words; i++) {
		sscanf(rest, "%s", temp);

		words[i] = malloc(strlen(temp) + 1);
		if (!words[i]) {
			fprintf(stderr, "Memory allocation fail\n");
			exit(1);
		}

		strcpy(words[i], temp);

		/* Skip the keyword */
		rest += strlen(temp);

		while (*rest == ' ')
			rest++;
	}

	handle_add(list, trie, file_output, id, score, num_words, words);

	for (int j = 0; j < num_words; j++) {
		free(words[j]);
	}

	free(words);
}

/* Reads and executes every instruction from the input file */
void do_instrs(int num_instrs, FILE *file_input, FILE *file_output,
			   DList list, PTrie_node trie)
{
	char buffer[1100];
	char command[20], id[100], keyword[100], prefix[100];
	int num_files = 0;

	for (int i = 0; i < num_instrs; i++) {
		fgets(buffer, sizeof(buffer), file_input);
		/* Strip the trailing newline */
		buffer[strcspn(buffer, "\n")] = '\0';

		sscanf(buffer, "%s", command);
		if (!command[0])
			continue;

		if (strcmp(command, "ADD") == 0) {
			parse_add(buffer, list, trie, file_output);

		} else if (strcmp(command, "DEL") == 0) {
			sscanf(buffer, "%*s %s", id);
			handle_del(list, trie, file_output, id);

		} else if (strcmp(command, "ADDKW") == 0) {
			sscanf(buffer + 6, "%s %s", id, keyword);
			handle_addkw(list, trie, file_output, id, keyword);

		} else if (strcmp(command, "DELKW") == 0) {
			sscanf(buffer + 6, "%s %s", id, keyword);
			handle_delkw(list, trie, file_output, id, keyword);

		} else if (strcmp(command, "FIND") == 0) {
			sscanf(buffer + 5, "%s", keyword);
			handle_find(trie, file_output, keyword);

		} else if (strcmp(command, "TOPK") == 0) {
			sscanf(buffer + 5, "%s %d", keyword, &num_files);
			handle_topk(trie, file_output, keyword, num_files);

		} else if (strcmp(command, "PRINT") == 0) {
			handle_print(trie, file_output);

		} else if (strcmp(command, "PREFIX") == 0) {
			sscanf(buffer + 7, "%s", prefix);
			handle_prefix(trie, file_output, prefix);
		}
	}
}
