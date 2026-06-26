#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/wait.h>
#include<string.h>

void handle_transaction(char *type)
{char src[50], dest[50] = "none"; 

    if (strcmp(type, "CREATE") == 0) {
        printf("\n( BANK_APP ) Creating New Account....\n");
        printf("Enter New Account Name (e.g., acc_C.txt): ");
        scanf(" %s", src);

        FILE *file = fopen(src, "w");
        if (file == NULL) {
            perror("[ERROR] Could not create account file");
            return;
        }
         float initial_balance;
        printf("Enter Initial Balance: ");
        scanf("%f", &initial_balance);
        
        fprintf(file, "Balance: %.2f\n", initial_balance); 
        fclose(file);
      
        printf("[SUCCESS] Account %s created with balance %.2f.\n", src, initial_balance);
        return; 
    }
    printf("\n( BANK_APP ) Processing %s....\n", type);
    printf("Enter Account (e.g., acc_A.txt): ");
    scanf(" %s", src);

    if (strcmp(type, "TRANSFER") == 0) {
        printf("Enter Destination Account: ");
        scanf(" %s", dest);
    }
     int pipefd[2]; 
    if (pipe(pipefd) == -1) {
             perror("Pipe failed");
        return;
    }
    pid_t pid = fork();
    if (pid == 0) {
       close(pipefd[1]);
        char pipe_str[10];
        sprintf(pipe_str, "%d", pipefd[0]);
       char *args[] = {"./transaction_logic", type, src, dest, pipe_str, NULL};
        execvp(args[0], args);
        perror("Exec failed"); 
        exit(1);
    }
    else {
        // Parent Process
        close(pipefd[0]); // Read end band

        char msg[100];
        sprintf(msg, "Transaction Request: %s for %s", type, src);
        write(pipefd[1], msg, strlen(msg) + 1); 
        
        close(pipefd[1]);
        wait(NULL);
    }
}
int main(){
int choice;
printf("\n------ CLOUD BANK---- ---");
    printf("\n1.Create new account.\n2. Transfer Money\n3. Deposit Cash\n4. Withdraw Cash\nChoice: ");
    scanf("%d", &choice);

    switch(choice) {
        case 1: handle_transaction("CREATE"); break;
        case 2: handle_transaction("TRANSFER"); break;
        case 3: handle_transaction("DEPOSIT"); break;
        case 4: handle_transaction("WITHDRAW"); break;
        default: printf("Invalid Choice.\n");
    }
    return 0;
}
