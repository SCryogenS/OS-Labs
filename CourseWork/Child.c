
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <semaphore.h>
#include <limits.h>
#include <sys/wait.h>
#include "Json_Checker.c"

int find_semaphore(Node *Job, Semaphore *Semaphores, int quantity){
    for (int i = 0; i < quantity; i++){
        for (int j = 0; j < Semaphores[i].quantity; j++){
            if (Semaphores[i].Jobs[j] == Job){return i;}
        }
    }
    return -1;
}

int main(){

    char filename[256];

    // ИЗМЕНЕНО: проверка и завершение строки
    ssize_t bytes = read(10, filename, sizeof(filename)-1);

    if (bytes <= 0){exit(6);}

    filename[bytes] = '\0';

    close(10);

    Semaphore *Semaphores;
    int semaphores_quantity;

    Node *Jobs;
    int jobs_quantity;

    int status3 = graf_json_reader(&Jobs, &jobs_quantity);

    if (status3 != 0){exit(3);}

    int status4 = json_config_reader(&Semaphores, &semaphores_quantity, Jobs, jobs_quantity);

    if (status4 != 0){free(Jobs);exit(4);}

    int status2 = graf_checker(Jobs, jobs_quantity, "cycle");

    if (status2 == 2){
        free(Jobs);
        free_semaphores(Semaphores, semaphores_quantity);
        exit(2);
    }

    int status1 = graf_checker(Jobs, jobs_quantity, "1EnD");

    if (status1 == 1 || jobs_quantity == 0){
        free(Jobs);
        free_semaphores(Semaphores, semaphores_quantity);
        exit(1);
    }


    sem_t *sems[semaphores_quantity + 1];

    for (int i = 0; i < semaphores_quantity; i++){

        sems[i] = sem_open(Semaphores[i].name, O_CREAT | O_EXCL, 0600, Semaphores[i].degree);

        if (sems[i] == SEM_FAILED){

            for (int j = 0; j < i; j++){
                sem_close(sems[j]);
                sem_unlink(Semaphores[j].name);
            }

            free_semaphores(Semaphores, semaphores_quantity);
            free(Jobs);

            exit(5);
        }
    }


    pid_t jobs_pids[jobs_quantity];
    int jobs_semaphores[jobs_quantity];

    int previous_jobs[jobs_quantity];
    int finished_jobs[jobs_quantity];
    int jobs_values[jobs_quantity];
    int jobs_fd[jobs_quantity];

    int final_result = 0;
    int completed_jobs = 0;
    int error = 0;

    for (int i = 0; i < jobs_quantity; i++){

        jobs_pids[i] = 0;
        previous_jobs[i] = 0;
        finished_jobs[i] = 0;
        jobs_values[i] = 0;
        jobs_fd[i] = -1;

        jobs_semaphores[i] = find_semaphore(&Jobs[i], Semaphores, semaphores_quantity);
    }


    for (int i = 0; i < jobs_quantity; i++){

        if (Jobs[i].next_job != NULL){

            int index = Jobs[i].next_job - Jobs;

            previous_jobs[index]++;
        }
    }


    for (int i = 0; i < jobs_quantity; i++){

        if (previous_jobs[i] == 0){
            jobs_values[i] = 2;
        }
    }


    while (completed_jobs < jobs_quantity && error == 0){

        for (int i = 0; i < jobs_quantity; i++){

            if (finished_jobs[i] == 1){continue;}
            if (jobs_pids[i] != 0){continue;}
            if (previous_jobs[i] != 0){continue;}


            int pipe_to_job[2];
            int pipe_from_job[2];

            if (pipe(pipe_to_job) == -1){
                error = 6;
                break;
            }

            if (pipe(pipe_from_job) == -1){
                close(pipe_to_job[0]);
                close(pipe_to_job[1]);

                error = 6;
                break;
            }


            jobs_pids[i] = fork();

            if (jobs_pids[i] < 0){

                close(pipe_to_job[0]);
                close(pipe_to_job[1]);

                close(pipe_from_job[0]);
                close(pipe_from_job[1]);

                jobs_pids[i] = 0;

                error = 6;
                break;
            }


            if (jobs_pids[i] == 0){

                close(11);

                close(pipe_to_job[1]);
                close(pipe_from_job[0]);

                for (int j = 0; j < jobs_quantity; j++){

                    if (jobs_fd[j] != -1){
                        close(jobs_fd[j]);
                    }
                }


                dup2(pipe_to_job[0], 0); 
                dup2(pipe_from_job[1], 1);

                close(pipe_to_job[0]);
                close(pipe_from_job[1]);


                int sem_id = jobs_semaphores[i];

                if (sem_id != -1){

                    if (sem_wait(sems[sem_id]) == -1){
                        exit(5);
                    }
                }


                char *argv[] = {filename, NULL};

                execv(argv[0], argv);

                exit(7);

            }else{

                close(pipe_to_job[0]);
                close(pipe_from_job[1]);

                jobs_fd[i] = pipe_from_job[0];

                write(pipe_to_job[1], &Jobs[i].job_id, sizeof(int));
                write(pipe_to_job[1], &jobs_values[i], sizeof(int));

                close(pipe_to_job[1]);
            }
        }

        if (error != 0){break;}

        int status;

        pid_t pid = waitpid(-1, &status, 0);

        if (pid == -1){
            error = 6;
            break;
        }


        for (int j = 0; j < jobs_quantity; j++){

            if (jobs_pids[j] != pid){continue;}

            jobs_pids[j] = 0;

            if (!WIFEXITED(status)){
                error = 6;
                break;
            }

            if (WEXITSTATUS(status) != 0){
                error = 6;
                break;
            }


            int result;

            if (read(jobs_fd[j], &result, sizeof(int)) != sizeof(int)){
                error = 6;
                break;
            }

            close(jobs_fd[j]);

            jobs_fd[j] = -1;


            int sem_id = jobs_semaphores[j];

            if (sem_id != -1){
                if (sem_post(sems[sem_id]) == -1){
                    error = 5;
                    break;
                }
            }

            finished_jobs[j] = 1;

            completed_jobs++;

            if (Jobs[j].next_job != NULL){

                int index = Jobs[j].next_job - Jobs;

                if (result > 0 && jobs_values[index] > INT_MAX - result){
                    error = 6;
                    break;
                }

                if (result < 0 && jobs_values[index] < INT_MIN - result){
                    error = 6;
                    break;
                }

                jobs_values[index] += result;

                previous_jobs[index]--;

            }else{

                final_result = result;
            }

            break;
        }
    }


    if (error != 0){

        for (int i = 0; i < jobs_quantity; i++){

            if (jobs_pids[i] > 0){
                kill(jobs_pids[i], SIGKILL);
            }
        }

        for (int i = 0; i < jobs_quantity; i++){

            if (jobs_pids[i] > 0){
                waitpid(jobs_pids[i], NULL, 0);
            }
        }
    }

    for (int i = 0; i < jobs_quantity; i++){

        if (jobs_fd[i] != -1){
            close(jobs_fd[i]);
        }
    }

    for (int i = 0; i < semaphores_quantity; i++){

        sem_close(sems[i]);
        sem_unlink(Semaphores[i].name);
    }

    free_semaphores(Semaphores, semaphores_quantity);
    free(Jobs);

    if (error == 0){

        if (write(11, &final_result, sizeof(int)) != sizeof(int)){
            error = 6;
        }
    }

    close(11);

    exit(error);
}