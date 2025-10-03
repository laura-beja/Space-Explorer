#include "space_explorer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VISITED_PLANETS_BEFORE_BFS 7	// Number of random planets to visit before implementing the BFS
#define MAX_QUEUE_SIZE 100				// Maximum size of the queue
#define HASH_TABLE_SIZE 1000			// Size of hash table

// Struct storing state information
typedef struct stateinfo
{
    unsigned int *visited;             // Array for tracking visited planets
    int num_visited;                   // Number of visited planets
    double *visited_distances;         // Array for tracking distances from mixer for visited planets
    unsigned int crt_planet;          // Current planet id
    int hops_count;                    // Number of hops done
} StateInfo;

// Struct storing queue information for BFS 
typedef struct queue
{
    unsigned int planets[MAX_QUEUE_SIZE];
    int front;
    int rear;
} Queue;

// Function prototypes
void bfs(Planet *start_planet, StateInfo *state);
void free_memory(void *ship_state);
 

// This is a hash function to map planet IDs to array indices
int hash(unsigned int planet_id) 
{
    return planet_id % HASH_TABLE_SIZE;
}

// This function carries out the BFS 
void bfs(Planet *start_planet, StateInfo *state)
{
    // Initializing Queue and queue state to empty
    Queue q;
    q.front = -1;
    q.rear = -1;
    
    int visited[HASH_TABLE_SIZE] = {0}; // Array to track visited planets during BFS
    
    // Marking the planets already visited before starting BFS
	for (int i = 0; i < state->num_visited; i++) 
	{
		visited[hash(state->visited[i])] = 1;
		
	}
    
    // Adding start planet to queue
    q.rear++;
    q.planets[q.rear] = start_planet->planet_id;
    visited[hash(start_planet->planet_id)] = 1;
    
    while (q.front != q.rear)
    {
        // Dequeueing planet
        q.front++;
        
        // Enqueueing connected planets
        for (int i = 0; i < start_planet->num_connections; i++)
        {
            unsigned int connected_planet_id = start_planet->connections[i];
            if (!visited[hash(connected_planet_id)])
            {
                q.rear++;
                q.planets[q.rear] = connected_planet_id;
                visited[hash(connected_planet_id)] = 1;
            }
        }
    }

    // Updating state information after BFS
    state->num_visited = q.rear + 1; // Update the number of visited planets
    state->visited = realloc(state->visited, state->num_visited * sizeof(unsigned int));
    state->visited_distances = realloc(state->visited_distances, state->num_visited * sizeof(double));
    if (state->visited == NULL || state->visited_distances == NULL)
    {
    fprintf(stderr, "Error: Memory reallocation failed for visited arrays.\n");
    exit(EXIT_FAILURE);
    }
    
    // Updating visited planets and their distances
    for (int i = 0; i < state->num_visited; i++)
    {
        state->visited[i] = q.planets[i];
    }
}

// This function hops through space searching for treasure planet, using results from bfs()
ShipAction space_hop(unsigned int crt_planet,
                     unsigned int *connections,
                     int num_connections,
                     double distance_from_mixer,
                     void *ship_state)
{
    StateInfo *state = ship_state;

    // Initializing ship state fields if it's NULL (first call)
	if (state == NULL) 
	{
		// Allocating memory for state 
		state = malloc(sizeof(StateInfo));
		if (state == NULL) 
		{
			fprintf(stderr, "Error: Memory allocation failed for state.\n");
			exit(EXIT_FAILURE);
		}
		
		// Allocating memory for visited array based on the number of connections
		state->visited = malloc(num_connections * sizeof(unsigned int));
		state->visited_distances = malloc(num_connections * sizeof(double));
		if (state->visited == NULL || state->visited_distances == NULL) 
		{
			fprintf(stderr, "Error: Memory allocation failed for visited arrays.\n");
			exit(EXIT_FAILURE);
		}
		
		state->crt_planet = crt_planet;
		state->hops_count = 0;
		state->num_visited = 0; 
		
		// Storing the first visited planet and its distance
		state->visited[state->num_visited] = crt_planet;
		state->visited_distances[state->num_visited] = distance_from_mixer;
		state->num_visited++; 
}


    // Declaring the next planet to jump to
    unsigned int next_planet;

    // Checking completion of initial random hops
    if (state->hops_count < VISITED_PLANETS_BEFORE_BFS)
    {
        // Visiting random planets
        next_planet = connections[rand() % num_connections];

        // Updating state fields (adding the current planet to the visited array)
        state->num_visited++;
        state->visited = realloc(state->visited, state->num_visited * sizeof(unsigned int));
        state->visited_distances = realloc(state->visited_distances, state->num_visited * sizeof(double));
        if (state->visited == NULL || state->visited_distances == NULL)
        {
            fprintf(stderr, "Error: Memory reallocation failed for visited arrays.\n");
            exit(EXIT_FAILURE);
        }
        state->visited[state->num_visited - 1] = crt_planet;
        state->visited_distances[state->num_visited - 1] = distance_from_mixer;
        
        // Increment hops count
        state->hops_count++;
	
    }
    else
    {
        // Finding the planet with the least distance from the treasure planet amoung visited planets
        double min_distance = state->visited_distances[0];
        unsigned int min_distance_planet = state->visited[0];
        
        for (int i = 1; i < state->num_visited; i++)
        {
            if (state->visited_distances[i] <= min_distance)
            {
                min_distance = state->visited_distances[i];
                min_distance_planet = state->visited[i];
            }
        }
        
        // Performing BFS with the current planet
        Planet *start_planet = malloc(sizeof(Planet));
        start_planet->planet_id = crt_planet;    // Initializing start planet for BFS
		start_planet->num_connections = num_connections;
		start_planet->connections = malloc(num_connections * sizeof(Planet *)); // Allocating memory for connections
		memcpy(start_planet->connections, connections, num_connections * sizeof(Planet *)); // Copying connections data

        bfs(start_planet, state);   // Pass the new start planet and the state to BFS function
        
		free(start_planet); // Freeing memory allocated to start_planet

        next_planet = min_distance_planet;  // Next planet to hop to based on the result of BFS
        
        state->hops_count = 0;  // Reset hops count for the upcoming BFS
    }

    // Updating the ship_state pointer to pass it back to the next call
    ShipAction action;
    action.next_planet = next_planet;
    action.ship_state = state;

    return action;
}

// This function frees memory used for the ship's state
void free_memory(void *ship_state)
{
    if (ship_state != NULL)
    {
        StateInfo *state = ship_state;
        free(state->visited);
        free(state->visited_distances);
        free(state);
    }
}