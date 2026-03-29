#include "wrapper.h"

#define MAX_SIZE 1024

//Big note! If you think the arguments makes no sense, you are allowed to change them, as long as the basic functionality is kept
//In case you run in to blocking issues with reading from the queue, the option O_NONBLOCK is a hot tip

int MQcreate (mqd_t * mq, char * name)
{
	struct mq_attr attributes;

	attributes.mq_flags = 0; //Blocking mode
	attributes.mq_maxmsg = 10; //Max amount of messages
	attributes.mq_msgsize = sizeof(Message); //Sets the size of the message,

	*mq = mq_open(name, O_CREAT | O_RDWR, 0666, &attributes); //Creates the message queue with read and write permissions
	if(*mq == (mqd_t)-1) {
		printf("Error opening message queue\n");
		return 0;
	}
	return 1;

}
int MQconnect (mqd_t * mq, char * name)
{
	*mq = mq_open(name, O_CREAT | O_RDWR, 0666, NULL); //Connects to an already open message queue
	if(*mq == (mqd_t)-1) {
		printf("Error connecting to message queue\n");
		return 0;
	}
	return 1;
}

/*
void * MQread (mqd_t mq, void ** buffer) //Task 2a
{
	//Receives the messages that was sent and stores it in the buffer variable
	if(mq_receive(mq, *buffer, MAX_SIZE, NULL) == -1){
		printf("Error receiving message\n");
	}
	return NULL;
}

int MQwrite (mqd_t mq, void * sendBuffer) //Task 2a
{
	//Sends the message from the sendBuffer argument
	if(mq_send(mq, sendBuffer, strlen(sendBuffer) + 1, 0) == -1) {
		printf("Error sending message\n");
		return 0;
	}
	return 1;

}*/

/**/
void * MQread (mqd_t mq, void ** buffer) //Task 2b
{
	//Receives the sent message and stores it in the buffer variable, the size is the struct we created
	if(mq_receive(mq, *buffer, sizeof(Message), NULL) == -1) {
        printf("Error receiving message\n");
    }
    return NULL;
}

int MQwrite (mqd_t mq, void * sendBuffer) //Task 2b
{
	//Sends a message with the size of the struct and the sendbuffer contains the struct
    size_t size = sizeof(*((Message*)sendBuffer));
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
		printf("Error closing message queue\n");
		return 0;
	}
	mq_unlink(name); //Marks the queue for deletion so it is removed when all processes/threads that are using it have closed it
	return 1;
}


