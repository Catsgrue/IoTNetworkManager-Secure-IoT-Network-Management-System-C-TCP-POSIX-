#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <ctype.h>
#include "db.h"

#define PORT 1111

typedef enum {
  CLIENT_UNKNOWN = 0,
  CLIENT_USER    = 1,
  CLIENT_DEVICE  = 2
} ClientType;

ClientType client_type[FD_SETSIZE];

typedef struct {
    char device_type[100];
    char device_id[100];
    char token[100];
    char family_id[100];
    int fd;
} DEVICE;

typedef struct{
  char username[100];
  char password[100];
  char family_id[100];
  int fd;
}USER;

DEVICE devices[FD_SETSIZE-1];
USER users[FD_SETSIZE-1];
int dcount=0;
int ucount=0;


extern int errno;		

char * conv_addr (struct sockaddr_in address)
{
  static char str[25];
  char port[7];

  strcpy (str, inet_ntoa (address.sin_addr));	

  bzero (port, 7);
  sprintf (port, ":%d", ntohs (address.sin_port));	
  strcat (str, port);
  return (str);
}

int handleUser(int fd)
{
  ssize_t ubytes, pbytes, bytes;
  char response[1024]="";
  char username[100]="";
  char password[100]="";
  int return_result;

  while(1) {
      
    
      if(read(fd, &ubytes, sizeof(ssize_t)) <= 0){
        perror("Eroare la read \n");
        return 0;
      }
      if(read(fd, username, ubytes) <= 0){
        perror("Eroare la read \n");
        return 0;
      }
      username[ubytes] = '\0';

    
      if(read(fd, &pbytes, sizeof(ssize_t)) <= 0){
        perror("Eroare la read \n");
        return 0;
      }
      if(read(fd, password, pbytes) <= 0){
        perror("Eroare la read \n");
        return 0;
      }
      password[pbytes] = '\0';

      return_result = login_user(username, password);


      if(return_result == 0){
        snprintf(response, sizeof(response), "Username or password incorrect!\nTry again (or type 'exit' as username to quit).");
        bytes = strlen(response);

        if(write(fd, &bytes, sizeof(ssize_t)) <= 0){
          perror("Eroare la write \n");
          return 0;
        } 
        if(write(fd, response, bytes) <= 0){
          perror("Eroare la write \n");
          return 0;
        } 
        
        continue; 
      }

      if(return_result == 2){
        snprintf(response, sizeof(response), "You are already logged in!\nTry again.");
        bytes = strlen(response);
        
        if(write(fd, &bytes, sizeof(ssize_t)) <= 0) {
          perror("Eroare la write \n");
          return 0;
        } 
        if(write(fd, response, bytes) <= 0) {
          perror("Eroare la write \n");
          return 0;}

        continue;
      }

      break; 
  }

  strcpy(users[ucount].username, username);
  strcpy(users[ucount].password, password);
  users[ucount].fd = fd;

  char* family_id = user_family_id(username);
  strcpy(users[ucount].family_id, family_id);

  ucount++;

  snprintf(response, sizeof(response),
    "\nWelcome back %s!\n"
    "What would you like to do?\n"
    "1. List connected devices\n"
    "2. View device details\n"
    "3. Send a command to a device\n"
    "4. Configure device network settings\n"
    "5. Update device firmware\n"
    "6. Analyze device data\n"
    "7. Logout\n"
    "8. Exit\n",
    username);

  bytes = strlen(response);
  if(write(fd, &bytes, sizeof(ssize_t)) <= 0){
    perror("[server] Eroare la write \n");
    return 0;
  }

  if(write(fd, response, bytes) <= 0){
    perror("[server] Eroare la write \n");
    return 0;
  }

  return 1; 
}
int handleDevice(int fd){

  char response[1024]="";
  char dtype[100]="";
  char did[100]="";
  char dtoken[100]="";
  char dfamily_id[100]="";

  ssize_t tbytes,idbytes,tkbytes,bytes,fbytes;

  if(read(fd,&tbytes,sizeof(ssize_t))<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }
  if(read(fd,dtype,tbytes)<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  dtype[tbytes]='\0';

  if(read(fd,&idbytes,sizeof(ssize_t))<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  if(read(fd,did,idbytes)<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  did[idbytes]='\0';

  if(read(fd,&tkbytes,sizeof(ssize_t))<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  if(read(fd,dtoken,tkbytes)<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  dtoken[tkbytes]='\0';

  if(read(fd,&fbytes,sizeof(ssize_t))<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  if(read(fd,dfamily_id,fbytes)<=0){
    perror("[server] Eroare la read \n");
    return 0;
  }
  
  int return_result=validate_device_token(did,dtoken);

  if(return_result==0){

    snprintf(response,sizeof(response),"Invalid device!\n");
    bytes=strlen(response);
    if(write(fd,&bytes,sizeof(ssize_t))<=0){
    perror("[server] Eroare la write \n");
    return 0;
  }

    if(write(fd,response,bytes)<=0){
    perror("[server] Eroare la write \n");
    return 0;
  }
    
    return 0;
  }

  strcpy(devices[dcount].device_type,dtype);
  strcpy(devices[dcount].device_id,did);
  strcpy(devices[dcount].token,dtoken);
  strcpy(devices[dcount].family_id,dfamily_id);
  devices[dcount].fd=fd;

  dcount++;

  return 1;
}

int handleCommand(int fd)
{
  char command[4];
  ssize_t cbytes;
  
  if (read(fd, &cbytes, sizeof(ssize_t)) <= 0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  if (cbytes <= 0 || cbytes >= (ssize_t)sizeof(command)){
    return 0;
  } 

  if (read(fd, command, cbytes) <= 0){
    perror("[server] Eroare la read \n");
    return 0;
  }

  command[cbytes] = '\0';

  char response[1024]="";
  ssize_t rbytes;

  char* family_id;
  int i;
  for(i=0;i<ucount;i++){
    if(users[i].fd==fd){
      family_id=user_family_id(users[i].username);
      break;
    }
  }

  if (strcmp(command,"1") == 0) {

    char device_response[1024]="";
    int visible_count=0;

    if(dcount==0){
      snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);  
    }else{
        int i;
        for(i=0;i<dcount;i++){
          if(strcmp(devices[i].family_id,family_id)==0){
            char nr[10];
            sprintf(nr, "%d", visible_count+1);
            strcat(device_response,nr);
            strcat(device_response,". ");
            strcat(device_response,devices[i].device_type);
            strcat(device_response,"\n");
            visible_count++;
          }
        }
        if(visible_count==0){
          snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);
        }else{
          snprintf(response,sizeof(response),"List connected devices:\n%s",device_response);
        }
    } 

    rbytes = strlen(response);
    if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }
    if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

  } else if (strcmp(command,"2") == 0) {
      
    char message[1024];

    char device_response[1024]="";
    int visible_count=0;

    if(dcount==0){
      snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);  
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }else{
      int i;
      for(i=0;i<dcount;i++){
        if(strcmp(devices[i].family_id,family_id)==0){
            char nr[10];
            sprintf(nr, "%d", visible_count+1);
            strcat(device_response,nr);
            strcat(device_response,". ");
            strcat(device_response,devices[i].device_type);
            strcat(device_response,"\n");
            visible_count++;
          }
      }

      if(visible_count==0){
          snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);
          rbytes = strlen(response);
          if(write(fd, &rbytes, sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd, response, rbytes)<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          return 0;
        }

      snprintf(message, sizeof(message),
          "Which device's details would you like to see?\n%s",
          device_response);

      ssize_t mbytes=strlen(message);
      if(write(fd,&mbytes,sizeof(mbytes))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd,message,mbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      char client_resp[10]="";
      ssize_t crbytes;

      if(read(fd,&crbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      if(read(fd,client_resp,crbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }
      client_resp[crbytes]='\0';
      
      int nr_device=atoi(client_resp)-1;

      int fd_device=devices[nr_device].fd;

      char cmd[]="2";
      ssize_t cmdbytes=strlen(cmd);

      if(write(fd_device,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd_device,cmd,cmdbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(read(fd_device,&rbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      if(read(fd_device,response,rbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      response[rbytes]='\0';
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }

  } else if (strcmp(command,"3") == 0) {

    char message[1024];

    char device_response[1024]="";
    int visible_count=0;

    if(dcount==0){
      snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);  
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }else{
      int i;
      for(i=0;i<dcount;i++){
        if(strcmp(devices[i].family_id,family_id)==0){
            char nr[10];
            sprintf(nr, "%d", visible_count+1);
            strcat(device_response,nr);
            strcat(device_response,". ");
            strcat(device_response,devices[i].device_type);
            strcat(device_response,"\n");
            visible_count++;
          }
      }

      if(visible_count==0){
          snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);
          rbytes = strlen(response);
          if(write(fd, &rbytes, sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd, response, rbytes)<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          return 0;
        }

      snprintf(message, sizeof(message),
          "Choose a device:\n%s",
          device_response);

      ssize_t mbytes=strlen(message);
      if(write(fd,&mbytes,sizeof(mbytes))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd,message,mbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      char client_resp[10]="";
      ssize_t crbytes;

      if(read(fd,&crbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      if(read(fd,client_resp,crbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      client_resp[crbytes]='\0';
      
      int nr_device=atoi(client_resp)-1;

      int fd_device=devices[nr_device].fd;

      char cmd[100]="3";
      ssize_t cmdbytes=strlen(cmd);

      if(write(fd_device,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd_device,cmd,cmdbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(read(fd_device,&rbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      if(read(fd_device,response,rbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      response[rbytes]='\0';
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      strcpy(cmd,"");
      cmdbytes=0;

      if(read(fd,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      if(read(fd,cmd,cmdbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      cmd[cmdbytes]='\0';

      if(write(fd_device,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd_device,cmd,cmdbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      strcpy(response,"");
      rbytes=0;

      if(read(fd_device,&rbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      if(read(fd_device,response,rbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

      response[rbytes]='\0';
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }

  } else if (strcmp(command,"4") == 0) {

    char message[1024];
    char device_response[1024]="";
    int i;
    char *role;
    int visible_count=0;

    for(i=0;i<ucount;i++){
      if(users[i].fd==fd){
        role=user_role(users[i].username);
        break;
      }
    }

    if(strcmp(role,"USER")==0){
          snprintf(response,sizeof(response),"User %s doesn't have ADMIN role",users[i].username);
          rbytes=strlen(response);

          if(write(fd,&rbytes,sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd,response,rbytes)){
            perror("[server] Eroare la write \n");
            return 0;
          }

    }else if(role!=NULL){

        if(dcount==0){
      snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);  
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }else{
      for(i=0;i<dcount;i++){
        if(strcmp(devices[i].family_id,family_id)==0){
            char nr[10];
            sprintf(nr, "%d", visible_count+1);
            strcat(device_response,nr);
            strcat(device_response,". ");
            strcat(device_response,devices[i].device_type);
            strcat(device_response,"\n");
            visible_count++;
          }
      }

      if(visible_count==0){
          snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);
          rbytes = strlen(response);
          if(write(fd, &rbytes, sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd, response, rbytes)<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          return 0;
        }

    snprintf(message, sizeof(message),
         "Choose a device:\n%s",
         device_response);

    ssize_t mbytes=strlen(message);
    if(write(fd,&mbytes,sizeof(mbytes))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd,message,mbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    char client_resp[10]="";
    ssize_t crbytes;

    if(read(fd,&crbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    if(read(fd,client_resp,crbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    client_resp[crbytes]='\0';
    
    int nr_device=atoi(client_resp)-1;

    int fd_device=devices[nr_device].fd;

    char cmd[100]="4";
    ssize_t cmdbytes=strlen(cmd);

    if(write(fd_device,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd_device,cmd,cmdbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(read(fd_device,&rbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }
    if(read(fd_device,response,rbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    response[rbytes]='\0';
    if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    strcpy(cmd,"");
    cmdbytes=0;

    if(read(fd,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    if(read(fd,cmd,cmdbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }
      
    cmd[cmdbytes]='\0';

    if(write(fd_device,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd_device,cmd,cmdbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    strcpy(response,"");
    rbytes=0;

    if(read(fd_device,&rbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    if(read(fd_device,response,rbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    response[rbytes]='\0';
    if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    free(role);

    }

      
    }

  } else if (strcmp(command, "5") == 0) {
    char message[1024];
    char device_response[2048] = ""; 
    char *role;
    int visible_count=0;
    int i;

    for(i=0;i<ucount;i++){
      if(users[i].fd==fd){
        role=user_role(users[i].username);
        break;
      }
    }

    if(strcmp(role,"USER")==0){
          snprintf(response,sizeof(response),"User %s doesn't have ADMIN role",users[i].username);
          rbytes=strlen(response);

          if(write(fd,&rbytes,sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd,response,rbytes)<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

        }else if(role!=NULL){
          
          if(dcount==0){
      snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);  
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }else{
      for(i=0;i<dcount;i++){
        if(strcmp(devices[i].family_id,family_id)==0){
            char nr[10];
            sprintf(nr, "%d", visible_count+1);
            strcat(device_response,nr);
            strcat(device_response,". ");
            strcat(device_response,devices[i].device_type);
            strcat(device_response,"\n");
            visible_count++;
          }
      }

      if(visible_count==0){
          snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);
          rbytes = strlen(response);
          if(write(fd, &rbytes, sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd, response, rbytes)<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          return 0;
        }

    snprintf(message, sizeof(message),
             "Choose device to update:\n%s",
             device_response);

    ssize_t mbytes = strlen(message);
    if(write(fd, &mbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd, message, mbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    char client_resp[10] = "";
    ssize_t crbytes;

    if(read(fd, &crbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    if(read(fd, client_resp, crbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    client_resp[crbytes] = '\0';
    
    int nr_device = atoi(client_resp) - 1;

    if (nr_device >= 0 && nr_device < dcount) {
        int fd_device = devices[nr_device].fd;

        char cmd[] = "5";
        ssize_t cmdbytes = strlen(cmd);
        if(write(fd_device, &cmdbytes, sizeof(ssize_t))<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }

        if(write(fd_device, cmd, cmdbytes)<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }              

        char response1[1024];
        ssize_t rbytes1;
        if(read(fd_device, &rbytes1, sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

        if(read(fd_device, response1, rbytes1)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }       
        response1[rbytes1] = '\0';

        if(write(fd, &rbytes1, sizeof(ssize_t))<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }

        if(write(fd, response1, rbytes1)<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }

        char response2[1024];
        ssize_t rbytes2;
        if(read(fd_device, &rbytes2, sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

        if(read(fd_device, response2, rbytes2)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }
        response2[rbytes2] = '\0';

        if(write(fd, &rbytes2, sizeof(ssize_t))<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }

        if(write(fd, response2, rbytes2)<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }

    } else {
        char *err = "Invalid device number.";
        ssize_t err_len = strlen(err);
        if(write(fd, &err_len, sizeof(ssize_t))<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }

        if(write(fd, err, err_len)<=0){
          perror("[server] Eroare la write \n");
          return 0;
        }
    }

    free(role);

    }

  }

} else if (strcmp(command,"6") == 0) {
    char message[1024];

    char device_response[1024]="";
    int visible_count=0;

    if(dcount==0){
      snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);  
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }
    }else{
        int i;
      for(i=0;i<dcount;i++){
        if(strcmp(devices[i].family_id,family_id)==0){
            char nr[10];
            sprintf(nr, "%d", visible_count+1);
            strcat(device_response,nr);
            strcat(device_response,". ");
            strcat(device_response,devices[i].device_type);
            strcat(device_response,"\n");
            visible_count++;
          }
      }

      if(visible_count==0){
          snprintf(response,sizeof(response),"There are no devices online\n %s",device_response);
          rbytes = strlen(response);
          if(write(fd, &rbytes, sizeof(ssize_t))<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          if(write(fd, response, rbytes)<=0){
            perror("[server] Eroare la write \n");
            return 0;
          }

          return 0;
        }

    snprintf(message, sizeof(message),
         "Which device's data would you like to see?\n%s",
         device_response);

    ssize_t mbytes=strlen(message);
    if(write(fd,&mbytes,sizeof(mbytes))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd,message,mbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    char client_resp[10]="";
    ssize_t crbytes;

    if(read(fd,&crbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    if(read(fd,client_resp,crbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }
    client_resp[crbytes]='\0';
    
    int nr_device=atoi(client_resp)-1;

    int fd_device=devices[nr_device].fd;

    char cmd[]="6";
    ssize_t cmdbytes=strlen(cmd);

    if(write(fd_device,&cmdbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd_device,cmd,cmdbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(read(fd_device,&rbytes,sizeof(ssize_t))<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    if(read(fd_device,response,rbytes)<=0){
        perror("[server] Eroare la read \n");
        return 0;
      }

    response[rbytes]='\0';
    if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

    }

      } else if (strcmp(command,"7") == 0) {

      snprintf(response,sizeof(response),"Deconectare user...\n");
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      return 2;
      
  } else if(strcmp(command,"8")==0) {
      snprintf(response,sizeof(response),"Deconectare...\n");
      rbytes = strlen(response);
      if(write(fd, &rbytes, sizeof(ssize_t))<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      if(write(fd, response, rbytes)<=0){
        perror("[server] Eroare la write \n");
        return 0;
      }

      return 0;
  }else{
    snprintf(response,sizeof(response),"ERROR: Unknown command");
  }

  return 1; 
}


int main (){

  init_db();

  struct sockaddr_in server;	
  struct sockaddr_in from;
  fd_set readfds;		
  fd_set actfds;		
  struct timeval tv;		
  int sd, client;		
  int optval=1; 			 
  int fd;			
  int nfds;		
  int len;		

  int i;
  for(i=0;i<FD_SETSIZE;i++){
    client_type[i]=CLIENT_UNKNOWN;
  }

  if ((sd = socket (AF_INET, SOCK_STREAM, 0)) == -1)
    {
      perror ("[server] Eroare la socket().\n");
      return errno;
    }

  
  setsockopt(sd, SOL_SOCKET, SO_REUSEADDR,&optval,sizeof(optval));

  bzero (&server, sizeof (server));
  
  server.sin_family = AF_INET;
  server.sin_addr.s_addr = htonl (INADDR_ANY);
  server.sin_port = htons (PORT);

  
  if (bind (sd, (struct sockaddr *) &server, sizeof (struct sockaddr)) == -1)
    {
      perror ("[server] Eroare la bind().\n");
      return errno;
    }

  
  if (listen (sd, 5) == -1)
    {
      perror ("[server] Eroare la listen().\n");
      return errno;
    }
  

  FD_ZERO (&actfds);		
  FD_SET (sd, &actfds);		

  tv.tv_sec = 1;		
  tv.tv_usec = 0;
  
  
  nfds = sd;

  printf ("[server] Asteptam la portul %d...\n", PORT);
  fflush (stdout);
        
  
  while (1)
  {
      
      bcopy ((char *) &actfds, (char *) &readfds, sizeof (readfds));

      
      if (select (nfds+1, &readfds, NULL, NULL, &tv) < 0)
      {
        perror ("[server] Eroare la select().\n");
        return errno;
      }
      
      if (FD_ISSET (sd, &readfds))
      {
        
        len = sizeof (from);
        bzero (&from, sizeof (from));
      
        client = accept (sd, (struct sockaddr *) &from, &len);
      
        if (client < 0)
          {
            perror ("[server] Eroare la accept().\n");
            continue;
          }

        if (nfds < client)
          nfds = client;
                
        FD_SET (client, &actfds);
        client_type[client]=CLIENT_UNKNOWN;

        printf("[server] S-a conectat clientul cu descriptorul %d, de la adresa %s.\n",client, conv_addr (from));
        fflush (stdout);
      }
    
      for (fd = 0; fd <= nfds; fd++)	
      {
        
        if (fd != sd && FD_ISSET (fd, &readfds))
        {	

          if(client_type[fd]==CLIENT_UNKNOWN){
            char type[10];
            ssize_t tbytes;

            if (read(fd, &tbytes, sizeof(ssize_t)) <= 0) {
              printf("[server] Client %d s-a deconectat înainte de type.\n", fd);
              close(fd);
              FD_CLR(fd, &actfds);
              client_type[fd] = CLIENT_UNKNOWN;
              continue;
          }

          if (read(fd, type, tbytes) <= 0) {
              printf("[server] Eroare la citirea type pentru client %d.\n", fd);
              close(fd);
              FD_CLR(fd, &actfds);
              client_type[fd] = CLIENT_UNKNOWN;
              continue;
          }

          type[tbytes] = '\0';

          if(strcmp(type,"USER")==0){
              int r=handleUser(fd);

              if(r<=0){
                printf ("[server] S-a deconectat clientul cu descriptorul %d.\n",fd);
                fflush (stdout);
                close (fd);		
                FD_CLR (fd, &actfds);
                client_type[fd]=CLIENT_UNKNOWN;
              }
              else{
                client_type[fd]=CLIENT_USER;
              }
          } else if(strcmp(type,"DEVICE")==0){
              int d=handleDevice(fd); 
              
              if(d<=0){
                printf ("[server] S-a deconectat dispozitivul cu descriptorul %d.\n",fd);
                fflush (stdout);
                close (fd);		
                FD_CLR (fd, &actfds);
                client_type[fd]=CLIENT_UNKNOWN;
              }
              else{
                client_type[fd]=CLIENT_DEVICE;
              }
            } else {
              printf("[server] Tip necunoscut pentru clientul %d: %s\n", fd, type);
              close(fd);
              FD_CLR(fd, &actfds);
              client_type[fd] = CLIENT_UNKNOWN;
            }
          }
          else if(client_type[fd]==CLIENT_USER){
          int r = handleCommand(fd);
                if (r <= 0) {

                int i;
                for(i=0;i<ucount;i++){
                  if(users[i].fd==fd){
                    logout_user(users[i].username);
                    break;
                  }
                }

                printf ("[server] S-a deconectat clientul cu descriptorul %d.\n", fd);
                fflush (stdout);
                close (fd);
                FD_CLR (fd, &actfds);
                client_type[fd] = CLIENT_UNKNOWN;
              }else if(r==2){

                int i;
                for(i=0;i<ucount;i++){
                  if(users[i].fd==fd){
                    logout_user(users[i].username);
                    break;
                  }
                }

                r=handleUser(fd);

              }
          }
        }	
      }				
  }
}				
