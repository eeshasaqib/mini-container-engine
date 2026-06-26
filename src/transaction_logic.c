#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h> 
#define BLUE    "\x1b[34m"
#define RESET   "\x1b[0m"

float read_balance(char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) return -1.0;
    
    int fd = fileno(file);
    flock(fd, LOCK_EX); 
    printf("[SYNC] File locked for safe reading...\n");

    float balance;
    if (fscanf(file, "Balance: %f", &balance) != 1) {
        flock(fd, LOCK_UN);
        fclose(file);
        return -1.0;
    }
    
    flock(fd, LOCK_UN); 
    printf("[SYNC] File unlocked after reading.\n");
    fclose(file);
    return balance;
}

void write_balance(char *filename, float balance) {
    FILE *file = fopen(filename, "w");
    if (file != NULL) {
        int fd = fileno(file);
        flock(fd, LOCK_EX); 
        printf("[SYNC] Writing to file safely...\n");

        fprintf(file, "Balance: %.2f\n", balance);
        
        flock(fd, LOCK_UN); 
        fclose(file);
    }
}

int main(int argc, char *argv[]) {
  
    if (argc < 5) {
        printf("[ERROR] Incomplete arguments for transaction logic.\n");
        return 1;
    }

    char *type = argv[1];
    char *src = argv[2];
    char *dest = argv[3];
    int pipe_fd = atoi(argv[4]); 

  
    char buffer[100];
    if (read(pipe_fd, buffer, sizeof(buffer)) > 0) {
        printf(BLUE "[IPC] Received via Pipe: %s\n" RESET, buffer);
    }
    close(pipe_fd); 

    
    float src_balance = read_balance(src);
    if (src_balance < 0) {
        printf("[ERROR] Could not read source account: %s\n", src);
        return 1;
    }

    float amount;
    if (strcmp(type, "TRANSFER") == 0) {
        printf("Enter amount to transfer: ");
        scanf("%f", &amount);

        if (amount > src_balance) {
            printf("[ERROR] Insufficient funds in %s!\n", src);
        } else {
            float dest_balance = read_balance(dest);
            if (dest_balance < 0) {
                printf("[ERROR] Destination account %s not found!\n", dest);
            } else {
                write_balance(src, src_balance - amount);
                write_balance(dest, dest_balance + amount);
                printf("[SUCCESS] Transferred %.2f from %s to %s\n", amount, src, dest);
            }
        }
    } 
    else if (strcmp(type, "DEPOSIT") == 0) {
        printf("Enter amount to deposit: ");
        scanf("%f", &amount);
        write_balance(src, src_balance + amount);
        printf("[SUCCESS] Deposited %.2f into %s.\n", amount, src);
    } 
    else if (strcmp(type, "WITHDRAW") == 0) {
        printf("Enter amount to withdraw: ");
        scanf("%f", &amount);
        if (amount > src_balance) {
            printf("[ERROR] Insufficient funds!\n");
        } else {
            write_balance(src, src_balance - amount);
            printf("[SUCCESS] Withdrew %.2f from %s.\n", amount, src);
        }
    }

    return 0;
}
