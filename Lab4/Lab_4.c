/*
 ============================================================================
 Name        : OSsched.c
 Author      : Jakob Danielsson
 Version     : 1.0
 Copyright   : Your copyright notice
 Description : RR scheduler simulator, Ansi-style
 ============================================================================
 */

#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<pthread.h>
#include<string.h>
#include<time.h>

#define sched_RR 1
#define sched_SJF 2
#define sched_MQ 3

#define QUEUE_SIZE 10
int sched_type = sched_MQ;
int finished = 0;
int context_switch_program_exit = 0;
int context_switch = 0;
int OS_cycles = 0;
int context_switches = 0;

typedef struct taskprop{
    int deadline;		//Deadline of a task, not necesarry to use
    int period;			//Periodicity of a task, not necesarry to use if you dont want to create a periodic scheduler such as rate monotonic. If you want to do this, talk with an assistant first
    int release_time;		//The time when a task is supposed to start, i.e., released from waiting queue
    int priority;		//Priority of task, can be used for the multiple queues
    int ID;			//ID, to distinguish different tasks from eachother
    int quantum;		//How long the task has left to execute
    int queue_size;
    struct taskprop * next;
    struct taskprop * previous;
} task;

task * ready_queue = NULL;
task * waiting_queue = NULL;
task * idle_task;
task* High = NULL;
task* Medium = NULL;
task* Low = NULL;
int last_task = 0;
int mediumCounter = 0;
int lowCounter = 0;


task tasks[QUEUE_SIZE]; //Queue
int activeTasks = 0;
int idleTasks = 0;

//Implementera insertfunktioner





//------------------Linked list functions------------------
void copy_task(task ** dest, task * src)		//Copies data of a task to another task
{
	task * temp = *dest;
	temp->ID = src->ID;
	temp->deadline = src->deadline;
	temp->release_time = src->release_time;
	temp->period = src->period;
	temp->priority = src->priority;
	temp->quantum = src->quantum;
	*dest = temp;
}



task* create(int ID, int deadline, int release_time, int period, int prio, int quantum, task* next)			//Creates a new task
{
    task* new_node = (task*)malloc(sizeof(task));
    if(new_node == NULL)
    {
        printf("Error creating a new node.\n");
        exit(0);
    }
    new_node->ID = ID;
    new_node->deadline = deadline;
    new_node->release_time = release_time;
    new_node->period = period;
    new_node->priority = prio;
    new_node->quantum = quantum;
    new_node->next = next;
    return new_node;
}
task * enqueue(task * head, task data)			//Appends a task to a list
{
    /* go to the last node */
    task *cursor = head;
    if (cursor == NULL)
    {
    	head =  create(data.ID, data.deadline, data.release_time, data.period, data.priority, data.quantum ,NULL);
    }
    else
    {
    	while(cursor->next != NULL)
    	{
    		cursor = cursor->next;
    	}
    /* create a new node */
    	task* new_node =  create(data.ID, data.deadline, data.release_time, data.period, data.priority, data.quantum ,NULL);
    	cursor->next = new_node;
    }
    return head;
}


task * pop(task * head)			//Removes the first element of a list
{
    if(head == NULL)
        return NULL;
    task *front = head;
    head = head->next;
    front->next = NULL;
    /* is this the last node in the list */
    if(front == head)
        head = NULL;
    free(front);
    return head;
}

task * remove_back(task* head)			//Removes the back of a list
{
    if(head == NULL)
        return NULL;

    task *cursor = head;
    task *back = NULL;
    while(cursor->next != NULL)
    {
        back = cursor;
        cursor = cursor->next;
    }
    if(back != NULL)
        back->next = NULL;

    /* if this is the last node in the list*/
    if(cursor == head)
        head = NULL;

    free(cursor);

    return head;
}


task * remove_node (task* head,task* nd)
{
    /* if the node is the first node */
    if(nd == head)
    {
        head = pop(head);
        return head;
    }

    /* if the node is the last node */
    if(nd->next == NULL)
    {
        head = remove_back(head);
        return head;
    }

    /* if the node is in the middle */
    task* cursor = head;
    while(cursor != NULL)
    {
        if(cursor->next == nd)
            break;
        cursor = cursor->next;
    }

    if(cursor != NULL)
    {
    	task* tmp = cursor->next;
        cursor->next = tmp->next;
        tmp->next = NULL;
        free(tmp);
    }
    return head;
}
task * first_to_last (task * head)
{
	if (head==NULL)
		return NULL;
	if (head->next == NULL)
		return head;

	task * new_front = head->next;
	task* cursor = new_front;
	while(cursor->next != NULL)
	{
		cursor = cursor->next;
	}
	cursor->next = head;
	head->next=NULL;
	return new_front;

}
//------------------Reads a taskset from file and inserts them to ready queue------------------
void readTaskset_n(char * filepath)
{
	FILE *reads;											//File handle
	char * sp = "/home/student/Desktop/Labs_material/taskset.txt";								//File path
    reads=fopen(sp, "r");									//Open file
    task * data_struct = malloc(sizeof(task));				//Allocate data
    if (reads==NULL) {										//If reading fails, return
      	perror("Error");
       	return;
   	}
    else
	{
	    while(!feof(reads))									//Iterate through file
		{
			fscanf(reads,"%d %d %d %d %d %d\n", &data_struct->deadline, &data_struct->period, &data_struct->release_time, &data_struct->priority, &data_struct->ID, &data_struct->quantum);
			waiting_queue=enqueue(waiting_queue, *data_struct);	//Read file and add it to the waiting queue
        }
    }
    free(data_struct);										//Free the struct
}

//------------------Wake up task - moves tasks from waiting queue to ready queue------------------
void OS_wakeup_n()
{
	if (waiting_queue == NULL)			//If waiting queue is empty, return
	{
		return;
	}
	task * temp = waiting_queue;		//Handle to head of waiting queue
	while (temp != NULL)				//Iterate through waiting queue
	{
		if (OS_cycles >= temp->release_time)		//If the OS clock is greater or equal to the release time of a task, append it to the ready queue
		{
			ready_queue=enqueue(ready_queue, *temp);				//Enqueue the task
			waiting_queue=remove_node(waiting_queue, temp);		//Remove the task from the waiting queue
			temp = waiting_queue;								//Set our iterator to the new waiting queue
		}
		else
		{
			temp = temp->next;									//Iterate the list...
		}
	}
}

//------------------Scheduler, returns the task to be executed ------------------
task * scheduler_n()
{
	if (ready_queue != NULL)			//If the ready queue isn't empty, we have tasks ready to be returned from the scheduler
	{
		if (sched_type == sched_RR) 		//Here is the round robin (RR) scheduler, in the RR case, we just return the first element of the ready queue
		{
			return ready_queue;
		}
		if (sched_type == sched_SJF) {		//Here is where you implement your SJF scheduling algorithm
			task *current = ready_queue; //Pointer to head of list
			task* previous = ready_queue->previous; //Initialize prev pointer
			task *shortestJob = current; // Initialize with the first task

			//Iterate through the queue to find the shortest job based on quantum
			while (current != NULL) {
				if (current->quantum < shortestJob->quantum) {
					shortestJob = current;  //Update the shortest job
					//Keep track of the shortest job task position in the list
					shortestJob->previous = previous;
					shortestJob->next = current->next;
				}
				previous = current; //Keeping track of the previous for future pointer reassignment
				current = current->next; //Move to the next task in the ready queue
			}
			//If the shortest job is not already at the front, move it to the front
			if (shortestJob != ready_queue) {
				//Reassign the next pointer of the task before the shortest job to
				//point to the task after shortest job
				if (shortestJob->previous != NULL) {
					shortestJob->previous->next = shortestJob->next;
				}
				//Reassign the previous pointer of the task after shortest job to
				//point to the task before shortest job
				if (shortestJob->next != NULL) {
					shortestJob->next->previous = shortestJob->previous;
				}
				//Next pointer of the shortest job becoming is assigned to the former head
				shortestJob->next = ready_queue;
				if (ready_queue != NULL) {
					//The previous pointer of the former head of the list is assigned to shortest job
					ready_queue->previous = shortestJob;
				}
				//Previous pointer of head is NULL because it is first
				shortestJob->previous = NULL;
				ready_queue = shortestJob;  //Update the head of the queue
			}
			return ready_queue;
		}
		if (sched_type == sched_MQ) 		//Here is where you implement your MQ scheduling algorithm,
		{
			//Temporary variable for iterating of the ready_queue
			task* current = ready_queue;
			while(current != NULL) {
				//If the release of the current task in the list is the same as the clock cycle it
				//means it was just released and should be put in the high prio queue
				if(current->release_time == OS_cycles) {
					printf("Task %d was inserted into the high prio queue!\n", current->ID);
					High = enqueue(High, *current);
				}
				current = current->next; //Iterate the ready_queue
			}

		/*----- Printing the contents of the queues to display the priority process below ------*/
			task* temp = High;
			while(temp != NULL) {
				printf("High Queue - ID: %d, Quanta left %d\n", temp->ID, temp->quantum);
				temp = temp->next;
			}

			task* temp2 = Medium;
			while(temp2 != NULL) {
				printf("Medium Queue - ID: %d, Quanta left %d\n", temp2->ID, temp2->quantum);
				temp2 = temp2->next;
			}

			task* temp3 = Low;
			while(temp3 != NULL) {
				printf("Low Queue - ID: %d, Quanta left %d\n", temp3->ID, temp3->quantum);
				temp3 = temp3->next;
			}
		/* ---- Printing the contents of the queues to display the priority process above ------*/

			if(High != NULL) {
				//Set the head of the High-Prio list to a temporary variable
				task* firstHigh = High;
				//Remove the first task from the list because they only have quantum 1 in this list
				High = pop(High);
				//If the task is finished after 1 execution, do not move it to Medium-Prio queue
				if(firstHigh->quantum <= 1){
					return firstHigh;
				}
				//Append the element to the Medium-Prio queue
				Medium = enqueue(Medium, *firstHigh);
				printf("Task %d executed once and was moved into the medium prio queue!\n", firstHigh->ID);
				return firstHigh;
			}

			if(Medium != NULL) {
				task* firstMedium = Medium;
				//If the task is finished after the coming execution,
				//reset the counter and pop it from the Medium-Prio queue
				if(firstMedium->quantum <= 1){
					Medium = pop(Medium);
					mediumCounter = 0;
					return firstMedium;
				}
				//Increase counter to keep track of number of executions
				mediumCounter++;
				//If the task has executed twice in Medium-Prio queue, move it to Low-Prio queue
				if(mediumCounter == 2) {
					Medium = pop(Medium); //Remove head of the list
					printf("Task %d has run twice and was moved into the low prio queue!\n", firstMedium->ID);
					Low = enqueue(Low, *firstMedium); //Append to Low-Prio queue
					mediumCounter = 0; //Reset counter
				}
				return firstMedium;
			}

			if(Low != NULL) {
				task* firstLow = Low;
				//Same as Medium-Prio, remove and reset if the task finishes in the coming execution
				if(firstLow->quantum <= 1) {
					Low = pop(Low);
					lowCounter = 0;
					return firstLow;
				}
				lowCounter++; //Update counter
				if(lowCounter == 4) {
					Low = pop(Low); //After 4 executions, remove from front and append to back of Low-Prio queue
					printf("Task %d has run 4 times and was reassigned to the back of the low prio queue!\n", firstLow->ID);
					//Append to the back of Low-Prio list to give other task execution time
					Low = enqueue(Low, *firstLow);
					lowCounter = 0; //Reset counter
				}
				return firstLow;
			}
		}
	}
	else						//If the ready queue is empty, the operating system must have something to do, therefore we return an idle task
	{
		idle_task->quantum++;			//Make sure that the idle task doesn't run out of quantum
		printf("RETURNED IDLE TASK");
		return idle_task;			//Return the idle task
	}
	return NULL;
}
//------------------ Dispatcher executes the task ------------------
void dispatch_n(task* exec)
{
	if (exec->ID != last_task) //If the pointer of the last executing task is not equal to the newly executing task a context switch has occurred
	{
		context_switches++; //Increase the context switches
		last_task = exec->ID; //Change the pointer of the currently executing task
	}

	exec->quantum--; //Decrease the time quantum of a task, i.e. run the task

	if (exec->quantum > 0)
	{
		if (exec == idle_task)
		{
			// Print
			printf("Idle task is executing - Total context switches: %d \n", context_switches);
		}
		else
		{
			// Print task info
			//Added another newline for readability
			printf("Task %d is executing with %d quanta left - Total context switches: %d \n\n", exec->ID, exec->quantum, context_switches);
		}
		ready_queue = first_to_last(ready_queue); //Re-sort ready queue
	}
	else
	{
		//Added another newline for readability
		printf("Task %d has executed and finished its quanta - Total context switches: %d \n\n", exec->ID, context_switches);	//Printout task info
		ready_queue->release_time = ready_queue->release_time+ready_queue->period;
		waiting_queue = enqueue(waiting_queue, *ready_queue); 			//Add the finished task to the waiting queue
		ready_queue = pop(ready_queue); 						//Pop the finished task from ready queue
	}
}

int main(int argc, char **argv)
{
	char * fp = "hej";			//File path to taskset
	readTaskset_n(fp); 			//Read taskset
	task * task_to_be_run; 		//Return taskset from scheduler
	idle_task = create(1337, 0, 0, 0, 0, 200000000, NULL);  //Create a dummy idle task
	while (1)
	{
		OS_wakeup_n();						//Wake up sleeping tasks
		task_to_be_run = scheduler_n();		//Fetch the task to be run
		dispatch_n(task_to_be_run);			//Dispatch the task to be run
		OS_cycles++;						//Increment OS clock
		usleep(1000000);					//Sleep so we dont get overflown with output
	}
}
