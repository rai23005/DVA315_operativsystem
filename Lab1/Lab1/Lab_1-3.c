/*
 ============================================================================
 Name        : Lab_1.c
 Author      : Jakob Danielsson
 Version     :
 Copyright   : Your copyright notice
 Description : Hello World in C, Ansi-style
 ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include "wrapper.h"
#include <pthread.h>
#include <stdbool.h>
#include <semaphore.h>
#include <unistd.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER; //Creates and initializes the mutex lock
pthread_cond_t cond = PTHREAD_COND_INITIALIZER; //Creates and initializes the wakeup signaler condition

int turn = 0; //Condition for being allowed to run
char queue_name[] = "/messageQueue"; //A globally accessibly name for the message queue
mqd_t mq; //The message queue variable
sem_t full, empty, messageQueueReady; //Globally accessible states for the semafores

void* firstThread(void* interval) { //Task 1.1
	int intervalMs = *(int*) interval;
	int nrOfTimes = 10;
	while(nrOfTimes < 10) { //prints 10 times with 1 second delay
		printf("Hello world!\n");
		usleep(intervalMs * 1000);
	}
	printf("Exiting first thread.\n");
	return NULL;
}

void* printHelloWorld(void* interval) { //Task 1.3
	int intervalMs = *(int*) interval;
	int nrOfTimes = 10;
	while(1) {

		pthread_mutex_lock(&lock); //Locks the resources before proceeding

		while(turn != 0){ //checks if it is their turn to run, if it is not it unlocks the lock and is put to wait for their turn
			pthread_cond_wait(&cond, &lock);
		}

		for(int i = 0; i < nrOfTimes; i++){ //Print the statement 10 times
			printf("Hello world!\n");
			usleep(intervalMs * 1000); //Modify the interval to match the usleep requirement to handle microseconds
		}
		turn = 1; //Change the turn
		pthread_cond_signal(&cond); //Signal that it is finished with its critical section
		pthread_mutex_unlock(&lock); //Unlocks the mutex
	}
	printf("Exiting world thread.\n");
	return NULL;
}

void* infiniteThread(void* interval) { //Task 1.2
	int intervalMs = *(int*) interval;
	printf("Entered infinite thread. \n");
	while(1){ //Runs infinitely
		printf("Hello Moon!\n");
		usleep(intervalMs * 1000); //Modify the interval to match the usleep requirement to handle microseconds
	}
	printf("Exiting infinite thread. \n");
	return NULL;
}

void* printHelloMoon(void* interval) { //Task 1.3
	//Same procedure as commented in printHelloWorld function
	int intervalMs = *(int*) interval;
	int nrOfTimes = 10;
	while(1) {

		pthread_mutex_lock(&lock);

		while(turn != 1) {
			pthread_cond_wait(&cond, &lock);
		}

		for(int i = 0; i < nrOfTimes; i++) {
			printf("Hello Moon!\n");
			usleep(intervalMs * 1000);
		}

		turn = 0;
		pthread_cond_signal(&cond);
		pthread_mutex_unlock(&lock);
	}
	printf("Exiting moon thread");
	return NULL;
}

/*void* server(){ //Task 2a
	if(MQcreate(&mq, queue_name) == 0){
		return NULL;
	}
	sem_post(&messageQueueReady); //Makes sure the messagequeue is created before unlocking the client thread to keep running
	char message[1024];

	sem_init(&full, 0, 0); //Checks if the queue is full
	sem_init(&empty, 0, 10); //Max 10 messages in the semaphore queue

	while(1){
		sem_wait(&empty); //Waits for room in the queue to send a new message

		printf("Server > Enter message to send: \n");
		fgets(message, 1024, stdin); //Gets the message from the user
		if(strcmp(message,"END\n")== 0){ //Compares the input to "END" for terminating condition
			printf("Server > Closing message queue.\n");
			MQclose(&mq, queue_name);
			break;
		}
		else{
			if(MQwrite(mq, message) != 0){ //Sends the message
				printf("Server > Message sent!\n");
			}
		}
		sem_post(&full); //Notifies that there a message available to be read
		usleep(2000*1000); //Some delay to view message as client
	}

	return NULL;
}

void* client(){ //Task 2a
	sem_wait(&messageQueueReady); //Waits for the message queue to be created before going
	if(MQconnect(&mq, queue_name) == 0){ //Joins the message queue
		return NULL;
	}

	size_t bufferSize = 1024;
	void *buffer = malloc(bufferSize); //Allocates space for the message
	if(!buffer){
		printf("Memory allocation failed\n");
		return NULL;
	}

	while(1){
		sem_wait(&full); //Waits for a new message to be available

		MQread(mq, &buffer); //Reads the message
		printf("Client > Received message from server: %s", (char*)buffer);

		if(strcmp(buffer, "END\n") == 0){
		//Checks if the message is end to terminate.
		//Not really useful since the thread will terminate when the server terminates in our implementation
			printf("Received END from server, exiting...\n");
			break;
		}
		sem_post(&empty); //Notifies that there is room (more room) to send new messages
	}
	free(buffer); //Frees the allocated space for the buffer when the loop is broken
	return NULL;
}*/



void* server(){ //Task 2b
	//Does the same as above but passes a struct instead, giving the user 2 prompts to enter information
	if(MQcreate(&mq, queue_name) == 0){
		return NULL;
	}
	sem_post(&messageQueueReady);
	Message msg;

	sem_init(&full, 0, 0);
	sem_init(&empty, 0, 10);

	while(1) {
        sem_wait(&empty);


        printf("Server > Enter message ID: \n");
        scanf("%d", &msg.id);
        getchar();

        printf("Server > Enter message to send: \n");
        fgets(msg.message, 1024, stdin);


        if(strcmp(msg.message, "END\n") == 0) {
            printf("Server > Closing message queue.\n");
            MQclose(&mq, queue_name);
            break;
        } else {
            if(MQwrite(mq, &msg) != 0) {
                printf("Server > Message sent!\n");
            }
        }
        sem_post(&full);
       	usleep(2000*1000);
    }

	return NULL;
}


void* client(){ //Task 2b
	//Same as other client function, but is able to read the message Struct, extracting multiple values from the message
	sem_wait(&messageQueueReady);
	if(MQconnect(&mq, queue_name) == 0){
		return NULL;
	}

	Message *msg = malloc(sizeof(Message));  //Allocate memory for Message struct
    if(!msg) {
        printf("Memory allocation failed\n");
        return NULL;
    }

    while(1) {
        sem_wait(&full);


        MQread(mq, (void**)&msg);


        printf("Client > Received message from server:\n");
        printf("ID: %d\n", msg->id);
        printf("Text: %s", msg->message);


        if(strcmp(msg->message, "END\n") == 0) {
            printf("Received END from server, exiting...\n");
            break;
        }
        sem_post(&empty);
    }
    free(msg);
	return NULL;
}

int main(int ac, char ** argv)
{
	//Part 1
	/*int intervalMs = 1000;
	int infiniteIntervalMs = 200;
	pthread_t thread;
	pthread_t thread1;
	pthread_t thread2;
	pthread_t thread3;

	if(pthread_create(&thread, NULL, firstThread, &intervalMs) != 0){
			printf("Error creating infinite thread");
	}

	//Creates the infinite thread and passes the interval as parameter
	if(pthread_create(&thread2, NULL, infiniteThread, &infiniteIntervalMs) != 0){
			printf("Error creating infinite thread");
	}

	//Creates the Hello world thread and passes the interval as parameter
	if(pthread_create(&thread1, NULL, printHelloWorld, &intervalMs) != 0) {
		printf("Error creating thread");
	}

	//Creates the hello moon thread that only prints 10 times at a time
	if(pthread_create(&thread3, NULL, printHelloMoon, &intervalMs) != 0) {
		printf("Error creating moon thread");
	}

	pthread_join(thread1, NULL); //Lets the hello world thread run until it is finished
	pthread_join(thread3, NULL);
	printf("Exiting main program.\n");*/

	//Part 2
	pthread_t serverThread;
	pthread_t clientThread;

	sem_init(&messageQueueReady, 0, 0); //Initialize the messageQueue semaphore

	if(pthread_create(&serverThread, NULL, server, NULL) != 0){
		printf("Error creating server thread\n");
	}

	if(pthread_create(&clientThread, NULL, client, NULL) != 0){
		printf("Error creating client thread\n");
	}

	pthread_join(serverThread, NULL); //Allows for the threads to run until "END" is passed as a message
	printf("Exiting main program.\n");
}
