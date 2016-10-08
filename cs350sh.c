#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#define KNRM  "\x1B[0m"
#define KRED  "\x1B[31m"
#define KYEL  "\x1B[33m"
#define KBLU  "\x1B[34m"

typedef struct {
    int p_id;
    char * command;
} proccess;
proccess pidlist[20];
char** inputArr = NULL;
//char*** cmds = NULL;
char* cmds[10][10];
int n_spaces=0, cmds_spaces=0;

void str_cpy(char *dst, const char *src) {
   while (*src != '\0') {
         *dst++ = *src++; 
   }
   *dst = '\0';
}

void print_inputArr(){
    int i =0;
    while(inputArr != NULL && inputArr[i]!=NULL){printf("%s",inputArr[i]);i++;}
}

void printPrompt(){
    char cwd[4096];
    getcwd(cwd,sizeof(cwd));
    //printf(KWHT "cs350sh " KYEL "~...%s" KWHT "> " KNRM, cwd+strlen(cwd)-20);	
    printf(KYEL "cs350sh> " KNRM);	
}

void handler(int sig){ //simple handler for the sake of this project, legacy
    pid_t pid;
    int status;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0){} //reap all zombies
    printPrompt();
}

void recursivePipe(char* cmds[10][10], int index, int in_fd){
    if(cmds[index+1] == NULL ||cmds[index+1][0]==NULL){ //last command, base case
        if(dup2(in_fd, STDIN_FILENO) != -1) close(in_fd);/*  out to STDIN_FILENO (output) */
        execvp(cmds[index][0],cmds[index]);
        fprintf(stderr, "exec failed\n");
    }
    else{
        int fd[2]; // create pipe for fork
        if(pipe(fd)==-1) fprintf(stderr, "pipe failed\n");
        int pid = fork();
        if(pid < 0) fprintf(stderr, "fork failed\n");
        if(pid==0){ //Child
            close(fd[0]); //close read
            if(dup2(in_fd, STDIN_FILENO) != -1) close(in_fd);  /* read in_fd from previous command */
            if(dup2(fd[1], STDOUT_FILENO) != -1) close(fd[1]);/* write to fd[1] */
            execvp(cmds[index][0], cmds[index]);
            fprintf(stderr, "exec failed\n");
            exit(1);
        }
        if(pid>0){ //Parent
            close(fd[1]); //close write
            close(in_fd); //close STDIN_FILENO
            recursivePipe(cmds, index+1, fd[0]);  //Recursion, execute first command, pass read fd
        }
    }
}

pid_t forkOut(char * file, char * command[10]){
	pid_t pid;
    pid = fork();
    if (pid == -1) {fprintf(stderr, "fork failed\n"); exit(1);}
    if (pid == 0) {
	    //printf("%s \n",file);
        int fd = open(file, O_WRONLY|O_CREAT, S_IRUSR|S_IWUSR|S_IXUSR);
        if(fd < 0){printf("FAIL 1"); exit(1);}
        dup2(fd,1);
        close(fd);
        execvp(command[0], command);
        printf(KRED "x "KNRM);
        exit(1);
    }   
    return pid;
}

pid_t forkIn(char * file, char * command[10]){
	pid_t pid;
    pid = fork();
    if (pid == -1) {fprintf(stderr, "fork failed\n"); exit(1);}
    if (pid == 0) {
	    //printf("%s \n",file);
        int fd = open(file, O_RDONLY);
        if(fd < 0){printf("File does not exit\n");exit(1);}
        dup2(fd,0);
        close(fd);
        execvp(command[0], command);
        printf(KRED "x "KNRM);
        exit(1);
    }   
    return pid;
}

pid_t fork_command(char** inputArr, int alt, int wait){
	int i;
    pid_t pid;
    pid = fork();
    switch(pid){
    case -1:
        fprintf(stderr, "fork failed\n"); 
        exit(1); 
    case 0:
        if((sizeof(inputArr) != 0 || inputArr != NULL 
                        || inputArr[0]!=NULL) && alt == 0){
            execvp(inputArr[0], inputArr);
        }
        printf(KRED "x "KNRM);	
        exit(1);
    default:
        for(i = 0;i<20;i++){
            if(pidlist[i].p_id == 0 && wait == 0){
                pidlist[i].p_id=pid;
                pidlist[i].command = malloc(strlen(inputArr[0])+1);
                str_cpy(pidlist[i].command,inputArr[0]);
                break;
            }
       }
    }
    return pid;
}

void init_splitArr(){
    int i,j;
    for(i=0; i<10;i++){
        for(j=0; j<10;j++){
            cmds[i][j] = NULL;
        }
    }
}

void init_listjobs(){
    int i;
    for(i = 0; i < 20; i++){
        proccess proc = {0,""}; 
        pidlist[i] = proc;
    }
    init_splitArr();
}

void listjobs(){
    //Max 20 processes for now.
    printf("List of background processes:\n");
    int i;
    for(i = 0;i<20;i++){
       char * str = "FINISHED";
       if(getpgid(pidlist[i].p_id) >= 0) str = "RUNNING";
       if(pidlist[i].p_id != 0) printf("%s with PID %d Status: %s\n",pidlist[i].command, pidlist[i].p_id,str);
       if(getpgid(pidlist[i].p_id) < 0){
           pidlist[i].p_id = 0;   
           free(pidlist[i].command); 
       }
    }
}


//Because I'm awful at allocating memory.
void split_tokenize(){
    int i = 0, level=0;
    while(inputArr != NULL && inputArr[i] != NULL && i < n_spaces){
        //i++;
        //char** tmp;
        //char** tmpptr;
        //char* tmp[10];
        int tmp_spaces=0;
        while(inputArr[i]!= NULL && strcmp(inputArr[i],"|") != 0 && i < n_spaces){ //no match
            cmds[level][tmp_spaces] = inputArr[i];
            //strcpy(cmds[level][tmp_spaces],inputArr[i]);
            //tmp_spaces++;
            //tmp = realloc(tmp, sizeof(char *) * tmp_spaces);
            //tmp[tmp_spaces-1]=inputArr[i];
            //tmp[tmp_spaces]=inputArr[i];
            //printf("<%s,%s> (%i,%i) ",inputArr[i],cmds[level][tmp_spaces], level, tmp_spaces);
            tmp_spaces++;
            i++;
        }
        //tmp = realloc(tmp, sizeof(char *) * tmp_spaces+1);
        //tmp[tmp_spaces] = NULL;
        //memcpy(savetmp,tmp, sizeof(char *)*tmp_spaces+1);
        //printf("tmp_spaces: %i\n", tmp_spaces);
        tmp_spaces=0; level++;
        //printf("\n");
        i++;
        //cmds_spaces++;
        //tmpptr = &tmp;
        //tmp = NULL;
        //printf("newspaces: %d ",cmds_spaces);
        //cmds = realloc(cmds, sizeof(char**)* (cmds_spaces));
        //cmds[cmds_spaces-1] = tmp;
        //cmds = realloc(cmds, sizeof(char**)* (cmds_spaces+1));
        //cmds[cmds_spaces] = NULL;
    }
    printPrompt();
}

void split_tokenizeout(){
    int i = 0, level=0;
    while(inputArr != NULL && inputArr[i] != NULL && i < n_spaces){
        int tmp_spaces=0;
        while(inputArr[i]!= NULL && strcmp(inputArr[i],">") != 0 && i < n_spaces){ //no match
            cmds[level][tmp_spaces] = inputArr[i];
            tmp_spaces++;
            i++;
        }
        tmp_spaces=0; level++;
        i++;
    }
    printPrompt();
}

void split_tokenizein(){
    int i = 0, level=0;
    while(inputArr != NULL && inputArr[i] != NULL && i < n_spaces){
        int tmp_spaces=0;
        while(inputArr[i]!= NULL && strcmp(inputArr[i],"<") != 0 && i < n_spaces){ //no match
            cmds[level][tmp_spaces] = inputArr[i];
            tmp_spaces++;
            i++;
        }
        tmp_spaces=0; level++;
        i++;
    }
    printPrompt();
}

void print_cmds(){
    int i = 0, j = 0;
    while(i<10 && cmds[i]!= NULL && cmds[i][j] != NULL){
        printf("Index %d: ",i);
        while(j<10 && cmds[i][j] != NULL){
            printf("[%s] ",cmds[i][j]);
            j++;
        }
        printf("\n");
        i++;
        j=0;
    }
    printPrompt();
}

void tokenize(char* line){
    char* token = strtok(line," \n");
    n_spaces = 0;
    while(token != NULL){
        n_spaces++;
        inputArr = realloc(inputArr,sizeof(char*) * n_spaces);
        inputArr[n_spaces-1]=token;
        token = strtok(NULL," \n");
    }
    inputArr = realloc (inputArr, sizeof (char*) * (n_spaces+1));
    inputArr[n_spaces] = NULL;
}

int check_in(){
    int i;
    for(i = 0; i < n_spaces;i++){
        if(strcmp(inputArr[i],"<")==0){ //detect < or > for output redirect
            return 1;
        }
    }
    return 0;
}

int check_out(){    
    int i;
    for(i = 0; i < n_spaces;i++){
        if(strcmp(inputArr[i],"<")==0){ //detect < or > for output redirect
            return 1;
        }
    }
    return 0;
}

int main(){
    char line[4096];
    init_listjobs();
    setbuf(stdout, NULL); //Remove buffer, print immediatly.
    signal(SIGCHLD, handler); //Signal handler (legacy)
    printf(KBLU "Shell for cs350 HW2. Exit shell with q().\n" KNRM);	
    printPrompt();
    fgets(line, sizeof(line), stdin);
    while(strcmp(line,"q()\n") != 0){
        if(strcmp(line,"listjobs\n")==0){
            printf("Note: unimplemented for hw2 pipes since not a requirement.");
            listjobs();         
            fgets(line, sizeof(line), stdin);
        }
        else{
            int alt = 0, wait = 1;
            char *command = NULL, *file = NULL;
            tokenize(line);
            if(sizeof(inputArr) == 0 || inputArr == NULL || inputArr[0]==NULL){}
            else if(strcmp(inputArr[n_spaces-1],"&\n") == 0 || strcmp(inputArr[n_spaces-1],"&") == 0){ 
                wait = 0;
                //n_spaces--;
                inputArr[n_spaces-1] = NULL;
                printPrompt();
            }
            else if(strcmp(inputArr[0],"fg") == 0 && inputArr[1] != NULL){
                int status;
                waitpid(atoi(inputArr[1]), &status, 0);
                fgets(line, sizeof(line), stdin);
                continue;
            }
            pid_t pid;
            if(sizeof(inputArr) == 0 || inputArr == NULL || inputArr[0]==NULL){}
            else{
                int i = 0;
                for(i = 0; i < n_spaces;i++){//detect pipe
                    if(inputArr[i]!=NULL && strcmp(inputArr[i],"|")==0){
                        alt = 1;
                        split_tokenize();
                        recursivePipe(cmds,0,STDIN_FILENO);
                    }
                }
                i=0;
                if(alt == 0){//if no pipe detected
                    for(i = 0; i < n_spaces;i++){
                        if(inputArr[i]!=NULL && strcmp(inputArr[i],"<")==0){ //detect < or > for output redirect
                            alt = 1;
                            if(i-1>=0) {alt++;}
                            if(inputArr[i+1] != NULL) {alt++; file = strdup(inputArr[i+1]);}
                            if(alt == 3){
                                split_tokenizein();
                            //print_cmds();
                            //print_inputArr();
                                pid = forkIn(file, cmds[0]);
                            }
                            break;
                        }
                        if(inputArr[i]!=NULL && strcmp(inputArr[i],">")==0){
                            alt = 1;
                            if(i-1>=0) {alt++;}
                            if(inputArr[i+1]!=NULL) {alt++; file = strdup(inputArr[i+1]);}
                            if(alt == 3){
                                split_tokenizeout();
                                pid = forkOut(file, cmds[0]);
                            }
                            break;
                        }
                    }
                }
            }
            if (alt == 0){	        
                pid = fork_command(inputArr, alt, wait);         
            }
            int status;
            if(wait == 1 && pid != 0) waitpid(pid, &status, 0);
            
            fgets(line, sizeof(line), stdin);
            if(command != NULL){free(command);}
            if(file != NULL){free(file);}
        }
    }
    free(inputArr);
    init_splitArr();
	return 0;
}

//-----Reference-----
//http://stackoverflow.com/questions/26771388/taking-continuous-input-from-user-in-c
//http://www.cplusplus.com/reference/cstring/strtok/
//http://stackoverflow.com/questions/11198604/c-split-string-into-an-array-of-strings

