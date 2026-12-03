// list/list.c
//
// <Jasmine Smith>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"
struct node *insertFirstU(struct node *head, int socket, char *username) {
   struct node *n = calloc(1, sizeof(struct node));
   if (n == NULL) return head;
   n->socket = socket;
   strncpy(n->username, username, NAME_LEN - 1);
   n->next = head;
   return n;
}

struct node *findUserByName(struct node *head, const char *name) {
   for (; head != NULL; head = head->next)
      if (strcmp(head->username, name) == 0) return head;
   return NULL;
}

struct node *findU(struct node *head, char *username) {
   return findUserByName(head, username);
}

struct node *findUserBySocket(struct node *head, int socket) {
   for (; head != NULL; head = head->next)
      if (head->socket == socket) return head;
   return NULL;
}

struct node *removeUser(struct node *head, int socket) {
   struct node *cur = head, *prev = NULL;
   while (cur != NULL && cur->socket != socket) { prev = cur; cur = cur->next; }
   if (cur == NULL) return head;
   if (prev == NULL) head = cur->next; else prev->next = cur->next;
   free(cur);
   return head;
}

void freeUsers(struct node *head) {
   while (head != NULL) { struct node *t = head->next; free(head); head = t; }
}

struct room *createRoom(struct room *head, const char *name) {
   struct room *r = calloc(1, sizeof(struct room));
   if (r == NULL) return head;
   strncpy(r->name, name, NAME_LEN - 1);
   r->next = head;
   return r;
}

struct room *findRoom(struct room *head, const char *name) {
   for (; head != NULL; head = head->next)
      if (strcmp(head->name, name) == 0) return head;
   return NULL;
}

int isMember(struct room *r, int socket) {
   for (struct member *m = r->members; m != NULL; m = m->next)
      if (m->socket == socket) return 1;
   return 0;
}

int addMember(struct room *r, int socket) {
   if (isMember(r, socket)) return -1;
   struct member *m = calloc(1, sizeof(struct member));
   if (m == NULL) return -1;
   m->socket = socket;
   m->next = r->members;
   r->members = m;
   return 0;
}

int removeMember(struct room *r, int socket) {
   struct member *cur = r->members, *prev = NULL;
   while (cur != NULL && cur->socket != socket) { prev = cur; cur = cur->next; }
   if (cur == NULL) return -1;
   if (prev == NULL) r->members = cur->next; else prev->next = cur->next;
   free(cur);
   return 0;
}

int sharesRoom(struct room *head, int s1, int s2) {
   for (; head != NULL; head = head->next)
      if (isMember(head, s1) && isMember(head, s2)) return 1;
   return 0;
}

void removeSocketFromAllRooms(struct room *head, int socket) {
   for (; head != NULL; head = head->next) removeMember(head, socket);
}

void freeRooms(struct room *head) {
   while (head != NULL) {
      struct room *t = head->next;
      struct member *m = head->members;
      while (m != NULL) { struct member *mt = m->next; free(m); m = mt; }
      free(head);
      head = t;
   }
}
int isDM(struct dm *head, int a, int b) {
   for (; head != NULL; head = head->next)
      if ((head->a == a && head->b == b) || (head->a == b && head->b == a)) return 1;
   return 0;
}

struct dm *addDM(struct dm *head, int a, int b) {
   if (isDM(head, a, b)) return head;
   struct dm *d = calloc(1, sizeof(struct dm));
   if (d == NULL) return head;
   d->a = a; d->b = b; d->next = head;
   return d;
}

struct dm *removeDM(struct dm *head, int a, int b) {
   struct dm *cur = head, *prev = NULL;
   while (cur != NULL && !((cur->a == a && cur->b == b) || (cur->a == b && cur->b == a))) {
      prev = cur; cur = cur->next;
   }
   if (cur == NULL) return head;
   if (prev == NULL) head = cur->next; else prev->next = cur->next;
   free(cur);
   return head;
}

struct dm *removeAllDMs(struct dm *head, int socket) {
   struct dm *cur = head, *prev = NULL;
   while (cur != NULL) {
      struct dm *next = cur->next;
      if (cur->a == socket || cur->b == socket) {
         if (prev == NULL) head = next; else prev->next = next;
         free(cur);
      } else prev = cur;
      cur = next;
   }
   return head;
}

void freeDMs(struct dm *head) {
   while (head != NULL) { struct dm *t = head->next; free(head); head = t; }
}
