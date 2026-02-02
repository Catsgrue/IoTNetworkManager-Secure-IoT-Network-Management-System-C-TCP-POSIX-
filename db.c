#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <openssl/sha.h>
#include "db.h"

#define DB_NAME "iot_network.db"

void hash_password(const char* password, char* outputBuffer) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, password, strlen(password));
    SHA256_Final(hash, &sha256);
    int i;
    for(i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(outputBuffer + (i * 2), "%02x", hash[i]);
    }
    outputBuffer[64] = 0;
}

void init_db() {
    sqlite3 *db;
    char *err_msg = 0;
    
    int rc = sqlite3_open(DB_NAME, &db);
    if (rc != SQLITE_OK) {
        printf("Error: %s\n", sqlite3_errmsg(db));
        return;
    }

    char *sql_users = 
        "CREATE TABLE IF NOT EXISTS USERS("
        "ID INTEGER PRIMARY KEY AUTOINCREMENT,"
        "USERNAME TEXT UNIQUE,"
        "PASSWORD_HASH TEXT,"
        "ROLE TEXT,"
        "FAMILY_ID TEXT,"
        "IS_ONLINE INTEGER DEFAULT 0);";

    sqlite3_exec(db, sql_users, 0, 0, &err_msg);

    char *sql_devices = 
        "CREATE TABLE IF NOT EXISTS DEVICES("
        "ID INTEGER PRIMARY KEY AUTOINCREMENT,"
        "DEVICE_ID TEXT UNIQUE,"
        "TOKEN TEXT);";

    sqlite3_exec(db, sql_devices, 0, 0, &err_msg);

    sqlite3_exec(db, "UPDATE USERS SET IS_ONLINE = 0;", 0, 0, 0);

    char hash_admin[65], hash_user[65];
    hash_password("12345", hash_admin);
    hash_password("67890", hash_user);

    char insert_sql[512];
    sprintf(insert_sql, 
        "INSERT OR IGNORE INTO USERS (USERNAME, PASSWORD_HASH, FAMILY_ID, ROLE) VALUES ('Briana', '%s','TUDOR','ADMIN');", 
        hash_admin);
    sqlite3_exec(db, insert_sql, 0, 0, 0);

    sprintf(insert_sql, 
        "INSERT OR IGNORE INTO USERS (USERNAME, PASSWORD_HASH, FAMILY_ID, ROLE) VALUES ('Mihaela', '%s', 'TOMA','USER');", 
        hash_user);
    sqlite3_exec(db, insert_sql, 0, 0, 0);
    
    sqlite3_exec(db, "INSERT OR IGNORE INTO DEVICES (DEVICE_ID, TOKEN) VALUES ('TEMP_001', 'tok_temp_9f3a');", 0,0,0);
    sqlite3_exec(db, "INSERT OR IGNORE INTO DEVICES (DEVICE_ID, TOKEN) VALUES ('LIGHT_001', 'tok_light_ab12');", 0,0,0);
    sqlite3_exec(db, "INSERT OR IGNORE INTO DEVICES (DEVICE_ID, TOKEN) VALUES ('MOTION_001', 'tok_motion_xx99');", 0,0,0);

    sqlite3_close(db);
}

int login_user(char* username, char* password) {
    sqlite3 *db;
    sqlite3_stmt *stmt;
    int result=0;
    char *err_msg=0;
    
    char hash[65];
    hash_password(password, hash);

    if(sqlite3_open(DB_NAME, &db)!=SQLITE_OK){
        return result;
    }
    
    const char *sql = "SELECT IS_ONLINE FROM USERS WHERE USERNAME=? AND PASSWORD_HASH=?;";
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, hash, -1, SQLITE_STATIC); 

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            int is_online = sqlite3_column_int(stmt, 0);
            
            if (is_online == 1) {
                result=2;
            } else {
                char update_sql[256];
                sprintf(update_sql, "UPDATE USERS SET IS_ONLINE=1 WHERE USERNAME='%s';", username);

                
                int rc=sqlite3_exec(db, update_sql, 0, 0, &err_msg);
                if(rc!=SQLITE_OK){
                    printf("Error: %s\n", sqlite3_errmsg(db));
                    sqlite3_free(err_msg);
                    result=0;
                }else{
                    result=1;
                }
                
            }
        }else{
            result=0;
        }
    }else{
        printf("Error: %s\n", sqlite3_errmsg(db));
        result=0;
    }
    
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return result; 
}

char* user_role(char *username){
    sqlite3 *db;
    sqlite3_stmt *stmt;
    char *role = NULL;

    if(sqlite3_open(DB_NAME, &db)!=SQLITE_OK){
        return role;
    }

    const char *sql="SELECT ROLE FROM USERS WHERE USERNAME=? ;";
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK){
        sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);

        if (sqlite3_step(stmt) == SQLITE_ROW){
            const char *db_role=(const char*)sqlite3_column_text(stmt,0);
            role = strdup(db_role);
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return role;

}

char* user_family_id(char* username){
    sqlite3 *db;
    sqlite3_stmt *stmt;
    char *family_id = NULL;

    if(sqlite3_open(DB_NAME, &db)!=SQLITE_OK){
        return family_id;
    }

    const char *sql="SELECT FAMILY_ID FROM USERS WHERE USERNAME=? ;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK){
        sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);

        if (sqlite3_step(stmt) == SQLITE_ROW){
            const char *db_family_id=(const char*)sqlite3_column_text(stmt,0);
            family_id = strdup(db_family_id);
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return family_id;
}

void logout_user(char* username) {
    sqlite3 *db;
    if(sqlite3_open(DB_NAME, &db)!=SQLITE_OK){
        return ;
    }

    char sql[256];
    sprintf(sql, "UPDATE USERS SET IS_ONLINE=0 WHERE USERNAME='%s';", username);
    int rc=sqlite3_exec(db, sql, 0, 0, 0);
    if(rc!=SQLITE_OK){
        printf("Error: %s\n", sqlite3_errmsg(db));
    }
    sqlite3_close(db);
}

int validate_device_token(char* device_id, char* token) {
    sqlite3 *db;
    sqlite3_stmt *stmt;
    int result = 0;

    if(sqlite3_open(DB_NAME, &db)!=SQLITE_OK){
        return result;
    }

    const char *sql = "SELECT ID FROM DEVICES WHERE DEVICE_ID=? AND TOKEN=?;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, 0) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, device_id, -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, token, -1, SQLITE_STATIC);
        
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            result = 1; 
        }
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return result;
}