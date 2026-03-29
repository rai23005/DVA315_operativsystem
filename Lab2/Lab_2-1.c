typedef int buffer_item;
#define BUFFER_SIZE 5

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

#define DINING 1


//----------------------------------------PRODUCER CONSUMER SEGMENT----------------------------------------------
#define RAND_DIVISOR 100000000
#define TRUE 1

pthread_mutex_t mutex;

pthread_mutex_t forks[5]; //A separate mutex lock for each fork

sem_t full, empty;

/* the buffer */
buffer_item buffer[BUFFER_SIZE]={1,2,3,4,5};
int counter;
int ret;
int count=6;

pthread_t tid;       //Thread ID
pthread_attr_t attr; //Set of thread attributes

//void* dining_philosophers(void *param);
void *producer(void *param); /* the producer thread */
void *consumer(void *param); /* the consumer thread */
int remove_item(buffer_item *item);
int insert_item(buffer_item item);

void initializeData() {

    /* Create the mutex lock */
    pthread_mutex_init(&mutex, NULL);

    /* Create the full semaphore and initialize to 0 */
    ret = sem_init(&full, 0, 0);

    /* Create the empty semaphore and initialize to BUFFER_SIZE */
    ret = sem_init(&empty, 0, BUFFER_SIZE);

    /* Get the default attributes */
    pthread_attr_init(&attr);

    /* init buffer */
    counter = 0;
}

/* Producer Thread */
void *producer(void *param) {
    buffer_item item;

    printf("Producer created!\n");
    fflush(stdout);
    while(TRUE) {
        /* sleep for a random period of time */
        int rNum = rand() / RAND_DIVISOR;
        sleep(rNum);

        item = count++;
        sem_wait(&empty); //Wait for free spot in the resource pool, if it is full
        pthread_mutex_lock(&mutex);//If there a spot available to fill, lock the resource and insert new item

        if(insert_item(item)) {
            fprintf(stderr, " Producer %ld report error condition\n", (long) param);
	    fflush(stdout);
        }
        else {
            printf("producer %ld produced %d\n", (long) param, item);
        }
		fflush(stdout);
		pthread_mutex_unlock(&mutex);//Unlock after insertion is done
		sem_post(&full); //Alert that there is one more entry in the resource pool available to be read
    }
}

/* Consumer Thread */
void *consumer(void *param) {
    buffer_item item;

    while(TRUE) {
        /* sleep for a random period of time */
        int rNum = rand() / RAND_DIVISOR;
        sleep(rNum);

        sem_wait(&full); //Wait for an item to exist in the resource pool before reading
        pthread_mutex_lock(&mutex); //Lock the resource to avoid race-conditions

        if(remove_item(&item)) {
            fprintf(stderr, "Consumer %ld report error condition\n",(long) param);
	    fflush(stdout);
        }
        else {
            printf("consumer %ld consumed %d\n", (long) param, item);
        }
        pthread_mutex_unlock(&mutex); //Unlock after consuming
        sem_post(&empty); //Alert other threads that a new spot is free in the resource pool
    }
}

/* Add an item to the buffer */
int insert_item(buffer_item item) {
    /* When the buffer is not full add the item
     and increment the counter*/
    if(counter < BUFFER_SIZE) {
        buffer[counter] = item;
        counter++;
        return 0;
    }
    else { /* Error the buffer is full */
        return -1;
    }
}

/* Remove an item from the buffer */
int remove_item(buffer_item *item) {
    /* When the buffer is not empty remove the item
     and decrement the counter */
    if(counter > 0) {
        *item = buffer[(counter-1)];
        counter--;
        return 0;
    }
    else { /* Error buffer empty */
        return -1;
    }
}
//----------------------------------------PRODUCER CONSUMER SEGMENT----------------------------------------------

//----------------------------------------DINING PHILOSOPHERS SEGMENT--------------------------------------------
void *dining_philosophers(void *param) {
    int left = (long) param; //left fork, the number of the philosopher will be the left fork
    int right = ((long) param + 1) % 5; //right fork, the number of the philosopher + 1 modulo 5 will be the right fork

	while(1){
		usleep(100000); //10ms wait before attempting to pick up forks
		int rightForks = pthread_mutex_trylock(&forks[right]); //Attempt to pick up right fork by locking the mutex with that index

		if(rightForks==0)
		{
			//If successfully picked up the right fork, attempt to pick up the left fork by locking the mutex with that index
			printf ("Philosopher %ld has picked up their right fork\n", (long) param);
			int leftForks = pthread_mutex_trylock(&forks[left]);
			if(leftForks==0) {
				//If successfully picked up both forks, eat!
				printf ("Philosopher %ld has picked up both forks\n", (long) param);
				usleep(100000); //Simulate eating
				printf ("Philosopher %ld has eaten...\n", (long) param);
				//Drop both forks
				pthread_mutex_unlock(&forks[left]);
				pthread_mutex_unlock(&forks[right]);
				printf("Philosopher %ld has dropped both forks\n", (long) param);
			}
			else {
				printf ("Philosopher %ld's left fork was taken. Dropping right fork\n", (long) param);
				pthread_mutex_unlock(&forks[right]); //Drop right fork if left was taken
			}
		}
		else {
			//Alert that the right fork was taken from the start, the philosopher will try again later
			printf ("Philosopher %ld tried to grab their right fork. It was taken, will try again later\n", (long) param);
		}
	}
}
//----------------------------------------DINING PHILOSOPHERS SEGMENT--------------------------------------------
int main(int argc, char *argv[]) {
    long i;
    void * status;
    /* Verify the correct number of arguments were passed in */
    //if(argc != 4) {
    //    fprintf(stderr, "USAGE:./main.out <INT> <INT> <INT>\n");
    //}

    int mainSleepTime = 30;//atoi(argv[1]); /* Time in seconds for main to sleep */
    int numProd = 10; //atoi(argv[2]); /* Number of producer threads */
    int numCons = 3; //atoi(argv[3]); /* Number of consumer threads */

    int numPhilosopher = 5;

    //start dining philosophers
    if (DINING == 1)
    {
    	//Get the default thread attributes
    	pthread_attr_init(&attr);

    	for (int i = 1; i <= numPhilosopher; i++) {
    	    pthread_mutex_init(&forks[i], NULL); //Initialize each mutex with default attributes
    	}

    	//Create the philosopher threads
    	for(i = 1; i <= numPhilosopher; i++)
    	{
    	    pthread_create(&tid, &attr, dining_philosophers,(void*) i);
    	    //Create a thread with i being the integer identification of the philosopher
    	}
    	pthread_join(tid, &status); //Keeps the thread running


    	for (int i = 1; i <= numPhilosopher; i++) {
    	    pthread_mutex_destroy(&forks[i]); //Free allocated resources
    	}
    	/* Exit the program */
    	printf("Exit the program\n");


    }
    else //Start producer consumer
    {
    	initializeData();

    	/* Create the producer threads */
    	for(i = 0; i < numProd; i++)
    	{
    	    pthread_create(&tid,&attr,producer,(void*) i);
    	}

    	/* Create the consumer threads */
    	for(i = 0; i < numCons; i++)
    	{
    	    pthread_create(&tid,&attr,consumer, (void*) i);
    	}
    	pthread_join(tid, &status);
    	/* Sleep for the specified amount of time in milliseconds */
    	sleep(mainSleepTime);


    	/* Exit the program */
    	printf("Exit the program\n");
    }


    exit(0);
}
