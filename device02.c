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
#include <time.h> 

extern int errno;

int port = 1111; 

char firmware_ver[10] = "v1.2";
int is_on = 0;          
char color[20] = "White";
int brightness = 80;
char used_command[2048]="";
time_t now;
struct tm *t=NULL;

struct DEVICE{
    char * device_type;
    char * device_id;
    char * token;
    char * family_id;
} device;

void update_time() {
    now = time(NULL);
    t = localtime(&now);
}

void send_response(int sd, char* text) {
    ssize_t len = strlen(text);
    if(write(sd, &len, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }
    if(write(sd, text, len)<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }
}

void read_payload(int sd, char* buffer, int max_len) {
    ssize_t len;
    if(read(sd, &len, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la read \n");
        return ;
    }
    if (len >= max_len) len = max_len - 1;
    if(read(sd, buffer, len)<=0){
        perror("[DEVICE] Eroare la read \n");
        return ;
    }
    buffer[len] = '\0';
}

void handle_command_2(int sd){
    char command_response[2048] = "";

    snprintf(command_response, sizeof(command_response),
        "TYPE:%s\n"
        "ID:%s\n"
        "FIRMWARE:%s\n"
        "STATE:%s\n"
        "COLOR:%s\n"
        "BRIGHTNESS:%d%% \n", 
        device.device_type, device.device_id, firmware_ver, 
        is_on ? "ON" : "OFF", color, brightness);

    send_response(sd, command_response);
}

void handle_command_3(int sd){
    char command[100] = "";
    char command_response[1024] = "";
    char time[10];
    
    char message[200];
    snprintf(message, sizeof(message),
    "Available commands:\n"
    "1. TURN_ON \n"
    "2. TURN_OFF \n"
    "3. SET_COLOR <Red/Blue/Green> \n"
    "4. SET_BRIGHTNESS <0-100>\n");

    ssize_t mbytes = strlen(message);
    if(write(sd, &mbytes, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    if(write(sd, message, mbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    read_payload(sd, command, sizeof(command));



    if(strcmp(command, "TURN_ON") == 0){
        update_time();
        is_on = 1;

        snprintf(command_response, sizeof(command_response), "OK Light turned ON\n");
        snprintf(time,sizeof(time),"[%d:%d] ",t->tm_hour,t->tm_min);
        
        strcat(used_command,time);
        strcat(used_command,command);
        strcat(used_command,"\n");
    } 
    else if(strcmp(command, "TURN_OFF") == 0){
        update_time();
        is_on = 0;
        
        snprintf(command_response, sizeof(command_response), "OK Light turned OFF\n");
        snprintf(time,sizeof(time),"[%d:%d] ",t->tm_hour,t->tm_min);

        strcat(used_command,time);
        strcat(used_command,command);
        strcat(used_command,"\n");
    } 
    else if(strstr(command, "SET_COLOR")) {
        char cpy_command[100];
        strcpy(cpy_command,command);
        char *p = strtok(command, " "); 
        p = strtok(NULL, " ");         
        if(p) {
            update_time();
            strncpy(color, p, 19);

            snprintf(command_response, sizeof(command_response), "OK Color set to %s \n", color);
            snprintf(time,sizeof(time),"[%d:%d] ",t->tm_hour,t->tm_min);

            strcat(used_command,time);
            strcat(used_command,cpy_command);
            strcat(used_command,"\n");
        } else {
            strcpy(command_response, "ERR Missing color value \n");
        }
    }
    else if(strstr(command, "SET_BRIGHTNESS")) {
        char cpy_command[100];
        strcpy(cpy_command,command);
        char *p = strtok(command, " "); 
        p = strtok(NULL, " ");         
        if(p) {
            update_time();
            brightness = atoi(p);
            snprintf(command_response, sizeof(command_response), "OK Brightness set to %d%% \n", brightness);
            snprintf(time,sizeof(time),"[%d:%d] ",t->tm_hour,t->tm_min);

            strcat(used_command,time);
            strcat(used_command,cpy_command);
            strcat(used_command,"\n");
        } else {
            strcpy(command_response, "ERR Missing brightness value \n");
        }
    } 
    else {
        strcpy(command_response, "ERR Unknown specific command \n");
    }

    send_response(sd, command_response);
}

void handle_command_4(int sd){
    
    char command[100] = "";
    char command_response[1024] = "";
    
    char message[100];
    snprintf(message,sizeof(message),
    "Available commands:\n"
    "1. SET_IP=<ip> \n"
    "2. SET_PORT=<port>");

    ssize_t mbytes = strlen(message);
    if(write(sd, &mbytes, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    if(write(sd, message, mbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    read_payload(sd, command, sizeof(command));

    if(strstr(command, "SET_IP=")){
        char *val = strchr(command, '='); 
        if(val) {
            snprintf(command_response, sizeof(command_response), 
                "CONFIG_STATUS=SUCCESS\nNEW_IP=%s (Simulated - reboot needed)", val+1);
        }
    }
    else if(strstr(command, "SET_PORT=")){
        char *val = strchr(command, '=');
        if(val) {
             snprintf(command_response, sizeof(command_response), 
                "CONFIG_STATUS=SUCCESS\nNEW_PORT=%s (Simulated)", val+1);
        }
    } else {
        strcpy(command_response, "ERR Invalid Config Command");
    }

    send_response(sd, command_response);
}

void handle_command_5(int sd){
    
    char command_response[1024] = "";
    
    snprintf(command_response, sizeof(command_response), 
             "STATUS: Update started... Please wait 3 seconds...");
    send_response(sd, command_response);
    
    sleep(3); 
    
    strcpy(firmware_ver, "v2.0");
    
    snprintf(command_response, sizeof(command_response), 
             "UPDATE_SUCCESS: Firmware updated to %s. Device rebooted.", firmware_ver);

    send_response(sd, command_response);
}

void handle_command_6(int sd){
    
    char command_response[2048] = ""; 
    
    snprintf(command_response, sizeof(command_response),
        "DATA_LOG_START\n"
        "%s\n"
        "DATA_LOG_END\n",used_command);

    send_response(sd, command_response);
}

int main (int argc, char *argv[])
{

    now = time(NULL);
    t = localtime(&now);

    int sd;
    struct sockaddr_in server;

    
    device.device_type = "SMART_LIGHT";
    device.device_id = "LIGHT_001";
    device.token = "tok_light_ab12";
    device.family_id="TOMA";

    if ((sd = socket (AF_INET, SOCK_STREAM, 0)) == -1){
        perror ("[client] Eroare la socket().\n");
        return errno;
    }

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("10.100.0.30"); 
    server.sin_port = htons (port);

    if (connect (sd, (struct sockaddr *) &server,sizeof (struct sockaddr)) == -1){
        perror ("[client] Eroare la connect().\n");
        return errno;
    }

    printf("[DEVICE] %s connected to server.\n", device.device_id);

    char type[]="DEVICE";
    ssize_t tpbytes = strlen(type);
    ssize_t tbytes = strlen(device.device_type);
    ssize_t idbytes = strlen(device.device_id);
    ssize_t tkbytes = strlen(device.token);
    ssize_t fbytes = strlen(device.family_id);
    
    if(write(sd, &tpbytes, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd, type, tpbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd, &tbytes, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd, device.device_type, tbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd, &idbytes, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd, device.device_id, idbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd, &tkbytes, sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }
    
    if(write(sd, device.token, tkbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd,&fbytes,sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    if(write(sd,device.family_id,fbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return 0;
    }

    while(1){
        char command_code[10];
        ssize_t len;

        int read_ret = read(sd, &len, sizeof(ssize_t));
        if (read_ret <= 0) {
            printf("[DEVICE] Server disconnected.\n");
            break; 
        }
        
        if(read(sd, command_code, len)<=0){
        perror("[DEVICE] Eroare la read \n");
        return 0;
    }
        command_code[len] = '\0';

        printf("[DEVICE] Received Command Code: %s\n", command_code);

        if(strcmp(command_code, "2") == 0) handle_command_2(sd);
        else if(strcmp(command_code, "3") == 0) handle_command_3(sd);
        else if(strcmp(command_code, "4") == 0) handle_command_4(sd);
        else if(strcmp(command_code, "5") == 0) handle_command_5(sd);
        else if(strcmp(command_code, "6") == 0) handle_command_6(sd);
    }
    
    close(sd);
    return 0;
}