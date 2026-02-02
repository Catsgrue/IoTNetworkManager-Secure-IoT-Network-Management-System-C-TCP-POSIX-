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


char firmware_ver[10] = "v1.0";
int is_armed = 1;       
char sensitivity[10] = "HIGH";

struct DEVICE{
    char * device_type;
    char * device_id;
    char * token;
    char * family_id;
} device;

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
    char command_response[1024] = "";

    snprintf(command_response, sizeof(command_response),
        "TYPE:%s\n"
        "ID:%s\n"
        "FIRMWARE:%s\n"
        "STATUS:%s\n"
        "SENSITIVITY:%s\n"
        "LAST_DETECTION:None\n", 
        device.device_type, device.device_id, firmware_ver, 
        is_armed ? "ARMED" : "DISARMED", sensitivity);

    send_response(sd, command_response);
}

void handle_command_3(int sd){
    char command[100] = "";
    char command_response[1024] = "";
    
    char message[200];
    snprintf(message, sizeof(message),
    "Available commands:\n"
    "1. ARM \n"
    "2. DISARM \n"
    "3. SET_SENSITIVITY <LOW/MED/HIGH>\n");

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

    if(strcmp(command, "ARM") == 0){
        is_armed = 1;
        snprintf(command_response, sizeof(command_response), "OK Security System ARMED\n");
    } 
    else if(strcmp(command, "DISARM") == 0){
        is_armed = 0;
        snprintf(command_response, sizeof(command_response), "OK Security System DISARMED\n");
    } 
    else if(strstr(command, "SET_SENSITIVITY")) {
        char *p = strtok(command, " "); 
        p = strtok(NULL, " ");         
        if(p) {
            strncpy(sensitivity, p, 9);
            snprintf(command_response, sizeof(command_response), "OK Sensitivity set to %s \n", sensitivity);
        } else {
            strcpy(command_response, "ERR Missing value\n");
        }
    } 
    else {
        strcpy(command_response, "ERR Unknown specific command\n");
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
    "2. SET_PORT=<port>\n");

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
                "CONFIG_STATUS=SUCCESS\nNEW_IP=%s (Simulated - reboot needed)\n", val+1);
        }
    }
    else if(strstr(command, "SET_PORT=")){
        char *val = strchr(command, '=');
        if(val) {
             snprintf(command_response, sizeof(command_response), 
                "CONFIG_STATUS=SUCCESS\nNEW_PORT=%s (Simulated)\n", val+1);
        }
    } else {
        strcpy(command_response, "ERR Invalid Config Command\n");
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
             "UPDATE_SUCCESS: Firmware updated to %s. Device rebooted.\n", firmware_ver);

    send_response(sd, command_response);
}

void handle_command_6(int sd){
    char command_response[2048] = ""; 
    
    snprintf(command_response, sizeof(command_response),
        "DATA_LOG_START\n"
        "[02:15] ALERT: Motion Detected (Living Room)\n"
        "[08:00] Info: System Disarmed by User\n"
        "[09:30] Info: System Armed\n"
        "[14:20] ALERT: Motion Detected (Hallway)\n"
        "DATA_LOG_END\n");

    send_response(sd, command_response);
}

int main (int argc, char *argv[])
{
    int sd;
    struct sockaddr_in server;

    device.device_type = "MOTION_SENSOR";
    device.device_id = "MOTION_001";
    device.token = "tok_motion_xx99";
    device.family_id="TUDOR";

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