/*
 * list.c - Doubly linked list of indexed files
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"

/* Creates an empty list and allocates its memory */
DList create_list()
{
	DList new_list = NULL;

	new_list = malloc(sizeof(DoubleList));
	if (!new_list) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	new_list->first = NULL;
	new_list->last = NULL;

	return new_list;
}

/* Looks up a node by id; returns the node if found, NULL otherwise */
TFileNode list_find(DList list, char *id)
{
	if (!list || !list->first) {
		return NULL;
	}

	TFileNode temp = list->first;

	/* Walk the list node by node, comparing ids */
	while (temp) {
		if (!strcmp(temp->id, id)) {
			return temp;
		}

		temp = temp->next;
	}

	return NULL;
}

/* Appends a new node with the given id and score to the end of the list */
int list_insert(DList list, char *id, int score)
{
	TFileNode new_file = NULL;

	if (!list)
		return 0;

	/* Do not insert if the id already exists */
	if (list_find(list, id))
		return 0;

	new_file = malloc(sizeof(FileNode));
	if (!new_file) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	new_file->next = NULL;
	new_file->prev = NULL;
	new_file->id = malloc(strlen(id) + 1);
	strcpy(new_file->id, id);
	new_file->score = score;

	new_file->words_list = NULL;
	new_file->words_num = 0;

	if (!list->first) {
		/* Empty list: the new node becomes both first and last */
		list->first = new_file;
		list->last = new_file;

	} else {
		/* Link the new node after the current last element */
		new_file->prev = list->last;
		new_file->next = list->last->next;
		list->last->next = new_file;
		list->last = new_file;
	}

	return 1;
}

/* Removes the node with the given id from the list and frees its memory */
int list_remove(DList list, char *id)
{
	TFileNode temp = NULL;

	if (!list)
		return 0;

	if (!list_find(list, id))
		return 0;
	else
		temp = list_find(list, id);

	/* Free the id and all the keywords of the node */
	free(temp->id);
	for (int i = 0; i < temp->words_num; i++) {
		free(temp->words_list[i]);
	}
	free(temp->words_list);

	/* Four cases, depending on the node's position in the list: */
	if (!temp->next && !temp->prev) {
		list->last = NULL;
		list->first = NULL;
		free(temp);
	} else if (!temp->prev) {
		list->first = list->first->next;
		list->first->prev = NULL;
		free(temp);
	} else if (!temp->next) {
		list->last = list->last->prev;
		list->last->next = NULL;
		free(temp);
	} else {
		/*
		 * Link the neighbours to each other, skipping the node
		 * being removed
		 */
		temp->prev->next = temp->next;
		temp->next->prev = temp->prev;
		free(temp);
	}

	return 1;
}

/* Adds a new keyword to a file node's keyword list */
void file_add_keyword(TFileNode file_node, char *keyword)
{
	char **temp = NULL;

	/* Grow the keyword array by one and append the new keyword */
	temp = realloc(file_node->words_list, \
		(file_node->words_num + 1) * sizeof(char *));

	if (!temp) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}

	temp[file_node->words_num] = malloc(strlen(keyword) + 1);
	if (!temp[file_node->words_num]) {
		fprintf(stderr, "Memory allocation fail\n");
		exit(1);
	}
	strcpy(temp[file_node->words_num], keyword);
	file_node->words_num++;
	file_node->words_list = temp;
}

/*
 * Checks whether a file node contains a given keyword; returns 1 if so, 0
 * otherwise
 */
int file_has_keyword(TFileNode file_node, char *keyword)
{
	for (int i = 0; i < file_node->words_num; i++) {
		if (!strcmp(file_node->words_list[i], keyword))
			return 1;
	}

	return 0;
}

int file_remove_keyword(TFileNode file_node, char *keyword)
{
	if (!file_node || !file_node->words_num)
		return 0;

	char *temp_string = NULL;
	int new_len = 0;

	for (int i = 0; i < file_node->words_num; i++) {
		if (!strcmp(file_node->words_list[i], keyword)) {
			new_len = file_node->words_num - 1;
			file_node->words_num--;
			temp_string = file_node->words_list[i];
			free(temp_string);
			/*
			 * Move the last element into the removed slot to
			 * fill the gap
			 */
			file_node->words_list[i] = file_node->words_list[new_len];
			return 1;
		}
	}

	return 0;
}

/*
 * Frees the whole list: every node with its id and keywords, then the list
 * structure itself
 */
void list_free(DList list)
{
	if (!list || !list->first)
		return;

	TFileNode temp_iteration = NULL, temp_free = NULL;

	temp_iteration = list->first;
	temp_free = temp_iteration;

	/* Walk the list and free each node before advancing */
	while (temp_iteration) {
		temp_iteration = temp_iteration->next;

		free(temp_free->id);
		for (int i = 0; i < temp_free->words_num; i++)
			free(temp_free->words_list[i]);
		free(temp_free->words_list);
		free(temp_free);

		temp_free = temp_iteration;
	}

	free(list);
}
