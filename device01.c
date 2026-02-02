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
char current_unit[5] = "C";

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
        "CURRENT_TEMP:22.5%s\n"
        "LOCATION:Living Room\n", 
        device.device_type,device.device_id, firmware_ver, current_unit);

    send_response(sd, command_response);
}

void handle_command_3(int sd){
    char command[100] = "";
    char command_response[1024] = "";
    
    char message[100];
    snprintf(message,sizeof(message),
    "Available commands:\n"
    "1. SET_UNIT <F/C> \n"
    "2. SET_REPORT_INTERVAL <seconds>\n");

    ssize_t mbytes;
    mbytes=strlen(message);
    if(write(sd,&mbytes,sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    if(write(sd,message,mbytes)<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    read_payload(sd, command, sizeof(command));

    if(strcmp(command, "SET_UNIT F") == 0){
        strcpy(current_unit, "F");
        snprintf(command_response, sizeof(command_response), "OK Unit changed to Fahrenheit");
    } 
    else if(strcmp(command, "SET_UNIT C") == 0){
        strcpy(current_unit, "C");
        snprintf(command_response, sizeof(command_response), "OK Unit changed to Celsius");
    } 
    else if(strstr(command, "SET_REPORT_INTERVAL")) {

        char *p = strtok(command, " "); 
        p = strtok(NULL, " ");         
        if(p) {
            snprintf(command_response, sizeof(command_response), "OK Reporting every %s seconds", p);
        } else {
            strcpy(command_response, "ERR Missing interval value");
        }
    } 
    else {
        strcpy(command_response, "ERR Unknown specific command");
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

    ssize_t mbytes;
    mbytes=strlen(message);
    if(write(sd,&mbytes,sizeof(ssize_t))<=0){
        perror("[DEVICE] Eroare la write \n");
        return ;
    }

    if(write(sd,message,mbytes)<=0){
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
             "UPDATE_SUCCESS: Firmware updated to %s. Device rebooted.", firmware_ver);

    send_response(sd, command_response);
}

void handle_command_6(int sd){
    char command_response[2048] = ""; 
    
    srand(time(NULL));

    snprintf(command_response, sizeof(command_response),
        "DATA_LOG_START\n"
        "[10:00] Temp: %d.0%s | Battery: 88%%\n"
        "[10:15] Temp: %d.5%s | Battery: 87%%\n"
        "[10:30] Temp: %d.0%s | Battery: 86%%\n"
        "[10:45] Temp: %d.5%s | Battery: 85%%\n"
        "DATA_LOG_END", rand()%30,current_unit,rand()%30, current_unit, rand()%30,current_unit, rand()%30,current_unit);

    send_response(sd, command_response);
}

int main (int argc, char *argv[])
{
    int sd;
    struct sockaddr_in server;

    device.device_type = "TEMP_SENSOR";
    device.device_id = "TEMP_001";
    device.token = "tok_temp_9f3a";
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

        if(strcmp(command_code, "2") == 0){
            handle_command_2(sd);
        }
        else if(strcmp(command_code, "3") == 0){
            handle_command_3(sd);
        }
        else if(strcmp(command_code, "4") == 0){
            handle_command_4(sd);
        }
        else if(strcmp(command_code, "5") == 0){
            handle_command_5(sd);
        }
        else if(strcmp(command_code, "6") == 0){
            handle_command_6(sd);
        }
    }
    
    close(sd);
    return 0;
}