#include "wrapper.h"
#define MAX_SIZE 1024
/*
 * wrapper.c
 *
 *  Created on: Jan 20, 2020
 *      Author: student
 */

//Big note! If you think the arguments makes no sense, you are allowed to change them, as long as the basic functionality is kept
//In case you run in to blocking issues with reading from the queue, the option O_NONBLOCK is a hot tip

int MQcreate (mqd_t * mq, char * name)
{
	struct mq_attr attributes;

	attributes.mq_flags = 0; //Blocking mode
	attributes.mq_maxmsg = 10; //Max amount of messages
	attributes.mq_msgsize = sizeof(planet_type); //Sets the size of the message,

	*mq = mq_open(name, O_CREAT | O_RDWR, 0666, &attributes); //Creates the message queue with read and write permissions
	if(*mq == (mqd_t)-1) {
		printf("Error opening message queue: %s\n", name);
		return 0;
	}
	printf("Message queue: %s is open\n", name);
	return 1;

}
int MQconnect (mqd_t * mq, char * name)
{
	*mq = mq_open(name, O_RDWR); //Connects to an already open message queue
	if(*mq == (mqd_t)-1) {
		printf("Error connecting to message queue: %s\n", name);
		perror("ERROR");
		return 0;
	}
	printf("Connected to message queue: %s\n", name);
	return 1;
}

void * MQread (mqd_t mq, void ** buffer) 
{
	//Receives the sent message and stores it in the buffer variable
	if(mq_receive(mq, *buffer, sizeof(planet_type), NULL) == -1) {
        printf("Error receiving message\n");
    }
    return NULL;
}

int MQwrite (mqd_t mq, void * sendBuffer)
{
	//Sends a message with the size of the struct and the sendbuffer contains the struct
    size_t size = sizeof(planet_type);
    if(mq_send(mq, (char*)sendBuffer, size, 0) == -1) {
		perror("mg_send");
        printf("Error sending message\n");
        return 0;
    }
    return 1;
}

int MQclose(mqd_t * mq, char * name)
{
	if(mq_close(*mq) == -1){ //Closes the message queue
		printf("Error closing message queue: %s\n", name);
		return 0;
	}
	printf("Successfully closed message queue: %s\n", name);
	return 1;
}
