/*
 * trie.c - Trie and keyword reference list
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "trie.h"

/* Creates a new trie node with all children NULL and no word marked */
PTrie_node trie_create_node()
{
	PTrie_node new_node = NULL;

	new_node = malloc(sizeof(trie_node));
	if (!new_node) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	new_node->is_word = 0;
	new_node->word_files = NULL;

	for (int i = 0; i < 26; i++)
		new_node->next_arr[i] = NULL;

	return new_node;
}

/*
 * Allocates a new node for the reference list (the files that contain a
 * word)
 */
refList alloc_node()
{
	refList new_list = NULL;

	new_list = malloc(sizeof(refNode));
	if (!new_list) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	new_list->next = NULL;
	new_list->file_node = NULL;

	return new_list;
}

/* Adds a file reference at the head of a trie node's file list */
void insert_list(PTrie_node trie, TFileNode file)
{
	refNode *temp = NULL;

	temp = alloc_node();
	temp->file_node = file;
	temp->next = trie->word_files;
	trie->word_files = temp;
}

/*
 * Inserts a word into the trie and associates the file with it. Walks the
 * word letter by letter, creating nodes where they are missing, then marks
 * the end of the word
 */
void trie_insert(PTrie_node trie, char *word, TFileNode file)
{
	int len = strlen(word);
	int index = 0;
	PTrie_node temp = NULL;

	temp = trie;
	for (int i = 0; i < len; i++) {
		/* Compute the letter's index (a=0, b=1, ..., z=25) */
		index = word[i] - 'a';

		if (!temp->next_arr[index])
			temp->next_arr[index] = trie_create_node();

		temp = temp->next_arr[index];
	}

	/* Mark the last node as the end of a word and add the file */
	temp->is_word = 1;
	insert_list(temp, file);
}

/*
 * Looks up a word in the trie and returns the list of associated files, or
 * NULL if the word does not exist
 */
refList trie_find(PTrie_node trie, char *word)
{
	int index = 0, len = strlen(word);
	PTrie_node temp = trie;

	for (int i = 0; i < len; i++) {
		index  = word[i] - 'a';

		if (temp->next_arr[index])
			temp = temp->next_arr[index];
		else
			return NULL; /* Letter missing from the trie: the word does not exist */
	}

	/* Make sure it is an actual stored word, not just a prefix */
	if (!temp->is_word)
		return NULL;

	return temp->word_files;
}

/* Removes a file's reference from a trie node's list */
void remove_from_list(PTrie_node trie_node, TFileNode file)
{
	refList prev = NULL;
	refList temp = trie_node->word_files;

	/*
	 * Walk the list until the file's reference is found, then unlink it
	 */
	while (temp) {
		if (temp->file_node == file) {
			if (!prev)
				trie_node->word_files = temp->next;
			else
				prev->next = temp->next;

			free(temp);
			return;
		}

		prev = temp;
		temp = temp->next;
	}
}

/*
 * Recursively removes a file's reference from a word in the trie. If a node
 * ends up with no word marker and no children after the removal, it returns
 * 1 so that its parent frees it
 */
int remove_recursive(PTrie_node trie_node, char *word, \
	int depth, TFileNode file)
{
	int index = word[depth] - 'a', len = strlen(word), temp = 0;
	if (!trie_node)
		return 0;

	if (depth == len) {
		/*
		 * End of the word reached: remove the file from the node's
		 * list
		 */
		remove_from_list(trie_node, file);

		/* Other files or children remain: keep the node */
		if (!trie_node->word_files)
			trie_node->is_word = 0;
		else
			return 0;

		for (int i = 0; i < 26; i++) {
			if (trie_node->next_arr[i])
				return 0;
		}

		return 1; /* The node can be deleted */
	}

	index = word[depth] - 'a';

	if (!trie_node->next_arr[index])
		return 0;

	temp = 0;

	/* Recurse deeper and check whether the child should be deleted */
	temp = remove_recursive(trie_node->next_arr[index],
									  word, depth + 1, file);
	if (temp) {
		/* The child reported that it can be deleted: free it */
		free(trie_node->next_arr[index]->word_files);
		free(trie_node->next_arr[index]);
		trie_node->next_arr[index] = NULL;
	}

	/* Check whether the current node can be deleted as well */
	if (trie_node->is_word)
		return 0;

	for (int i = 0; i < 26; i++) {
		if (trie_node->next_arr[i])
			return 0;
	}

	return 1;
}

/*
 * Starts the recursive removal of a file's reference from a word in the
 * trie
 */
void trie_remove_ref(PTrie_node trie, char *word, TFileNode file)
{
	remove_recursive(trie, word, 0, file);
}

/*
 * Prints every word in the trie in alphabetical order, with its files. The
 * word is built letter by letter in the `word` buffer while descending the
 * trie
 */
void trie_print(PTrie_node trie, char *word, int depth, FILE *file_output)
{
	refList temp = NULL;
	char **id = NULL, *aux = NULL;
	int count = 0;

	if (!trie)
		return;

	if (trie->is_word) {
		word[depth] = '\0';
		temp = trie->word_files;

		/*
		 * Count how many files are associated with the current word
		 */
		while (temp) {
			count++;
			temp = temp->next;
		}

		/*
		 * Collect the file ids into an array so they can be sorted
		 * alphabetically
		 */
		id = malloc(count * sizeof(char *));
		if (!id) {
			fprintf(stderr, "Memory allocation fail\n");
			exit(1);
		}

		temp = trie->word_files;

		for (int i = 0; i < count; i++) {
			id[i] = temp->file_node->id;
			temp = temp->next;
		}

		/* Sort the ids alphabetically (selection sort) */
		for (int i = 0; i < count - 1; i++)
			for (int j = i + 1; j < count; j++)
				if (strcmp(id[i], id[j]) > 0) {
					aux = id[i];
					id[i] = id[j];
					id[j] = aux;
				}

		fprintf(file_output, "%s %d", word, count);

		for (int i = 0; i < count; i++) {
			fprintf(file_output, " %s", id[i]);
		}

		fprintf(file_output, "\n");

		free(id);
	}

	/* Visit all children recursively in alphabetical order (a -> z) */
	for (int i = 0; i < 26; i++) {
		if (trie->next_arr[i]) {
			word[depth] = 'a' + i;
			trie_print(trie->next_arr[i], word, depth + 1, file_output);
		}
	}
}

/* Finds and returns the trie node that corresponds to the given prefix */
PTrie_node trie_find_node(PTrie_node trie, char *prefix)
{
	PTrie_node temp = NULL;
	temp = trie;
	int index = 0, len = strlen(prefix);

	if (!prefix)
		return NULL;

		/*
		 * Descend the trie letter by letter, following the prefix
		 */
	for (int i = 0; i < len; i++) {
		index = prefix[i] - 'a';

		/* The prefix is not in the trie */
		if (!temp->next_arr[index])
			return NULL;

		temp = temp->next_arr[index];
	}

	return temp;
}

/*
 * Recursively frees the whole trie: first the file list, then the children,
 * then the node itself
 */
void trie_free(PTrie_node trie)
{
	refList temp = NULL;

	if (!trie)
		return;

	/* Free the current node's reference list */
	while (trie->word_files) {
		temp = trie->word_files;
		trie->word_files = trie->word_files->next;
		free(temp);
	}

	/* Recursively free every child */
	for (int i = 0; i < 26; i++) {
		trie_free(trie->next_arr[i]);
	}

	free(trie);
}
