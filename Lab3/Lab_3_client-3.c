/*
 ============================================================================
 Name        : Lab_3_client.c
 Author      : Jakob Danielsson
 Version     :
 Copyright   : Your copyright notice
 Description : Hello World in C, Ansi-style
 ============================================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include "wrapper.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#define SHARED_MEMORY_NAME "/clientCounter"
char sqname[] = "/serverMessageQueue";

//To keep track of separate message queues
mqd_t serverMQ;
mqd_t mq;
sem_t *empty, *full;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t client_mutex = PTHREAD_MUTEX_INITIALIZER;

int numOfThreads = 0;
pthread_t mainClientThread;
pthread_t listenerThread;

int getClientID() {
	int fd = shm_open(SHARED_MEMORY_NAME, O_CREAT | O_RDWR, 0666); //Creates or opens shared memory with a file-descriptor handle
	ftruncate(fd, sizeof(int)); //Sets size of shared memory to at least an INT

	//Initialize the shared memory variable to 0 and make sure you can read from and write to it
	int *counter = (int*)mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if(*counter == 0) *counter = 1; //Initialize first run
	int clientID = (*counter)++;
	munmap(counter, sizeof(int)); //Unmaps the resources from the current process, remains available in the shared memory
	close(fd);

	return clientID;
}

void* planetTracker(void *args){
	//Separate thread to continuously monitor message updates from the server

	char *updateMessage = malloc(1024); //Allocate some memory to store the message
	if(!updateMessage) {
		printf("Memory allocation failed\n");
		return NULL;
	}
	while(1) {
		pthread_mutex_lock(&client_mutex);
		MQread(mq, (void**)&updateMessage); //Read the message from the server
		pthread_mutex_unlock(&client_mutex);
		printf("\nServer update > %s\n", updateMessage);
		usleep(100000);
	}
	free(updateMessage);
	return NULL;
}

int main(void)
{
	int running = 1; //Flag
	int input;
	char pid[30];
	int threadID = getClientID(); //Get the ID of the unique client thread
	snprintf(pid, sizeof(pid), "/%d", threadID); //Convert into a string to store in the planet struct

	planet_type *planet = malloc(sizeof(planet_type)); //Allocate memory to store a planet, will be overwritten each iteration
	if (planet == NULL) {
		printf("Error allocating memory for planet\n");
		return EXIT_FAILURE;
	}

	//Open the shared counting semaphore to
	empty = sem_open("/empty", O_RDWR);
	full = sem_open("/full", O_RDWR);

	MQcreate(&mq, pid); //Create the unique client message queue

	if(MQconnect(&serverMQ, sqname) == 0){ //Attempts to join the server messageQueue
		return EXIT_FAILURE;
	}

	//Initialize the listener thread to receive server updates
	if(pthread_create(&listenerThread, NULL, planetTracker, NULL) != 0){
		perror("Error creating server\n");
	}
	while(1) {
		sem_wait(empty); //Wait for a free slot to send a message
		//Display options of what planet to send
		printf("Press 1 to send Earth\nPress 2 to send Sun\n");
		printf("Press 3 to send Comet\nPress 4 to send Dying star\n");
		printf("Press 5 to send a custom planet\nPress 6 to Exit\n");
		printf("Enter number: ");
		scanf("%d", &input);

		int c;
		while ((c = getchar()) != '\n' && c != EOF) {} //Clear input buffer

		switch (input){
			//Different choices of planets
			case 1:
				strcpy(planet->name, "Earth");
				planet->mass = 1000;
				planet->sx = 200;
				planet->sy = 300;
				planet->vx = 0;
				planet->vy = 0.008;
				planet->life = 100000000;
				strcpy(planet->pid, pid);
				break;
			case 2:
				strcpy(planet->name, "Sun");
				planet->mass = 100000000;
				planet->sx = 300;
				planet->sy = 300;
				planet->vx = 0;
				planet->vy = 0;
				planet->life = 100000000;
				strcpy(planet->pid, pid);
				break;
			case 3:
				strcpy(planet->name, "Comet");
				planet->mass = 1000;
				planet->sx = 500;
				planet->sy = 300;
				planet->vx = 0.1;
				planet->vy = 0;
				planet->life = 100000000;
				strcpy(planet->pid, pid);
				break;
			case 4:
				strcpy(planet->name, "Dying star");
				planet->mass = 1000000000;
				planet->sx = 500;
				planet->sy = 400;
				planet->vx = 0;
				planet->vy = 0;
				planet->life = 100;
				strcpy(planet->pid, pid);
				break;
			case 5:
				strcpy(planet->pid, pid);
				printf("Client %s > Enter planet name: ", planet->pid);
				fgets(planet->name, 20, stdin);
				size_t len = strlen(planet->name);
				if (len > 0 && planet->name[len - 1] == '\n') { //Clear the newline character from the name input
					planet->name[len - 1] = '\0';
				}
				printf("Client %s > Enter planet mass: ", planet->pid);
				scanf("%lf", &planet->mass);
				printf("Client %s > Enter amount of life for planet: ", planet->pid);
				scanf("%d", &planet->life);
				printf("Client %s > Enter planet starting X position: ", planet->pid);
				scanf("%lf", &planet->sx);
				printf("Client %s > Enter planet starting Y position: ", planet->pid);
				scanf("%lf", &planet->sy);
				printf("Client %s > Enter planet velocity on X-axis: ", planet->pid);
				scanf("%lf", &planet->vx);
				printf("Client %s > Enter planet velocity on Y-axis: ", planet->pid);
				scanf("%lf", &planet->vy);
				break;
			case 6:
				running = 0;
				printf("Terminating and cleaning up...\n");
				break;
			default:
				printf("Enter a valid numerical choice!\n");
				break;

		}
		if(running == 0)break; //The client chose to exit, quit and clean up
		pthread_mutex_lock(&mutex);
		if(MQwrite(serverMQ, planet) != 0){ //Sends the planet
			printf("%s sent!\n", planet->name);
		}
		pthread_mutex_unlock(&mutex);
		sem_post(full); //Alert that there is an available planet to read
	}

	//Free resources and unlink queues
	free(planet);
	MQclose(&mq, pid);
	mq_unlink(pid);
	MQclose(&serverMQ, sqname);
	sem_close(empty);
	sem_close(full);
	return 0;
}
