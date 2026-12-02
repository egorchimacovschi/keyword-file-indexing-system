/*
 * list.h - Doubly linked list of indexed files
 */
#ifndef LIST_H
#define LIST_H

#include "struct.h"

DList create_list();
TFileNode list_find(DList list, char *id);
int list_insert(DList list, char *id, int score);
int list_remove(DList list, char *id);
void file_add_keyword(TFileNode file_node, char *keyword);
int file_has_keyword(TFileNode file_node, char *keyword);
int file_remove_keyword(TFileNode file_node, char *keyword);
void list_free(DList list);

#endif
