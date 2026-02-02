#ifndef DB_H
#define DB_H

void init_db();

int login_user(char* username, char* password);

void logout_user(char* username);

char* user_role(char* username);

char* user_family_id(char* username);

int validate_device_token(char* device_id, char* token);

#endif