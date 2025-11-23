#include <stdio.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h> 

void no_interrupt_sleep(int sec)
{
    struct timespec req, rem;

    req.tv_sec = sec;  
    req.tv_nsec = 0; 

    while(nanosleep(&req, &rem) == -1)
        if(errno == EINTR)
            req = rem;
}

//create global sigs
volatile sig_atomic_t msg_num_core1 = 0;
volatile sig_atomic_t msg_num_core2 = 0;
volatile sig_atomic_t msg_num_core3 = 0;

//Atomically increments the message counter when Core 1 finishes a task
void handle_core1_done(){
    msg_num_core1+=1;
}
//Atomically increments the message counter when Core 2 finishes a task
void handle_core2_done(){
    msg_num_core2+=1;
}
//Atomically increments the message counter when Core 3 finishes a task
void handle_core3_done(){
    msg_num_core3+=1;
}

int main(int argc, char *argv[]){
    //Allows printf statements to print
    setbuf(stdout, NULL);

    //Two arguements
    int numTasks, numBits;

    //Make sure we only get two arguements the first arguement is the name of file
    if(argc==3){
            numTasks = atoi(argv[1]);
            printf("Number of Tasks: %i\n", numTasks);
            numBits = atoi(argv[2]);
            printf("Number of Bits: %i\n", numBits);
    }
    else{
        printf("Wrong number of arguements");
        return 0;
    }
    
    //create pipe array
    int main_to_core1[2], core1_to_main[2];
    int main_to_core2[2], core2_to_main[2];
    int main_to_core3[2], core3_to_main[2];
    //write is 1 read is 0
    
    //Creates pipes for Core1
    if(pipe(main_to_core1)==-1){
        perror("pipe creation for core1 failed");
        exit(1);
    }
    if(pipe(core1_to_main)==-1){
        perror("pipe creation for core1 failed");
        exit(1);
    }

    //Creates pipes for Core2
    if(pipe(main_to_core2)==-1){
        perror("pipe creation for core2 failed");
        exit(1);
    }
    if(pipe(core2_to_main)==-1){
        perror("pipe creation for core2 failed");
        exit(1);
    }

    //Create pipes for Core3
    if(pipe(main_to_core3)==-1){
        perror("pipe creation for core1 failed");
        exit(1);
    }
    if(pipe(core3_to_main)==-1){
        perror("pipe creation for core2 failed");
        exit(1);
    }

    struct sigaction s1,s2,s3;
    
    //signal handler for core 1 
    s1.sa_handler = handle_core1_done;
    sigaction(SIGRTMIN+0, &s1, NULL); 
    
    //signal handler for core 2
    s2.sa_handler = handle_core2_done;
    sigaction(SIGRTMIN+1, &s2, NULL);  
    
    //signal handler for core 3
    s3.sa_handler = handle_core3_done;
    sigaction(SIGRTMIN+2, &s3, NULL); 

    //process ID for three subprocesses
    pid_t pid1, pid2, pid3;

    //This is core1_to_main
    //We need to read main to core1
    //We need to write core1 to main

    /*
    CORE 1 
    reads task from main, does bitwise operations, and sends result back. It also sends signal when done.
    */
    pid1 = fork();

    //Checks fork was sucessful
    if(pid1<0){
        perror("fork failed");
        exit(1);
    }

    if(pid1==0){

        //close all unused pipes
        close(core1_to_main[0]);
        close(main_to_core1[1]);

        close(main_to_core2[0]);
        close(main_to_core2[1]);
        close(main_to_core3[0]);
        close(main_to_core3[1]);

        close(core2_to_main[0]);
        close(core2_to_main[1]);
        close(core3_to_main[0]);
        close(core3_to_main[1]);

        //allows 100 characters
        char task[100];

        //reading what main sent to core1
        //We do while loop so it continouly waits
        while(1){
            printf("Core 1: Waiting for task...\n");
            int bytes_read = read(main_to_core1[0], task, sizeof(task));

            //checks that the read works
            if(bytes_read<0){
                perror("read failed");
                exit(1);
            }

            //ends loop if we have no more tasks
            if(bytes_read == 0){
                printf("Core 1: Pipe closed, exiting\n");
                break;
            }

            printf("Core 1: Received task: %s\n", task);

            //Extracting int values
            int task_id, n;
            sscanf(task, "%d_%d", &task_id, &n);
            printf("Core 1: task_id=%d, n=%d\n", task_id, n);

            no_interrupt_sleep(1);

            //Does the bitwise operations
            int result = task_id & ((1<<n)-1);
            printf("Core 1: Result=%d\n", result);

            //writing to main
            int write_bytes = write(core1_to_main[1], &result, sizeof(int));

            //Checks if write works
            if(write_bytes<0){
                perror("Core1 write failed");
                exit(1);
            }
            printf("Core 1: Sent result back to main\n");

            //Sends signal when done
            kill(getppid(), SIGRTMIN+0);
             printf("Core 1: Sent signal to main process\n");
        }

        close(main_to_core1[0]);
        close(core1_to_main[1]);

        return 0;
    }

    /*
    CORE 2 
    reads task from main, does bitwise operations, and sends result back. It also sends signal when done.
    */
    pid2 = fork();

    //This checks if fork failed
    if(pid2<0){
        perror("fork failed");
        exit(1);
    }
    if(pid2==0){

        //close unused pipes
        close(core1_to_main[0]);
        close(core1_to_main[1]);
        close(main_to_core1[0]);
        close(main_to_core1[1]);

        close(core2_to_main[0]);
        close(main_to_core2[1]);

        close(main_to_core3[0]);
        close(main_to_core3[1]);
        close(core3_to_main[0]);
        close(core3_to_main[1]);

        //allows 100 characters
        char task[100];

        //reading what main sent to core2
        //We do while loop so it continouly waits
         while(1){
            printf("Core 2: Waiting for task...\n");
            int bytes_read = read(main_to_core2[0], task, sizeof(task));

            //Checks if the read works
            if(bytes_read<0){
                perror("read failed");
                exit(1);
            }

            //If there is no more tasks and we break from loop 
            if(bytes_read == 0){
                printf("Core 2: Pipe closed, exiting\n");
                break;
            }


            printf("Core 2: Received task: %s\n", task);

            //Extracting the int values
            int task_id, n;
            sscanf(task, "%d_%d", &task_id, &n);
            printf("Core 2: task_id=%d, n=%d\n", task_id, n);

            no_interrupt_sleep(1);

            //Doing the bitwise operations
            int result = task_id & ((1<<n)-1);
            printf("Core 2: Result=%d\n", result);

            //writing to main
            int write_bytes = write(core2_to_main[1], &result, sizeof(int));
            
            //Checks if the write worked
            if(write_bytes<0){
                perror("Core2 write failed");
                exit(1);
            }
            printf("Core 2: Sent result back to main\n");

            //Send signal when does
            kill(getppid(), SIGRTMIN+1);
             printf("Core 2: Sent signal to main process\n");
        }

        close(main_to_core2[0]);
        close(core2_to_main[1]);

        return 0;
    }

    /*
    CORE 3
    reads task from main, does bitwise operations, and sends result back. It also sends signal when done.
    */
    pid3 = fork();

     //This checks if fork failed
    if(pid3<0){
        perror("fork failed");
        exit(1);
    }

    if(pid3==0){

        //Close the unused pipes
        close(core1_to_main[0]);
        close(core1_to_main[1]);
        close(main_to_core1[0]);
        close(main_to_core1[1]);

        close(core2_to_main[0]);
        close(core2_to_main[1]);
        close(main_to_core2[0]);
        close(main_to_core2[1]);

        close(main_to_core3[1]);
        close(core3_to_main[0]);

        //allows 100 characters
        char task[100];

        //reading what main sent to core3
        //We do while loop so it continouly waits
         while(1){
            printf("Core 3: Waiting for task...\n");
            int bytes_read = read(main_to_core3[0], task, sizeof(task));

            //checks that what it is reading is valid
            if(bytes_read<0){
                perror("read failed");
                exit(1);
            }
            
            //If there is nothing else we close
            if(bytes_read == 0){
                printf("Core 3: Pipe closed, exiting\n");
                break;
            }

            printf("Core 3: Received task: %s\n", task);

            //Extract the int values
            int task_id, n;
            sscanf(task, "%d_%d", &task_id, &n);
            printf("Core 3: task_id=%d, n=%d\n", task_id, n);

            no_interrupt_sleep(1);

            //Does the bitwise operations
            int result = task_id & ((1<<n)-1);
            printf("Core 3: Result=%d\n", result);

            //writing to main
            int write_bytes = write(core3_to_main[1], &result, sizeof(int));

            //This makes sure that the write is valid
            if(write_bytes<0){
                perror("Core3 write failed");
                exit(1);
            }
            printf("Core 3: Sent result back to main\n");

            //sends signal when it is done
            kill(getppid(), SIGRTMIN+2);
             printf("Core 3: Sent signal to main process\n");
        }

        close(main_to_core3[0]);
        close(core3_to_main[1]);

        return 0;
    }

    //MAIN NOW
    printf("Main: All core subprocesses created\n");

    close(main_to_core1[0]);
    close(core1_to_main[1]);
    close(main_to_core2[0]);
    close(core2_to_main[1]);
    close(main_to_core3[0]);
    close(core3_to_main[1]);

    printf("ABOUT TO ENTER WHILE LOOP\n");

    //Use an array with 3 indices to keep track if cores are busy or not
    char busy[3] = {0,0,0};
    int completed = 0;
    int next_task = 0;

    //Creates an array for the results
    int* core1_results = malloc(numTasks * sizeof(int));
    int* core2_results = malloc(numTasks * sizeof(int));
    int* core3_results = malloc(numTasks * sizeof(int));

    //Set indices
    int core1_count = 0;
    int core2_count = 0;
    int core3_count = 0;
    
    //we need two pointers because it is possible to move on to next tasks, so we are not limited by the number of tasks that we completed
    while(completed<numTasks){

        printf("Main: Loop iteration - completed=%d, next_task=%d\n", completed, next_task);
        printf("Main: Signal counts - core1=%d, core2=%d, core3=%d\n", 
               msg_num_core1, msg_num_core2, msg_num_core3);
        
        //We obtained a signal from the first core
        if(msg_num_core1>0){
            //We read from the result and put it in the core 1 result
            //We decrement the msg_num_core1 so it doesn't run again
            //And we know the task completed so we increment completed
            //We mark this as idle again
            int result;
            read(core1_to_main[0], &result,sizeof(int));
            printf("Main got result from Core1: %d\n", result);
            core1_results[core1_count++] = result;
            msg_num_core1-=1;
            busy[0] = 0;
            completed++;
            printf("Main: Core 1 is now idle (completed=%d)\n", completed);
        }
        if(msg_num_core2>0){
            int result;
            read(core2_to_main[0], &result,sizeof(int));
            printf("Main got result from Core2: %d\n", result);
            core2_results[core2_count++] = result;
            msg_num_core2-=1;
            busy[1] = 0;
            completed++;
            printf("Main: Core 2 is now idle (completed=%d)\n", completed);
        }
        if(msg_num_core3>0){
            int result;
            read(core3_to_main[0], &result,sizeof(int));
            printf("Main got result from Core3: %d\n", result);
            core3_results[core3_count++] = result;
            msg_num_core3-=1;
            busy[2] = 0;
            completed++;
            printf("Main: Core 3 is now idle (completed=%d)\n", completed);
        }

        //This is the n
        while(next_task < numTasks){
            int assigned = 0;

            //Creates the random n for the tasks
            int n = (rand() % numBits) + 1;
            char task[100];

            //i is the task_id
            //use sprintf to get the values of the int to a string
            sprintf(task, "%d_%d", next_task, n);

            if(busy[0] ==0){
                //We have to include one for the null terminator so the process knows where the string ends
                //We are writing to the cores now and mark this specific core busy
                write(main_to_core1[1], task, strlen(task)+1);
                printf("Main: Assigning task %s to Core 1\n", task);
                busy[0] = 1;
                next_task++;
                assigned = 1;
            }
            else if(busy[1]==0){
                write(main_to_core2[1], task, strlen(task)+1);
                printf("Main: Assigning task %s to Core 2\n", task);
                busy[1] = 1;
                next_task++;
                assigned = 1;
            }
            else if(busy[2]==0){
                write(main_to_core3[1], task, strlen(task)+1);
                printf("Main: Assigning task %s to Core 3\n", task);
                busy[2] = 1;
                next_task++;
                assigned = 1;
            }

            //None of the tasks were assigned so all cores are busy and we break and see if any are available
            if(assigned==0){
                printf("Main: All cores busy, waiting for results...\n");
                break;
            }

        }

    }

    printf("Main: All tasks completed\n");
    
    // Close write ends of pipes to signal no more tasks
    printf("Main: Closing pipes to cores\n");
    close(main_to_core1[1]);
    close(main_to_core2[1]);
    close(main_to_core3[1]);
    
    // Close remaining pipes
    close(core1_to_main[0]);
    close(core2_to_main[0]);
    close(core3_to_main[0]);
    
    int num_children = 3;
    for (int i = 0; i < num_children; i++) {
        wait(NULL);
    }

    no_interrupt_sleep(1);
    
    printf("Core 1: ");
    for(int i = 0; i < core1_count; i++){
        printf("%d, ", core1_results[i]);
    }

    printf("\n");
    
    printf("Core 2: ");
    for(int i = 0; i < core2_count; i++){
        printf("%d, ", core2_results[i]);
    }

    printf("\n");

    printf("Core 3: ");
    for(int i = 0; i < core3_count; i++){
        printf("%d, ", core3_results[i]);
    }

    printf("\n");

    printf("Main: Program complete\n");
    
    return 0;
    
}
