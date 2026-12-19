// #include <sys/mman.h>
// #include <sys/wait.h>
#include <signal.h>
#include <stdlib.h>
#include <fcntl.h>

#include <sys/stat.h>
#include <semaphore.h>
#include <unistd.h>
#include <limits.h>
#include <sys/types.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct Node{
    struct Node *next_job_id;
    struct Node *previous_job_id;
    int job_id;
} Node;

int from_str_to_int(int *result, char *word){
    *result = 0;
    int ptr = 0;

    while (word[ptr]!='\0'){
        if (!(word[ptr] >= '0' && word[ptr] <= '9')){return 1;}

        int num = word[ptr] - '0';
        if (*result > (INT_MAX - num)/10){return 2;}
        *result = *result * 10 + num;

        ptr++;
    }

    return 0;
}

int main(){
    char mess1[] = "Write path to json file of graf\n";
    char mess2[] = "Programm got nothing to read\n";
    char mess3[] = "Programm couldn't open the json file\n";
    char mess4[] = "Wrong json structure. Must be Jobs_id and Edges. Programm doesnt check word's register\n";
    char mess5[] = "Programm faced with OVERFLOW. Job id was too big\n";
    
    char json_graf_path[256];

    write(1, mess1, sizeof(mess1));
    ssize_t bytes = read(0, &json_graf_path, sizeof(json_graf_path)-1);

    if (bytes <= 0){write(2, mess2, sizeof(mess2)-1); return 1;}

    if (json_graf_path[bytes-1] = '\n'){json_graf_path[bytes-1] = '\0';}else{json_graf_path[bytes] = '\0';}

    int fd = open(json_graf_path, O_RDONLY);

    if (fd == -1){write(2, mess3, sizeof(mess3)-1); return 1;}

    char buffer[256];
    char current_symbol;
    char *componet_of_json= NULL;
    
    int ptr = 0;
    int jobs = 0;
    int part = 0;
    int current_lenght_number = 0;
    int start_reading_jobs_id = 0; 
    int start_reading_json_parts = 0;
    int start_reading_json_edges = 0;
    Node *Jobs_container = NULL; 

    while(read(0, &current_symbol, 1) == 1){
        if (current_symbol == '"' && start_reading_json_parts == 0){
            start_reading_json_parts = 1;
            ptr++;
            continue;
        }else if (current_symbol == '"' && start_reading_json_parts == 1){
            ptr = 0;
            start_reading_json_parts = 0;
            part++;

            if (part==1){
                if (componet_of_json != "Jobs_id"){
                    write(2, mess4, sizeof(mess4)-1);
                }else{start_reading_jobs_id = 1;}
            }
            if (part==2){
                if(componet_of_json != "Edges"){
                    write(2, mess4, sizeof(mess4)-1);
                }else{start_reading_json_edges = 1;}
            }
            
            componet_of_json = NULL;
        }

        if (start_reading_json_parts == 1 && current_symbol != '"'){
            componet_of_json = (char*)realloc(componet_of_json, ptr*sizeof(char));
            componet_of_json[ptr-1] = current_symbol;
            ptr++;
        }

        if (start_reading_jobs_id == 1 && (current_symbol>='0' && current_symbol<='9')){
            buffer[current_lenght_number++] = current_symbol;
        }else if ((current_symbol == ',' || current_symbol == ';') && start_reading_jobs_id == 1){
            jobs++;
            current_lenght_number = 0;
            Jobs_container = (Node*)realloc(Jobs_container, jobs*sizeof(Node));
            
            int id;
            int status = from_str_to_int(&id, buffer);

            // Should free all objects which were malloc
            if (status == 0){}

            (Jobs_container + (jobs-1))->job_id = id;
        }
    }
}