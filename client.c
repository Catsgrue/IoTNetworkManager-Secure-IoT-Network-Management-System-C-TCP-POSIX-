#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/time.h> 

extern int errno;

int port;

int main (int argc, char *argv[])
{
    int sd;         
    struct sockaddr_in server;  
    char response[1024]=""; 
    
    ssize_t ubytes,pbytes,bytes;
    char username[100]="";
    char password[100]="";
        
    if (argc != 3){
        printf ("[client] Sintaxa: %s <adresa_server> <port>\n", argv[0]);
        return -1;
    }

    port = atoi (argv[2]);

    if ((sd = socket (AF_INET, SOCK_STREAM, 0)) == -1){
        perror ("[client] Eroare la socket().\n");
        return errno;
    }
    
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(argv[1]);
    server.sin_port = htons (port);
    
    if (connect (sd, (struct sockaddr *) &server,sizeof (struct sockaddr)) == -1){
        perror ("[client]Eroare la connect().\n");
        return errno;
    }
    
    char type[]="USER";
    ssize_t tbytes=strlen(type);

    if(write(sd,&tbytes,sizeof(ssize_t))<=0){
        perror("[client] [client] Eroare la write \n");
        return 0;
      }

    if(write(sd,type,tbytes)<=0){
        perror("[client] Eroare la write \n");
        return 0;
      }

    while(1) {
        bzero(username,100);
        printf("[client] Username (or type 'exit' to quit): ");
        fflush(stdout);
        ubytes=read(0,username,100);
        username[ubytes]='\0';
        ubytes=strcspn(username,"\n");
        username[ubytes]='\0';

        
        if(strcmp(username, "exit") == 0 || strcmp(username, "EXIT") == 0) {
            printf("[client] Deconectare...\n");
            close(sd);
            return 0;
        }

        if(write(sd,&ubytes,sizeof(ssize_t))<=0){
            perror("[client] Eroare la write \n");
            break;
        }
        if(write(sd,username,ubytes)<=0){
            perror("[client] Eroare la write \n");
            break;
        }

        bzero(password,100);
        printf("[client] Password: ");
        fflush(stdout);
        pbytes=read(0,password,100);
        password[pbytes]='\0';
        pbytes=strcspn(password,"\n");
        password[pbytes]='\0';

        if(write(sd,&pbytes,sizeof(ssize_t))<=0){
            perror("[client] Eroare la write \n");
            break;
        }
        if(write(sd,password,pbytes)<=0){
            perror("[client] Eroare la write \n");
            break;
        }

        if(read(sd,&bytes,sizeof(ssize_t))<=0){
            perror("[client] Eroare la read sau Server deconectat\n");
            return 0;
        }
        if(read(sd,response,bytes)<=0){
            perror("[client] Eroare la read \n");
            return 0;
        }
        response[bytes]='\0';
        printf("[client] %s\n", response);
        
        if(strstr(response, "Welcome") != NULL) {
            break; 
        }

        
    }
    
    fd_set read_fds; 
    fd_set tmp_fds;  
    int max_fd = sd;

    FD_ZERO(&read_fds);
    FD_SET(0, &read_fds); 
    FD_SET(sd, &read_fds); 

    while(1){
        tmp_fds = read_fds;
        
        if (select(max_fd + 1, &tmp_fds, NULL, NULL, NULL) == -1) {
            perror("[client] Eroare la select().\n");
            break;
        }

        if (FD_ISSET(sd, &tmp_fds)) {
            char command_response[1024];
            ssize_t crbytes;
            ssize_t len_bytes;

            if (read(sd, &len_bytes, sizeof(ssize_t)) <= 0) {
                printf("[client] Serverul s-a deconectat.\n");
                break;
            }

            if (read(sd, command_response, len_bytes) <= 0) {
                 printf("[client] Eroare citire mesaj.\n");
                 break;
            }
            command_response[len_bytes] = '\0';
            
            printf("[client] %s\n", command_response);

        }

        if (FD_ISSET(0, &tmp_fds)) {
            char command[100];
            ssize_t cbytes;

            cbytes = read(0, command, 100);
            if(cbytes <= 0) break;
            
            command[cbytes] = '\0';
            cbytes = strcspn(command, "\n"); 
            command[cbytes] = '\0';

            if (strlen(command) > 0) {
                if(write(sd, &cbytes, sizeof(ssize_t))<=0){
                    perror("[client] Eroare la write \n");
                    return 0;
                }
                if(write(sd, command, cbytes)<=0){
                    perror("[client] Eroare la write \n");
                    return 0;
                }
            }

            if(strcmp(command,"7")==0){
                char message[100];
                ssize_t mbytes;

                if(read(sd,&mbytes,sizeof(ssize_t))<=0){
                    perror("[client] Eroare la read \n");
                    return 0;
                }

                if(read(sd,message,mbytes)<=0){
                    perror("[client] Eroare la read \n");
                    return 0;
                }
                message[mbytes]='\0';

                printf("[client] %s...\n",message);
                fflush(stdout);

                while(1) {
                    bzero(username,100);
                    printf("[client] Username (or type 'exit' to quit): ");
                    fflush(stdout);
                    ubytes=read(0,username,100);
                    username[ubytes]='\0';
                    ubytes=strcspn(username,"\n");
                    username[ubytes]='\0';

                    
                    if(strcmp(username, "exit") == 0 || strcmp(username, "EXIT") == 0) {
                        printf("[client] Deconectare...\n");
                        close(sd);
                        return 0;
                    }

                    if(write(sd,&ubytes,sizeof(ssize_t))<=0){
                        perror("[client] Eroare la write \n");
                        break;
                    }
                    if(write(sd,username,ubytes)<=0){
                        perror("[client] Eroare la write \n");
                        break;
                    }

                    bzero(password,100);
                    printf("[client] Password: ");
                    fflush(stdout);
                    pbytes=read(0,password,100);
                    password[pbytes]='\0';
                    pbytes=strcspn(password,"\n");
                    password[pbytes]='\0';

                    if(write(sd,&pbytes,sizeof(ssize_t))<=0){
                        perror("[client] Eroare la write \n");
                        break;
                    }
                    if(write(sd,password,pbytes)<=0){
                        perror("[client] Eroare la write \n");
                        break;
                    }

                    if(read(sd,&bytes,sizeof(ssize_t))<=0){
                        perror("[client] Eroare la read sau Server deconectat\n");
                        return 0;
                    }
                    if(read(sd,response,bytes)<=0){
                        perror("[client] Eroare la read \n");
                        return 0;
                    }
                    response[bytes]='\0';
                    printf("[client] %s\n", response);
                    
                    if(strstr(response, "Welcome") != NULL) {
                        break; 
                    }

                    
                }

            }

            if(strcmp(command, "8") == 0){
                
                char message[100];
                ssize_t mbytes;

                if(read(sd,&mbytes,sizeof(ssize_t))<=0){
                    perror("[client] Eroare la read \n");
                    return 0;
                }

                if(read(sd,message,mbytes)<=0){
                    perror("[client] Eroare la read \n");
                    return 0;
                }
                message[mbytes]='\0';

                printf("[client] %s...\n",message);

                break;
            }
        }
    }

    close (sd);
    return 0;
}