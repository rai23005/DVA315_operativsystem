#include <cairo.h>
#include <gtk/gtk.h>
#include <pthread.h>
#include <semaphore.h>
#include "wrapper.h"

#define DT 10
static void do_drawing(cairo_t *);
int x = 0;
int y = 0;
int x2 = 0;
GtkWidget *window;
GtkWidget *darea;
mqd_t mq;
sem_t *empty, *full;
char sqname[] = "/serverMessageQueue";
pthread_mutex_t list_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t read_mutex = PTHREAD_MUTEX_INITIALIZER;

pthread_t thread[100];
mqd_t clientMQs[100];
int numThreads = 0;

planet_type * planet_list = NULL;
void calculate_planet_pos(planet_type *p1);

void * planet_thread (void*args)
{
	planet_type * this_planet = (planet_type *)args;
	calculate_planet_pos(this_planet);
}
static gboolean on_draw_event(GtkWidget *widget, cairo_t *cr, //Draw event for cairo, will be triggered each time a draw event is executed
                              gpointer user_data)
{
    do_drawing(cr); //Launch the actual draw method
    return FALSE; //Return something
}

static void do_drawing(cairo_t *cr) //Do the drawing against the cairo surface area cr
{
    //------------------------------------------Insert planet drawings below-------------------------------------------
    planet_type *current = planet_list; // Pointer to head in the linked list
	cairo_set_source_rgb(cr, 0, 256, 0); // Set RGB source of cairo
	cairo_select_font_face(cr, "Purisa", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
	cairo_move_to(cr, 20, 30);
	cairo_show_text(cr, "Planet Visualization");
	int planetNumber;

	//Loop through all planets in the linked list and draw them
	while (current != NULL) {
		//Assign a number to each predetermined planet in order to set different colors
		if(strcmp(current->name, "Earth") == 0)
			planetNumber = 1;
		else if(strcmp(current->name, "Sun") == 0)
			planetNumber = 2;
		else if(strcmp(current->name, "Comet")== 0)
			planetNumber = 3;
		else if(strcmp(current->name, "Dying star")==0)
			planetNumber = 4;
		else planetNumber = 0; //default
		switch (planetNumber){
			case 0:
				cairo_set_source_rgb(cr, 0, 200, 0); //A shade of green
				break;
			case 1:
				cairo_set_source_rgb(cr, 0, 0, 255); //Blue
				break;
			case 2:
				cairo_set_source_rgb(cr, 255, 255, 0); //Yellow
				break;
			case 3:
				cairo_set_source_rgb(cr, 0, 0, 0); //Black
				break;
			case 4:
				cairo_set_source_rgb(cr, 255, 0, 0); //Red
				break;
			default:
				cairo_set_source_rgb(cr, 255, 255, 255); //White
				break;
		}
		if(current->mass <= 1000) { //Smaller planets, smaller radius
			cairo_arc(cr, current->sx, current->sy, 50, 0, 2 * 3.1415);
			cairo_fill(cr);
		}
		else { //Bigger planets, larger radius
			cairo_arc(cr, current->sx, current->sy, 100, 0, 2 * 3.1415);
			cairo_fill(cr);
		}

		current = current->next;
	}
    //------------------------------------------Insert planet drawings Above-------------------------------------------

}
GtkTickCallback on_frame_tick(GtkWidget * widget, GdkFrameClock * frame_clock, gpointer user_data) //Tick handler to update the frame
{
    gdk_frame_clock_begin_updating (frame_clock); //Update the frame clock
    gtk_widget_queue_draw(darea); //Queue a draw event
    gdk_frame_clock_end_updating (frame_clock); //Stop updating frame clock
}

void calculate_planet_pos(planet_type *p1)  //Function for calculating the position of a planet, relative to all other planets in the system
{
    planet_type *current = planet_list; //Poiinter to head in the linked list
    //Variable declarations
    double Atotx = 0;
    double Atoty = 0;
    double x = 0;
    double y = 0;
    double r = 0;
    double a = 0;
    double ax = 0;
    double ay = 0;

    double G = 6.67259 * pow(10, -11); //Declaration of the gravitational constant
    while (current != NULL) //Loop through all planets in the list
    {
        if (p1 != current) //Only update variables according to properties of other planets
        {
            x = current->sx - p1->sx;
            y = current->sy - p1->sy;
            r = sqrt(pow(x, 2.0) + pow(y, 2.0));
            a = G * (current->mass / pow(r, 2.0));

            ay = a * (y / r);
            ax = a * (x / r);

            Atotx += ax;
            Atoty += ay;

        }
        current = current->next;
    }
    p1->vx = p1->vx + (Atotx * DT); //Update planet velocity, acceleration and life
    p1->vy = p1->vy + (Atoty * DT);
    p1->sx = p1->sx + (p1->vx * DT);
    p1->sy = p1->sy + (p1->vy * DT);
    p1->life -= 1;
}

void insertPlanet(planet_type *new_planet) {
	new_planet->next = NULL; //Ensure termination in the while loop

	pthread_mutex_lock(&list_mutex); //Lock linked list when inserting new planet
	if(planet_list == NULL) {
		planet_list = new_planet; //If the list was empty, set the new planet as the first element
	} else {
		planet_type *current = planet_list;
		while(current->next != NULL){ //Iterate the linked list until the next element is empty and insert the new planet there
			current = current->next;
		}
		current->next = new_planet;
	}
	pthread_mutex_unlock(&list_mutex);
}

void removePlanet(char* planetName) {
    planet_type *current = planet_list, *prev = NULL; //Initialize the head and prev elements

    pthread_mutex_lock(&list_mutex);
    while (current != NULL) {
        if (strcmp(current->name, planetName) == 0) {
            if (prev == NULL) {
                planet_list = current->next; //if the planet was first in the list, set the next element to first
            } else {
                prev->next = current->next;
                //otherwise set the planet after the removed one to
                //be next after the planet before the removed one
            }
            pthread_mutex_unlock(&list_mutex); //Unlock if it was found
            free(current);
            return;
        }
        //move both the prev and head pointer to the next in the list until you find the correct planet
        prev = current;
        current = current->next;
    }
    pthread_mutex_unlock(&list_mutex); //Unlock if the planet was not found

    printf("Planet %s not found.\n", planetName);
}

void *separateConnection(void *arg) {
	char responseMessage[1024];
	int currentThread = numThreads; //To keep track of the current thread number even when the number of threads increases
	planet_type *planet = (planet_type*)arg;
	if(MQconnect(&clientMQs[currentThread], planet->pid)== 0){ //Connect to the client message queue named by their process ID
		printf("Error connection to mq\n");
		return NULL;
	}
	insertPlanet(planet); //Insert the planet into the database(linked list)
	printf("Displaying %s...\n", planet->name);

	int planetRadius = 50; //Standard radius
	if(planet->mass > 1000) planetRadius = 100; //Double for planets with more mass

	while(1) {
		usleep(100000);
		calculate_planet_pos(planet); //Update the planet position
		if(planet->life == 0){ //If the planet runs out of life, notify the specific client which planet that died
			printf("%s has died!\n", planet->name);
			snprintf(responseMessage, sizeof(responseMessage), "%s has died", planet->name);
			if(MQwrite(clientMQs[currentThread], &responseMessage)== 1){
				printf("Client %s has been notified that %s has died.\n", planet->pid, planet->name);
			}
			removePlanet(planet->name); //Remove the planet from the linked list
			break;
		}
		//Otherwise if the planet went out of the window, alert the specific client of the trespassing
		//Calculate when the planet has trespassed map boundaries based on the window size and planet radius on all possible sides
		else if(planet->sx <= -planetRadius || planet->sy <= -planetRadius || planet->sx >= (800+planetRadius) || planet->sy >= (600+planetRadius)) {
			printf("%s has trespassed map boundaries!\n", planet->name);
			snprintf(responseMessage, sizeof(responseMessage), "%s has trespassed the boundaries of the map.", planet->name);
			if(MQwrite(clientMQs[currentThread], &responseMessage)== 1){
				printf("Client %s has been notified that %s has trespassed map boundaries.\n", planet->pid, planet->name);
			}
			removePlanet(planet->name); //Remove the planet from the linked list
			break;
		}
	}
	return NULL;
}

void *server() {
	//Create the main server message queue
	if(MQcreate(&mq, sqname) == 0) {
		return NULL;
	}

	//Initialize the shared counting semaphore
	empty = sem_open("/empty", O_CREAT | O_RDWR, 0666, 100);
	full = sem_open("/full", O_CREAT | O_RDWR, 0666, 0);

	if (empty == SEM_FAILED || full == SEM_FAILED) {
		perror("sem_open failed");
		return NULL;
	}

	while(1) {
		//Wait for an available message
		sem_wait(full);

		//Allocate memory for each planet
		planet_type *planet = malloc(sizeof(planet_type)); // Allocate memory here for each new planet
		if(!planet) {
			printf("Memory allocation failed\n");
			break;
		}
		pthread_mutex_lock(&read_mutex); //Lock critical section in shared resources
		//Receive the planet
		MQread(mq, (void**)&planet);
		pthread_mutex_unlock(&read_mutex);
		printf("Planet received. Connecting to separate message queue...\n");
		sem_post(empty); //Alert that there is available room to send more

		//Create a separate thread for the new clients to communicate and keep track of the planet state
		if(pthread_create(&thread[numThreads], NULL, separateConnection, planet) != 0) {
			perror("Failed to create thread");
			free(planet);
		}
		numThreads++; //Increase the thread counter to keep each one unique
	}

	//Close and unlink the semaphores and message queues to free resources
	sem_close(empty);
	sem_close(full);
	sem_unlink("/empty");
	sem_unlink("/full");
	MQclose(&mq, sqname);
	mq_unlink(sqname);
	return NULL;
}

int main(int argc, char *argv[]) //Main function
{
    //----------------------------------------Variable declarations should be placed below---------------------------------
	pthread_t i_am_thread;
	pthread_t mainServerThread;

    //----------------------------------------Variable declarations should be placed Above---------------------------------

    //GUI stuff, don't touch unless you know what you are doing, or if you talked to me
    gtk_init(&argc, &argv); //Initialize GTK environment
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL); //Create a new window which will serve as your top layer
    darea = gtk_drawing_area_new(); //Create draw area, which will be used under top layer window
    gtk_container_add(GTK_CONTAINER(window), darea); //add draw area to top layer window
    g_signal_connect(G_OBJECT(darea), "draw",
                     G_CALLBACK(on_draw_event), NULL); //Connect callback function for the draw event of darea
    g_signal_connect(window, "destroy", //Destroy event, not implemented yet, altough not needed
                     G_CALLBACK(gtk_main_quit), NULL);

    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER); //Set position of window
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600); //Set size of window
    gtk_window_set_title(GTK_WINDOW(window), "GTK window"); //Title
    gtk_widget_show_all(window); //Show window
    gtk_widget_add_tick_callback(darea, on_frame_tick, NULL, 1); //Add timer callback functionality for darea
    //GUI stuff, don't touch unless you know what you are doing, or if you talked to me


    //-------------------------------Insert code for pthreads below------------------------------------------------
    if(pthread_create(&mainServerThread, NULL, server, NULL)!= 0){ //main thread
    	perror("Error creating server\n");
    }
    //-------------------------------Insert code for pthreads above------------------------------------------------


    gtk_main();//Call gtk_main which handles basic GUI functionality
    pthread_join(mainServerThread, NULL); //Join after the gtk window is initalized to make sure the thread does not block
    return 0;
}

