#include "server.h"


// USE THESE LOCKS AND COUNTER TO SYNCHRONIZE
extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;

extern char *server_MOTD;


/*
 *Main thread for each client.  Receives all messages
 *and passes the data off to the correct function.  Receives
 *a pointer to the file descriptor for the socket the thread
 *should listen on
 */

 static void read_lock(void){
    pthread_mutex_lock(&mutex);
    numReaders++;
    if (numReaders == 1) pthread_mutex_lock(&rw_lock);
    pthread_mutex_unlock(&mutex);

 }

 static void read_unlock(void){
    pthread_mutex_lock(&mutex);
    numReaders--;
    if (numReaders == 0) pthread_mutex_unlock(&rw_lock);
    pthread_mutex_unlock(&mutex);

 }

 static void write_lock(void){
  pthread_mutex_lock(&rw_lock);
 }
 static void write_unlock(void){
  pthread_mutex_unlock(&rw_lock);
 }

 static void append(char *buf, size_t size, const char *fmt, ...) {
   size_t len = strlen(buf);
   if (len >= size - 1) return;
   va_list ap;
   va_start(ap, fmt);
   vsnprintf(buf + len, size - len, fmt, ap);
   va_end(ap);
  }

  static void reply(int client, const char *msg) {
    char out[MAXBUFF + 16];
    snprintf(out, sizeof(out), "%s\nchat>", msg);
    send(client, out, strlen(out), MSG_NOSIGNAL);
  }

char *trimwhitespace(char *str)
{
  char *end;

  // Trim leading space
  while(isspace((unsigned char)*str)) str++;

  if(*str == 0)  // All spaces?
    return str;

  // Trim trailing space
  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  // Write new null terminator character
  end[1] = '\0';

  return str;
}

static void remove_client(int client){
  write_lock();
  removeSocketFromAllRooms(rooms_head, client);
  dms_head = removeAllDMs(dms_head,client);
  head = removeUser(head, client);
  write_unlock();
  close(client);
}

void *client_receive(void *ptr) {
   int client = *(int *) ptr;  // socket

   free(ptr);
  
   int received;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];  //data buffer of 2K  
   char out[MAXBUFF];  //data temp buffer of 1K  
   char cmd[MAXBUFF], username[NAME_LEN];
   char *arguments[80];
   char *saveptr;

    
   send(client  , server_MOTD , strlen(server_MOTD) , MSG_NOSIGNAL); // Send Welcome Message of the Day.

   // Creating the guest user name
  
   sprintf(username,"guest%d", client);
   write_lock();
   head = insertFirstU(head, client , username);
   struct room *lobby = findRoom(rooms_head, DEFAULT_ROOM);
   if (lobby != NULL) addMember(lobby, client);
   write_unlock();
   
   // Add the GUEST to the DEFAULT ROOM (i.e. Lobby)

   while (1) {
      
      received = read(client, buffer, MAXBUFF - 1);
      if ((received <= 0)) break;
      
            buffer[received] = '\0'; 
            strcpy(cmd, buffer);  
            strcpy(sbuffer, buffer);
            strcpy(sbuffer, trimwhitespace(sbuffer));
         
            /////////////////////////////////////////////////////
            // we got some data from a client

            // 1. Tokenize the input in buf (split it on whitespace)

            // get the first token 
             int argc = 0;
             char *tok = strtok_r(cmd, delimiters, &saveptr);
            // walk through other tokens 
             while( tok != NULL && argc < 79 ) {
                arguments[argc++] = tok; 
                tok = strtok_r(NULL, delimiters, &saveptr);
             } 
             arguments[argc] = NULL;

             if(argc == 0) { reply(client, ""); continue;}

             const char *c = arguments[0];
             const char *arg = (argc > 1) ? arguments[1] : NULL;
             out[0] = '\0';

             // Arg[0] = command
             // Arg[1] = user or room
             
             /////////////////////////////////////////////////////
             // 2. Execute command: TODO


            if(strcmp(arguments[0], "create") == 0)
            {
              
               // perform the operations to create room arg[1]
               if (arg == NULL) append(out, sizeof(out), "Usage: create <room>");
               else if (strlen(arg) >= NAME_LEN) append(out, sizeof(out), "Room name too long");
               else{
                write_lock();
                if (findRoom(rooms_head, arg) != NULL)
                  append(out, sizeof(out), "Room '%s' already exists", arg);
                else{
                  rooms_head = createRoom(rooms_head, arg);
                  append(out, sizeof(out), "Room '%s' created", arg);
                }
                 write_unlock();
               }
               reply(client, out);
              
              
               
            }
            else if (strcmp(arguments[0], "join") == 0)
            {
               printf("join room: %s\n", arguments[1]);  

               // perform the operations to join room arg[1]
               if (arg == NULL) append(out, sizeof(out), "Usage: join <room>");
               else{
                write_lock();
                struct room *r = findRoom(rooms_head, arg);
                if (r == NULL) append(out, sizeof(out), "No such room '%s'", arg);
                else if (addMember(r, client) == -1)
                  append(out, sizeof(out), "You are already in '%s'", arg);
                else append(out, sizeof(out), "Joined room '%s'", arg);
                write_unlock();
               }
               reply(client, out);
              
               
            }
            else if (strcmp(arguments[0], "leave") == 0)
            {
               printf("leave room: %s\n", arguments[1]); 

               // perform the operations to leave room arg[1]
               if (arg == NULL) append(out, sizeof(out), "Usage: leave <room>");
               else{
                write_lock();
                struct room *r = findRoom(rooms_head, arg);
                if (r == NULL) append(out, sizeof(out), "No such room '%s'", arg);
                else if (removeMember(r, client) == -1)
                  append(out, sizeof(out), "You are not in '%s'", arg);
                else append(out, sizeof(out), "Left room '%s'", arg);
                write_unlock();
               }
               reply(client, out);

               
            } 
            else if (strcmp(arguments[0], "connect") == 0)
            {
               printf("connect to user: %s \n", arguments[1]);

               // perform the operations to connect user with socket = client from arg[1]
               if (arg == NULL) append(out, sizeof(out), "Usage: connect <user>");
               else{
                write_lock();
                struct node *other = findUserByName(head, arg);
                if (other == NULL) append(out, sizeof(out), "No such user '%s'", arg);
                else if (other->socket == client)
                  append(out, sizeof(out), "You can't connect to yourself");
                else if (isDM(dms_head, client, other->socket))
                  append(out, sizeof(out), "Already connected to '%s'", arg);
                else {
                  dms_head = addDM(dms_head, client, other->socket);
                  append(out, sizeof(out), "Connected to '%s'", arg);
                }
                  write_unlock();
               }
               reply(client, out);

               sprintf(buffer, "\nchat>");
               send(client , buffer , strlen(buffer) , 0 ); // send back to client
            }
            else if (strcmp(arguments[0], "disconnect") == 0)
            {             
               printf("disconnect from user: %s\n", arguments[1]);
               
               // perform the operations to disconnect user with socket = client from arg[1]
                if (arg == NULL) append(out, sizeof(out), "Usage: disconnect <user>");
               else{
                write_lock();
                struct node *other = findUserByName(head, arg);
                if (other == NULL) append(out, sizeof(out), "No such user '%s'", arg);
                else if (!isDM(dms_head, client, other->socket))
                  append(out, sizeof(out), "You are not connected to '%s'", arg);
                else {
                  dms_head = removeDM(dms_head, client, other->socket);
                  append(out, sizeof(out), "Disconnected from '%s'", arg);
                }
                  write_unlock();
               }
               reply(client, out);
               sprintf(buffer, "\nchat>");
               send(client , buffer , strlen(buffer) , 0 ); // send back to client
            }                  
            else if (strcmp(arguments[0], "rooms") == 0)
            {
                printf("List all the rooms\n");
              
                // must add put list of users into buffer to send to client
                read_lock();
                append(out, sizeof(out), "Rooms:");
                for (struct room *r = rooms_head; r != NULL; r = r->next)
                  append(out, sizeof(out), "\n %s", r->name);
                read_unlock();
                reply(client, out);
       
                
            }   
            else if (strcmp(arguments[0], "users") == 0)
            {
                printf("List all the users\n");
              
                // must add put list of users into buffer to send to client
                read_lock();
                append(out, sizeof(out), "Users:");
                for (struct node *u = head; u != NULL; u = u->next)
                  append(out, sizeof(out), "\n %s%s", u->username, u->socket == client ? " (you)" : "");
                read_unlock();
                reply(client, out);
                
                
            }                           
            else if (strcmp(arguments[0], "login") == 0)
            {
                
                //rename their guestID to username. Make sure any room or DMs have the updated username.
                if (arg == NULL) append(out, sizeof(out), "Usage: login <username>");
                else if (strlen(arg) >= NAME_LEN) append(out, sizeof(out), "Username too long");
                else{
                  write_lock();
                  struct node *existing = findUserByName(head, arg);
                  struct node *me = findUserBySocket(head, client);
                  if (existing != NULL && existing != me)
                    append(out, sizeof(out), "Username '%s' is taken", arg);
                  else if (me != NULL){
                    strncpy(me->username, arg, NAME_LEN - 1);
                    me->username[NAME_LEN - 1] = '\0';
                    append(out, sizeof(out), "Logged in as '%s'", arg);
                  }
                  write_unlock();
                }
                reply(client, out);
                sprintf(buffer, "\nchat>");
                send(client , buffer , strlen(buffer) , 0 ); // send back to client
            } 
            else if (strcmp(arguments[0], "help") == 0 )
            {
                reply(client, "login <username> - \"login with username\" \ncreate <room> - \"create a room\" \njoin <room> - \"join a room\" \nleave <room> - \"leave a room\" \nusers - \"list all users\" \nrooms -  \"list all rooms\" \nconnect <user> - \"connect to user\" \nexit - \"exit chat\" \n");

            }
            else if (strcmp(arguments[0], "exit") == 0 || strcmp(arguments[0], "logout") == 0)
            {
    
                //Remove the initiating user from all rooms and direct connections, then close the socket descriptor.
                send(client, "Goodbye!\n", 9, MSG_NOSIGNAL);
                break;
            }                         
            else { 
                 /////////////////////////////////////////////////////////////
                 // 3. sending a message
           
                 // send a message in the following format followed by the promt chat> to the appropriate receipients based on rooms, DMs
                 // ::[userfrom]> <message>
              
                 read_lock();
                 struct node *me = findUserBySocket(head, client);
                 snprintf(out, sizeof(out), "\n::%s> %s\nchat>", me ? me->username : "unknown", sbuffer);
                 for (struct node *u = head; u != NULL; u = u->next){
                  if (u->socket == client) continue;
                  if (sharesRoom(rooms_head, client, u->socket) || isDM(dms_head, client, u->socket))
                    send(u->socket, out, strlen(out), MSG_NOSIGNAL);
                 }
                 read_unlock();
                 send(client, "\nchat>", 6, MSG_NOSIGNAL);
          
            }
 
         memset(buffer, 0, sizeof(1024));
   }
   remove_client(client);
   return NULL;
}