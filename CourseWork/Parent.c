#include "Json_Checker.c"
#include <sys/wait.h>

int main(){
    char mess1[] = "Write path to file, to start your jobs\n";
    char mess2[] = "Your graf has more then 1 ending job\0";
    char mess3[] = "Your graf has a cycle\0";
    char mess4[] = "Child is dead\n";

    int pipe_child2parent[2];
    int pipe_parent2child[2];

    if (pipe(pipe_child2parent) != 0 || pipe(pipe_parent2child) != 0){write(2, "Pipe trouble creating\n", 22); return 1;}

    pid_t pid;

    pid = fork();

    if (pid<0){write(2, "Error with fork\n", 16); return 1;}

    if (pid == 0){

        dup2(pipe_parent2child[0], 10);
        dup2(pipe_child2parent[1], 11);

        close(pipe_child2parent[0]);
        close(pipe_child2parent[1]);
        close(pipe_parent2child[0]);
        close(pipe_parent2child[1]);
 
        char *argv[] = {"./child", NULL};
        execv(argv[0], argv);

        exit(7);
    }else{
        close(pipe_child2parent[1]);
        close(pipe_parent2child[0]);

        char filename[256];
        write(1, mess1, sizeof(mess1)-1);

        ssize_t fn_bytes = read(0, filename, sizeof(filename)-1);

        if (fn_bytes <= 0){
            close(pipe_parent2child[1]);
            close(pipe_child2parent[0]);
            waitpid(pid, NULL, 0);
            return 1;
        }
        if (filename[fn_bytes-1] == '\n'){
            filename[fn_bytes-1] = '\0';
        }else{filename[fn_bytes] = '\0';}

        write(pipe_parent2child[1], filename, strlen(filename)+1);
        close(pipe_parent2child[1]);

        int status;
        pid_t result = waitpid(pid, &status, 0);

        if (result < 0 || !WIFEXITED(status)){
            write(2, mess4, sizeof(mess4)-1);
            close(pipe_child2parent[0]);
            return 1;
        }

        int ChildStatusWork = WEXITSTATUS(status);

        if (ChildStatusWork == 0){
        int final_result;

        if (read(pipe_child2parent[0], &final_result, sizeof(int)) != sizeof(int)){
            write(2, "Result read error\n", sizeof("Result read error\n")-1);
            close(pipe_child2parent[0]);
            return 1;
        }

        char buffer[64];

        int length = snprintf(buffer, sizeof(buffer), "Final result: %d\n", final_result);

        write(1, buffer, length);
    }

    if (ChildStatusWork == 1){write(2, mess2, sizeof(mess2)-1); write(2, "\n", 1);}
    if (ChildStatusWork == 2){write(2, mess3, sizeof(mess3)-1); write(2, "\n", 1);}
    if (ChildStatusWork == 3){write(2, "Graph reading error\n", sizeof("Graph reading error\n")-1);}
    if (ChildStatusWork == 4){write(2, "Config reading error\n", sizeof("Config reading error\n")-1);}
    if (ChildStatusWork == 5){write(2, "Semaphore error\n", sizeof("Semaphore error\n")-1);}
    if (ChildStatusWork == 6){write(2, "Job execution error\n", sizeof("Job execution error\n")-1);}
    if (ChildStatusWork == 7){write(2, "Execv error\n", sizeof("Execv error\n")-1);}
    if (ChildStatusWork > 7){write(2, "Unknown error\n", sizeof("Unknown error\n")-1);}

    close(pipe_child2parent[0]);

    return 0;
    }
}
