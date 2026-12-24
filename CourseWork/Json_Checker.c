#include <signal.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>

#include <sys/stat.h>
#include <semaphore.h>
#include <unistd.h>
#include <limits.h>
#include <sys/types.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct Node{
    struct Node *next_job;
    int job_id;
} Node;

typedef struct Semaphore {
    char name[256];
    int degree;

    Node **Jobs;
    int quantity;
} Semaphore;

void free_semaphores(Semaphore *Semaphores, int quantity){
    for (int i = 0; i < quantity; i++){
        free(Semaphores[i].Jobs);
    }

    free(Semaphores);
}

Node *find_job(Node *jobs, int lf_id, int amount_of_jobs){
    for (int i = 0; i<amount_of_jobs; i++){
        if (jobs[i].job_id == lf_id){return &(jobs[i]);}
    }

    return NULL;
}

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

int graf_json_reader(Node **Jobs, int *quantity){
    char mess1[] = "Write path to json file of graf\n";
    char mess2[] = "Programm got nothing to read\n";
    char mess3[] = "Programm couldn't open the json file\n";
    char mess4[] = "Wrong json structure. Must be Jobs_id and Edges. Programm doesnt check word's register\n";
    char mess5[] = "Programm faced with OVERFLOW. Job id was too big\n";
    char mess6[] = "Job specified in Edges was not found\n";
    
    char json_graf_path[256];

    write(1, mess1, sizeof(mess1));
    ssize_t bytes = read(0, &json_graf_path, sizeof(json_graf_path)-1);

    if (bytes <= 0){write(2, mess2, sizeof(mess2)-1); return 1;}

    if (json_graf_path[bytes-1] == '\n'){json_graf_path[bytes-1] = '\0';}else{json_graf_path[bytes] = '\0';}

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

    char left_buffer[256];
    char right_buffer[256];
    int read_neighbour = 0;
    int read_couple = 0;

    while(read(fd, &current_symbol, 1) == 1){
        if (current_symbol == '"' && start_reading_json_parts == 0){
            start_reading_json_parts = 1;
            ptr++;
            continue;
        }else if (current_symbol == '"' && start_reading_json_parts == 1){
            ptr = 0;
            start_reading_json_parts = 0;
            part++;

            if (part==1){
                if (strcmp(componet_of_json, "Jobs_id")!=0){
                    write(2, mess4, sizeof(mess4)-1);
                }else{start_reading_jobs_id = 1;}
            }
            if (part==2){
                if(strcmp(componet_of_json, "Edges")!=0){
                    write(2, mess4, sizeof(mess4)-1);
                }else{start_reading_json_edges = 1;}
            }
            
            free(componet_of_json);
            componet_of_json = NULL;
        }

        if (start_reading_json_parts == 1 && current_symbol != '"'){
            componet_of_json = (char*)realloc(componet_of_json, (ptr+1)*sizeof(char));
            componet_of_json[ptr-1] = current_symbol;
            componet_of_json[ptr] = '\0';
            ptr++;
        }

        if (start_reading_jobs_id == 1 && (current_symbol>='0' && current_symbol<='9')){
            buffer[current_lenght_number++] = current_symbol;
            buffer[current_lenght_number] = '\0';
        }else if ((current_symbol == ',' || current_symbol == ';' || current_symbol == ']') && start_reading_jobs_id == 1){
            jobs++;
            current_lenght_number = 0;
            Jobs_container = (Node*)realloc(Jobs_container, jobs*sizeof(Node));
            
            int id;
            int status = from_str_to_int(&id, buffer);

            if (status != 0) {
                if (status == 1) {
                    write(2, mess4, sizeof(mess4)-1);
                } else if (status == 2) {
                    write(2, mess5, sizeof(mess5)-1);
                }

                free(componet_of_json);
                free(Jobs_container);
                close(fd);

                return 1;
            }

            (Jobs_container + (jobs-1))->job_id = id;
            (Jobs_container + (jobs-1))->next_job = NULL;
        }

        if (current_symbol == ']' && start_reading_jobs_id == 1){start_reading_jobs_id = 0;}

        if (start_reading_json_edges == 1 && (current_symbol>='0' && current_symbol<='9')){
            if (read_neighbour == 1){
                right_buffer[current_lenght_number++] = current_symbol;
                right_buffer[current_lenght_number] = '\0';
            }else{left_buffer[current_lenght_number++] = current_symbol; left_buffer[current_lenght_number] = '\0';}        
        }

        if (start_reading_json_edges == 1 && (current_symbol == ',' || current_symbol == ';')){
            current_lenght_number = 0;
            read_neighbour = 1;
        }
        
        if (current_symbol == ']' && start_reading_json_edges == 1 && read_neighbour == 1){read_couple = 1;}

        if ((current_symbol == ']' || current_symbol == '[') && start_reading_json_edges == 1){read_neighbour = 0; current_lenght_number = 0;}
        
        if (read_couple == 1){
            int left_job;
            int right_job;

            int status1 = from_str_to_int(&left_job, left_buffer);
            int status2 = from_str_to_int(&right_job, right_buffer);

            if (status1 != 0 || status2 != 0) {
                if (status1 == 2 || status2 == 2) {
                    write(2, mess5, sizeof(mess5)-1);
                } else {
                    write(2, mess4, sizeof(mess4)-1);
                }

                free(componet_of_json);
                free(Jobs_container);
                close(fd);

                return 1;
            }

            Node *job1 = find_job(Jobs_container, left_job, jobs);
            Node *job2 = find_job(Jobs_container, right_job, jobs);

            if (job1 == NULL || job2 == NULL) {
                write(2, mess6, sizeof(mess6)-1);

                free(componet_of_json);
                free(Jobs_container);
                close(fd);

                return 1;
            }

            job1->next_job = job2;

            read_couple = 0;    
        }
    }

    close(fd);
    free(componet_of_json);

    *Jobs = Jobs_container;
    *quantity = jobs;

    return 0;
}

int graf_checker(Node *Jobs, int quantity, char flag[]){
    
    if (strcmp(flag,"1EnD")==0){
        int last_job_id;
        int potential_last_id;

        Node *current_job;    
        for (int i = 0; i<quantity; i++){
            current_job = &Jobs[i];
            while (1){
                potential_last_id = current_job->job_id;
                current_job = current_job->next_job;
                if (current_job == NULL){
                    break;
                }
            }

            if (i!=0 && potential_last_id != last_job_id){return 1;}
            last_job_id = potential_last_id;
        }
        return 0;   
    }

    if (strcmp(flag,"cycle")==0){
        Node *current_job;

        for (int i = 0; i<quantity; i++){
            current_job = &Jobs[i];

            int steps=0;
            while (1){
                current_job = current_job->next_job;
                steps++;
                if (steps>=quantity && current_job != NULL){return 2;}
                if (current_job==NULL){break;}
            }
        }
        return 0;
    }
    return 3;
}

int json_config_reader(Semaphore **Semaphores, int *quantity, Node *Jobs, int amount_of_jobs){
    char mess1[] = "Write path to json config file\n";
    char mess2[] = "Programm got nothing to read\n";
    char mess3[] = "Programm couldn't open the json file\n";
    char mess4[] = "Wrong json structure\n";
    char mess5[] = "Programm faced with OVERFLOW\n";
    char mess6[] = "Job specified in config was not found\n";
    char mess7[] = "Semaphore degree must be greater than zero\n";

    char json_config_path[256];

    write(1, mess1, sizeof(mess1)-1);
    ssize_t bytes = read(0, &json_config_path, sizeof(json_config_path)-1);

    if (bytes <= 0){write(2, mess2, sizeof(mess2)-1); return 1;}

    if (json_config_path[bytes-1] == '\n'){json_config_path[bytes-1] = '\0';}else{json_config_path[bytes] = '\0';}

    int fd = open(json_config_path, O_RDONLY);

    if (fd == -1){write(2, mess3, sizeof(mess3)-1); return 1;}

    char buffer[256];
    char current_symbol;
    char *componet_of_json = NULL;

    int ptr = 0;
    int semaphores = 0;
    int part = 0;
    int current_lenght_number = 0;

    int start_reading_json_parts = 0;
    int start_reading_semaphore_name = 0;
    int start_reading_degree = 0;
    int start_reading_jobs_id = 0;

    Semaphore *Semaphores_container = NULL;

    while(read(fd, &current_symbol, 1) == 1){

        if (current_symbol == '"' && start_reading_json_parts == 0){
            start_reading_json_parts = 1;
            ptr++;
            continue;
        }else if (current_symbol == '"' && start_reading_json_parts == 1){
            ptr = 0;
            start_reading_json_parts = 0;
            part++;

            if (componet_of_json == NULL){
                write(2, mess4, sizeof(mess4)-1);

                free_semaphores(Semaphores_container, semaphores);
                close(fd);

                return 1;
            }

            if (part == 1){
                if (strcmp(componet_of_json, "Semaphores") != 0){
                    write(2, mess4, sizeof(mess4)-1);

                    free(componet_of_json);
                    free_semaphores(Semaphores_container, semaphores);
                    close(fd);

                    return 1;
                }
            }else if (start_reading_semaphore_name == 1){

                if (strlen(componet_of_json) >= 256){
                    write(2, mess4, sizeof(mess4)-1);

                    free(componet_of_json);
                    free_semaphores(Semaphores_container, semaphores);
                    close(fd);

                    return 1;
                }

                strcpy((Semaphores_container + (semaphores-1))->name, componet_of_json);

                start_reading_semaphore_name = 0;

            }else if (strcmp(componet_of_json, "Name") == 0){

                semaphores++;

                Semaphores_container = (Semaphore*)realloc(Semaphores_container, semaphores*sizeof(Semaphore));

                (Semaphores_container + (semaphores-1))->degree = 0;
                (Semaphores_container + (semaphores-1))->Jobs = NULL;
                (Semaphores_container + (semaphores-1))->quantity = 0;

                start_reading_semaphore_name = 1;

            }else if (strcmp(componet_of_json, "Degree") == 0 && semaphores > 0){

                start_reading_degree = 1;
                current_lenght_number = 0;

            }else if (strcmp(componet_of_json, "Jobs_id") == 0 && semaphores > 0){

                start_reading_jobs_id = 1;
                current_lenght_number = 0;

            }else{
                write(2, mess4, sizeof(mess4)-1);

                free(componet_of_json);
                free_semaphores(Semaphores_container, semaphores);
                close(fd);

                return 1;
            }

            free(componet_of_json);
            componet_of_json = NULL;
        }

        if (start_reading_json_parts == 1 && current_symbol != '"'){
            componet_of_json = (char*)realloc(componet_of_json, (ptr+1)*sizeof(char));
            componet_of_json[ptr-1] = current_symbol;
            componet_of_json[ptr] = '\0';
            ptr++;
        }

        if (start_reading_degree == 1 && (current_symbol >= '0' && current_symbol <= '9')){
            buffer[current_lenght_number++] = current_symbol;
            buffer[current_lenght_number] = '\0';

        }else if ((current_symbol == ',' || current_symbol == '}') && start_reading_degree == 1){

            int degree;
            int status = current_lenght_number == 0 ? 1 : from_str_to_int(&degree, buffer);

            if (status != 0){
                if (status == 1){
                    write(2, mess4, sizeof(mess4)-1);
                }else if (status == 2){
                    write(2, mess5, sizeof(mess5)-1);
                }

                free(componet_of_json);
                free_semaphores(Semaphores_container, semaphores);
                close(fd);

                return 1;
            }

            if (degree <= 0){
                write(2, mess7, sizeof(mess7)-1);

                free(componet_of_json);
                free_semaphores(Semaphores_container, semaphores);
                close(fd);

                return 1;
            }

            (Semaphores_container + (semaphores-1))->degree = degree;

            start_reading_degree = 0;
            current_lenght_number = 0;
        }

        if (start_reading_jobs_id == 1 && (current_symbol >= '0' && current_symbol <= '9')){
            buffer[current_lenght_number++] = current_symbol;
            buffer[current_lenght_number] = '\0';

        }else if ((current_symbol == ',' || current_symbol == ']') && start_reading_jobs_id == 1){

            int id;
            int status = current_lenght_number == 0 ? 1 : from_str_to_int(&id, buffer);

            if (status != 0){
                if (status == 1){
                    write(2, mess4, sizeof(mess4)-1);
                }else if (status == 2){
                    write(2, mess5, sizeof(mess5)-1);
                }

                free(componet_of_json);
                free_semaphores(Semaphores_container, semaphores);
                close(fd);

                return 1;
            }

            Node *job = find_job(Jobs, id, amount_of_jobs);

            if (job == NULL){
                write(2, mess6, sizeof(mess6)-1);

                free(componet_of_json);
                free_semaphores(Semaphores_container, semaphores);
                close(fd);

                return 1;
            }

            Semaphore *current_semaphore = Semaphores_container + (semaphores-1);

            current_semaphore->quantity++;

            current_semaphore->Jobs = (Node**)realloc(current_semaphore->Jobs, current_semaphore->quantity*sizeof(Node*));

            current_semaphore->Jobs[current_semaphore->quantity-1] = job;

            current_lenght_number = 0;
        }

        if (current_symbol == ']' && start_reading_jobs_id == 1){
            start_reading_jobs_id = 0;
        }
    }

    close(fd);
    free(componet_of_json);

    *Semaphores = Semaphores_container;
    *quantity = semaphores;

    return 0;
}

