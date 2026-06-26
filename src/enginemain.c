#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>


#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define CYAN    "\x1b[36m"
#define RED     "\x1b[31m"
#define RESET   "\x1b[0m"
#define BOLD    "\x1b[1m"

#define MAX_P 10
#define MAX_R 2 
typedef struct {
    char name[50];
    char workspace[60];
    int priority;
    int max[MAX_R];
    int need[MAX_R];
    int allocated[MAX_R];
    pid_t pid;
    struct timeval arrival_time;
    struct timeval start_time;
    struct timeval end_time;
    double waiting_time;
    double turnaround_time;
} Container;

Container engine_processes[MAX_P];
int available[MAX_R] = {2, 2}; 


double get_time_diff(struct timeval start, struct timeval end) 
{
    return (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1000000.0;
}


bool is_safe_to_execute(int i)
{
    printf(YELLOW "[BANKER] Analyzing safety for: %s...\n" RESET, engine_processes[i].name);
    for (int j = 0; j < MAX_R; j++)
    {
        if (engine_processes[i].need[j] > available[j]) 
        {
            printf(RED "[DEADLOCK RISK] Not enough resources for %s! Resource %d busy.\n" RESET, engine_processes[i].name, j);
            return false;
        }
    }
    return true;
}


void simulate_paging(int i) 
{
    int total_frames = 3; 
    int pages[] = {1, 2, 3, 4, 2, 5}; 
    int frames[3] = {-1, -1, -1};
    int page_faults = 0;
    int next_replace = 0; // FIFO pointer

    printf(CYAN "\n[MEMORY] Starting FIFO Page Replacement for %s\n" RESET, engine_processes[i].name);
    
    for (int p = 0; p < 6; p++) {
        bool found = false;
        for (int f = 0; f < total_frames; f++) {
            if (frames[f] == pages[p]) {
                found = true;
                break;
            }
        }

        if (!found) {
            frames[next_replace] = pages[p];
            next_replace = (next_replace + 1) % total_frames; // FIFO Logic
            page_faults++;
            printf(YELLOW "[PAGE FAULT] Page %d loaded into Frame %d\n" RESET, pages[p], next_replace);
        }
    }
    printf(CYAN "[MEMORY] Total Page Faults: %d\n" RESET, page_faults);
}


void save_to_log(int n, char* algo_name) 
{
    FILE *log_file = fopen("execution_log.txt", "a");
    if (!log_file) 
    {
        perror("Log file error");
        return;
    }

    fprintf(log_file, "\n=========================================================================\n");
    fprintf(log_file, "                     CONTAINER EXECUTION LOG REPORT                        \n");
    fprintf(log_file, "\n=========================================================================\n");
    fprintf(log_file, "  ALGORITHM:   %s\n", algo_name);
    fprintf(log_file, "---------------------------------------------------------------------------\n");
    
    fprintf(log_file, "  %-10s %-25s %-15s %-15s\n", "PID", "CONTAINER NAME", "WAIT TIME (s)", "TAT (s)");
    fprintf(log_file, "----------------- ------------------------- --------------- ---------------\n");

    double total_wait = 0, total_tat = 0;
    int executed_count = 0;

    for (int i = 0; i < n; i++) 
    {
        if (engine_processes[i].pid > 0) 
        { 
            fprintf(log_file, "  %-10d %-25s %-15.4f %-15.4f\n",
                    engine_processes[i].pid, engine_processes[i].name,
                    engine_processes[i].waiting_time, engine_processes[i].turnaround_time);
            
            total_wait += engine_processes[i].waiting_time;
            total_tat += engine_processes[i].turnaround_time;
            executed_count++;
        }
    }

    if (executed_count > 0)
    {
        fprintf(log_file, "=========================================================================\n");
        fprintf(log_file, "  AVERAGE WAITING TIME:    %.4f s\n", total_wait / executed_count);
        fprintf(log_file, "  AVERAGE TURNAROUND TIME: %.4f s\n", total_tat / executed_count);
    }

    fprintf(log_file, "==============================================================================\n");
    fprintf(log_file, "  GANTT CHART (Timeline):\n\n  ");

    for(int i=0; i<n; i++) if(engine_processes[i].pid > 0) fprintf(log_file, "   +------------");
    fprintf(log_file, "+\n  ");
    for(int i=0; i<n; i++) if(engine_processes[i].pid > 0) fprintf(log_file, "   | %-10s ", engine_processes[i].name);
    fprintf(log_file, "|\n  ");
    for(int i=0; i<n; i++) if(engine_processes[i].pid > 0) fprintf(log_file, "   +------------");
    fprintf(log_file, "+\n  0.0000s     ");
    for(int i=0; i<n; i++) if(engine_processes[i].pid > 0) fprintf(log_file, " %.4fs     ", engine_processes[i].turnaround_time);
    
    fprintf(log_file, "\n============================================================================\n");
    fclose(log_file);
    printf(GREEN BOLD "\n[SUCCESS] Execution finished. Log updated in 'execution_log.txt'\n" RESET);
}

// Priority Sorting
void sort_by_priority(int n) 
{
    for (int i = 0; i < n - 1; i++) 
    {
        for (int j = 0; j < n - i - 1; j++) 
        {
            if (engine_processes[j].priority > engine_processes[j+1].priority) 
            {
                Container temp = engine_processes[j];
                engine_processes[j] = engine_processes[j+1];
                engine_processes[j+1] = temp;
            }
        }
    }
}


void create_isolation_workspace(int i) 
{
 

   char *clean_name = engine_processes[i].name;
    if (strncmp(clean_name, "./", 2) == 0) {
        clean_name += 2;
    }
    sprintf(engine_processes[i].workspace, "workspace_%s", clean_name);
    
    if (mkdir(engine_processes[i].workspace, 0777) == -1) {
        printf(YELLOW "[WARNING] Workspace %s already exists.\n" RESET, engine_processes[i].workspace);
    } else {
        printf(BLUE "[ISOLATION] Workspace created: ./%s\n" RESET, engine_processes[i].workspace);
    }

   
    char copy_app[150];
    sprintf(copy_app, "cp %s %s/", engine_processes[i].name, engine_processes[i].workspace);
    system(copy_app); 

   
    char copy_logic[150];
    
    sprintf(copy_logic, "cp ./transaction_logic %s/", engine_processes[i].workspace);
    system(copy_logic); 
  

   
}




void run_engine()
{
    int n, choice;
    char algo_label[50];

    printf(BOLD BLUE "\n========================= MINI CONTAINER ENGINE =========================\n" RESET);
    printf(YELLOW "Select Scheduling Strategy:\n" RESET);
    printf(" 1. First-Come-First-Serve (FCFS)\n 2. Round Robin (Serial)\n 3. Priority Based\n");
    printf(BOLD "Selection (1-3): " RESET);
    scanf("%d", &choice);

    if (choice == 1)   strcpy(algo_label, "FCFS + Banker's Algo");
    else if (choice == 2) strcpy(algo_label, "Round Robin + Banker's Algo");
    else if (choice == 3) strcpy(algo_label, "Priority + Banker's Algo");

    printf(BOLD "Number of containers to deploy: " RESET);
    scanf("%d", &n);

    for (int i = 0; i < n; i++)
       {
        printf(CYAN "\n[Container %d] Path (e.g., ./my_app): " RESET, i + 1);
        scanf("%s", engine_processes[i].name);
        
        if(choice == 3) 
        {
            printf(YELLOW"Set Priority (1=Highest): "RESET);
            scanf("%d", &engine_processes[i].priority);
        }

        
        for(int j=0; j<MAX_R; j++)
        {
            engine_processes[i].max[j] = 1;
            engine_processes[i].need[j] = 1;
            engine_processes[i].allocated[j] = 0;
        }
        gettimeofday(&engine_processes[i].arrival_time, NULL);
    }

    if (choice == 3) sort_by_priority(n);

    

    for (int i = 0; i < n; i++)
    {
        simulate_paging(i); 
       create_isolation_workspace(i);
        if (is_safe_to_execute(i)) 
        {
         
            for (int j = 0; j < MAX_R; j++) available[j]--;

            gettimeofday(&engine_processes[i].start_time, NULL);
            
            pid_t pid = fork();
            if (pid == 0) 
            { 
                chdir(engine_processes[i].workspace);
                
                char *exec_name = engine_processes[i].name;
                if (strncmp(exec_name, "./", 2) == 0) exec_name += 2;

                
                char local_binary[100];
                sprintf(local_binary, "./%s", exec_name);
                
                char *args[] = {local_binary, NULL};
                execvp(args[0], args);
                perror(RED "Execution failed" RESET);
                exit(1);
            } 
            else {
                engine_processes[i].pid = pid; 
                  wait(NULL);
                gettimeofday(&engine_processes[i].end_time, NULL);

               
                for (int j = 0; j < MAX_R; j++) available[j]++;

engine_processes[i].waiting_time=get_time_diff(engine_processes[i].arrival_time, engine_processes[i].start_time);
                engine_processes[i].turnaround_time = get_time_diff(engine_processes[i].arrival_time, engine_processes[i].end_time);
printf(GREEN "[DONE] %s finished safely.\n"RESET,engine_processes[i].name);
            }
        } 
else {
  printf(RED "[SKIP] Skipping %s to prevent potential Deadlock!\n" RESET, engine_processes[i].name);
engine_processes[i].pid = -1;
       
     }
}

    save_to_log(n, algo_label);
}

int main() {
    srand(time(NULL));
    run_engine();
    return 0;
}
