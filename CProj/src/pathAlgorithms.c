#include "pathAlgorithms.h"
#include <math.h>

// Returns index of parent
int parent(int i) { return (i - 1) / 2; }

// Returns index of left child
int leftChild(int i) { return 2 * i + 1; }

// Returns index of right child
int rightChild(int i) { return 2 * i + 2; }

// Initializes heap
int initHeap(minHeap *heap, int capacity)
{
    // Assigns memory based on input capacity
    heap->entry = malloc(capacity * sizeof(heapEntry));
    if (heap->entry == NULL)
    {
        return -1;
    }
    // No elements are in at the moment
    heap->size = 0;
    heap->capacity = capacity;

    return 0;

}

// Swaps two heap entries
void heapEntrySwap(heapEntry *a, heapEntry *b)
{
    heapEntry tmp = *a;
    *a = *b;
    *b = tmp;
}

// Push new entry into heap to pop later
int push(minHeap *heap, double dist, Node* node)
{
    // Doubles allocated memory if the capacity is reached
    if (heap->size == heap->capacity)
    {
        int newCap = heap->capacity * 2;
        heapEntry *tmp = realloc(heap->entry, newCap * sizeof(*heap->entry));
        if (tmp == NULL) {return -1;}
        heap->entry = tmp;
        heap->capacity = newCap;
    }
    // Size goes up by 1
    int i = heap->size++;
    // The input distance is assigned to the new element
    heap->entry[i].dist = dist;
    // Same with input node
    heap->entry[i].node = node;
    // Swaps entry with its parent until minHeap property is kept
    while (i != 0 && heap->entry[parent(i)].dist > heap->entry[i].dist)
    {
        // Swaps the current entry with its parent if the parent's distance is greater than the current entry's distance
        heapEntrySwap(&heap->entry[i], &heap->entry[parent(i)]);
        i = parent(i);
    }
    return 0;
}

// Sifts down the element at index i to maintain the minHeap property
static void siftdown(const minHeap *heap, int i)
{
    while (1)
    {
        int l = leftChild(i), r = rightChild(i), smallest = i;
        // If left child is inside the heap size and smaller than it's parent, l is assigned as smallest
        if (l < heap->size && heap->entry[l].dist < heap->entry[smallest].dist) {smallest = l;}
        // Same but with right child
        if (r < heap->size && heap->entry[r].dist < heap->entry[smallest].dist) {smallest = r;}
        // If smallest is the input parameter, neither left nor right are smaller, thus it breaks
        if (smallest == i) {break;}
        heapEntrySwap(&heap->entry[i], &heap->entry[smallest]);
        i = smallest;
    }
}
// Pops entry, deletes root by replacing it with the last element
heapEntry pop(minHeap *heap)
{
    // Root is replaced by last element in the heap
    const heapEntry top = heap->entry[0];
    // Size goes down by one
    heap->size--;
    if (heap->size > 0)
    {
        heap->entry[0] = heap->entry[heap->size];
        // New root is then sifted down to preserve minHeap property
        siftdown(heap, 0);
    }
    return top;
}
//New relax function:
// This function relaxes the edge e from node u to its destination node v. 
// It updates the distance to v if a shorter path is found through u, 
// and adds the updated distance to the min-heap for further exploration.

// predEdge is an array of pointers to edges, used to store the edge used to reach each node in the shortest path
static int relax(minHeap *heap, double *dist, Edge **predEdge, const bool *marked, const Node *u, Edge *e, const int nodeCount)
{

    if (u == NULL)
    {
    return -1;
    }

    // Check that the edge and its destination exist
    if (e == NULL || e->toNode == NULL)
    {
        return -1;
    }
    // Get the node ID of the current node
    int uID = u->nodeID;
    // Get the node ID of the destination node of the edge
    int v = e->toNodeID;

    // Check that the node IDs are valid
    if (uID < 0 || uID >= nodeCount || v < 0 || v >= nodeCount)
    {
        return -1;
    }

    // Make sure the destination pointer matches its ID
    if (e->toNode->nodeID != v)
    {
        return -1;
    }

    // Dijkstra requires non-negative edge weights
    if (e->lengthM < 0 || !isfinite(e->lengthM))
    {
        return -1;
    }

    // Ignore nodes that have already been finalized
    if (marked[v])
    {
        return 0;
    }

    // Calculate the new distance to the destination node v through u
    double newDist = dist[uID] + e->lengthM;

    // If the new distance is shorter, update the distance and predecessor edge
    if (newDist < dist[v])
    {
        dist[v] = newDist;

        // Store the actual edge used to reach this node
        predEdge[v] = e;

        // Add the updated distance to the heap
        if (push(heap, newDist, e->toNode) == -1)
        {
            return -1;
        }
    }

    return 0;
}

Path *Dijkstra(Node *startNode, Node *endNode, Graph* graph)
{
    // Check if input is valid
    if (startNode == NULL || endNode == NULL || graph == NULL || graph->nodes == NULL || graph->nodeCount <= 0) {
        return NULL;
    }

    int nodeCount = graph->nodeCount; // Get the number of nodes in the graph

    // Check if node IDs are valid
    if (startNode->nodeID < 0 || startNode->nodeID >= nodeCount ||
        endNode->nodeID < 0 || endNode->nodeID >= nodeCount) { 
        return NULL;
    }

    minHeap heap; // Create a min-heap for Dijkstra's algorithm
    int heapCapacity = nodeCount; // Initial capacity for the heap is set to the number of nodes
    if (initHeap(&heap, heapCapacity) != 0) //Initializes heap
    {
        printf("Heap initialization failed");
        return NULL;
    }

    //Array for each vertex (node)
    //Stores the shortest route between start vertex d[s] and d[v]
    //initial value is infinity
    double *dist = malloc(nodeCount * sizeof(double));
    //boolean array u[], checks to see if each vertex is marked
    //initially all are unmarked (false)
    bool *marked = malloc(nodeCount * sizeof(bool));
    //Array of predecessor vertices
    Edge **predEdge = malloc(nodeCount * sizeof(Edge*)); // Stores the edge used to reach each node in the shortest path

    // Check if memory allocation was successful
    if (dist == NULL || marked == NULL || predEdge == NULL){
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }
    
    // Initialize arrays
    for (int i = 0; i < nodeCount; i++) {
        marked[i] = false;
        dist[i] = INFINITY;
        predEdge[i] = NULL;
    }

    // Distance from start node to itself is 0
    dist[startNode->nodeID] = 0;

    // Push start node into the heap
    if (push(&heap, 0, startNode) != 0) {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Dijkstra's algorithm
    while (heap.size > 0)
    {
        heapEntry cur = pop(&heap); // Pop the node with the smallest distance from the heap
        int u = cur.node->nodeID; // Get the node ID of the current node

        if (marked[u] == true){continue;} //stops if node is marked since best route is found
        marked[u] = true;

        if (u == endNode->nodeID){break;} //Stops if at endNode

        for (int i = 0; i < cur.node->amountOfOutgoingEdges; i++) { //For each outgoing edge of node, relax is called
            Edge *curEdge = cur.node->outgoingEdges[i]; // Get the current outgoing edge

            if (relax(&heap, dist, predEdge, marked, cur.node, curEdge, nodeCount) != 0) { // Relax the edge and check for errors
                free(dist);
                free(marked);
                free(predEdge);
                free(heap.entry);
                return NULL;
            }
        }
    }

    // Check if end node was reached
    if (marked[endNode->nodeID] == false) {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL; // No path found
    }

    // Count the number of edges in the shortest path
    int edgeCount = 0;
    int current = endNode->nodeID; // Start from the end node and trace back to the start node using the predecessor edges
    while (current != startNode->nodeID) { // While we haven't reached the start node
        // Check that a predecessor edge exists
        if (predEdge[current] == NULL || edgeCount >= nodeCount) { // Prevent infinite loop and check for valid predecessor
            free(dist);
            free(marked);
            free(predEdge);
            free(heap.entry);
            return NULL; // No path found
        }
        Edge *e= predEdge[current]; // Get the edge that leads to the current node
        
        current = e->fromNodeID; // Move to the predecessor node
        edgeCount++; // Increment the edge count
    }

    //initialize path
    Path *path = calloc(1, sizeof(Path));
    if (path == NULL) {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    path->associatedGraph = graph; // Associate the path with the graph
    path->edgesTraversed = edgeCount; // Set the number of edges traversed in the path
    path->nodesTraversed = edgeCount + 1; // Set the number of nodes traversed in the path (edges + 1), 
                                          // because the number of nodes is always one more than the number of edges in a path

    // Allocate memory for path edges and nodes
    path->edges = malloc(edgeCount * sizeof(Edge*));
    path->nodes = malloc((edgeCount + 1) * sizeof(Node*));

    if ((edgeCount > 0 && path->edges == NULL) || (path->nodes == NULL)) { // Check for allocation failure
        free(path->edges);
        free(path->nodes);
        free(path);

        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Reconstruct path backwards, starting from end node
    current = endNode->nodeID;

    path->nodes[edgeCount] = endNode; // Last node is the end node

    for (int i = edgeCount - 1; i >= 0; i--) { // Fill in the edges and nodes in reverse order
        Edge *e = predEdge[current]; // Get the edge that leads to the current node

        path->edges[i] = e; // Store the edge leading to the current node in the path

        current = e->fromNodeID; // Move to the predecessor node
        path->nodes[i] = &graph->nodes[current]; // Store the predecessor node in the path
    }

    //free allocated memory for temporary arrays
    free(dist);
    free(predEdge);
    free(marked);
    free(heap.entry);

    //return the constructed path
    return path;
}

//Helper function to calculate node imbalance
int CalculateNodeImbalance(const Node* node) {
    //Deficit - more outgoing edges than incoming edges
    //Surplus - more incoming edges than outgoing edges
    return node->amountOfIncomingEdges - node->amountOfOutgoingEdges;
}

Path *DijkstraToDeficitNode(Node* surplusNode, Graph* graph, const int* nodeImbalances) {
    // Check if input is valid
    if (surplusNode == NULL || graph == NULL || graph->nodes == NULL || graph->nodeCount <= 0) {
        return NULL;
    }

    int nodeCount = graph->nodeCount; // Get the number of nodes in the graph

    // Check if node IDs are valid
    if (surplusNode->nodeID < 0 || surplusNode->nodeID >= nodeCount) {
        return NULL;
    }

    minHeap heap; // Create a min-heap for Dijkstra's algorithm
    int heapCapacity = nodeCount; // Initial capacity for the heap is set to the number of nodes
    if (initHeap(&heap, heapCapacity) != 0) //Initializes heap
    {
        printf("Heap initialization failed");
        return NULL;
    }

    //Array for each vertex (node)
    //Stores the shortest route between start vertex d[s] and d[v]
    //initial value is infinity
    double *dist = malloc(nodeCount * sizeof(double));
    //boolean array u[], checks to see if each vertex is marked
    //initially all are unmarked (false)
    bool *marked = malloc(nodeCount * sizeof(bool));
    //Array of predecessor vertices
    Edge **predEdge = malloc(nodeCount * sizeof(Edge*)); // Stores the edge used to reach each node in the shortest path

    // Check if memory allocation was successful
    if (dist == NULL || marked == NULL || predEdge == NULL){
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Initialize arrays
    for (int i = 0; i < nodeCount; i++) {
        marked[i] = false;
        dist[i] = INFINITY;
        predEdge[i] = NULL;
    }

    // Distance from start node to itself is 0
    dist[surplusNode->nodeID] = 0;

    // Push start node into the heap
    if (push(&heap, 0, surplusNode) != 0) {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    Node* endNode = NULL;

    // Dijkstra's algorithm
    while (heap.size > 0)
    {
        heapEntry cur = pop(&heap); // Pop the node with the smallest distance from the heap
        int u = cur.node->nodeID; // Get the node ID of the current node

        if (marked[u] == true){continue;} //stops if node is marked since best route is found
        marked[u] = true;

        //if u is a deficit node, stop here
        if (nodeImbalances[u] < 0) {
            endNode = cur.node;
            break;
        }

        for (int i = 0; i < cur.node->amountOfOutgoingEdges; i++) { //For each outgoing edge of node, relax is called
            Edge *curEdge = cur.node->outgoingEdges[i]; // Get the current outgoing edge

            if (relax(&heap, dist, predEdge, marked, cur.node, curEdge, nodeCount) != 0) { // Relax the edge and check for errors
                free(dist);
                free(marked);
                free(predEdge);
                free(heap.entry);
                return NULL;
            }
        }
    }

    // Check if end node was reached
    if (endNode == NULL) {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL; // No path found
    }

    // Count the number of edges in the shortest path
    int edgeCount = 0;
    int current = endNode->nodeID; // Start from the end node and trace back to the start node using the predecessor edges
    while (current != surplusNode->nodeID) { // While we haven't reached the start node
        // Check that a predecessor edge exists
        if (predEdge[current] == NULL || edgeCount >= nodeCount) { // Prevent infinite loop and check for valid predecessor
            free(dist);
            free(marked);
            free(predEdge);
            free(heap.entry);
            return NULL; // No path found
        }
        const Edge *pred = predEdge[current]; // Get the edge that leads to the current node

        current = pred->fromNodeID; // Move to the predecessor node
        edgeCount++; // Increment the edge count
    }

    //initialize path
    Path *path = calloc(1, sizeof(Path));
    if (path == NULL) {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    path->associatedGraph = graph; // Associate the path with the graph
    path->edgesTraversed = edgeCount; // Set the number of edges traversed in the path
    path->nodesTraversed = edgeCount + 1; // Set the number of nodes traversed in the path (edges + 1),
                                          // because the number of nodes is always one more than the number of edges in a path

    // Allocate memory for path edges and nodes
    path->edges = malloc(edgeCount * sizeof(Edge*));
    path->nodes = malloc((edgeCount + 1) * sizeof(Node*));

    if ((edgeCount > 0 && path->edges == NULL) || (path->nodes == NULL)) { // Check for allocation failure
        free(path->edges);
        free(path->nodes);
        free(path);

        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Reconstruct path backwards, starting from end node
    current = endNode->nodeID;

    path->nodes[edgeCount] = endNode; // Last node is the end node

    for (int i = edgeCount - 1; i >= 0; i--) { // Fill in the edges and nodes in reverse order
        Edge *e = predEdge[current]; // Get the edge that leads to the current node

        path->edges[i] = e; // Store the edge leading to the current node in the path

        current = e->fromNodeID; // Move to the predecessor node
        path->nodes[i] = &graph->nodes[current]; // Store the predecessor node in the path
    }

    //free allocated memory for temporary arrays
    free(dist);
    free(predEdge);
    free(marked);
    free(heap.entry);

    //return the constructed path
    return path;
}

// Helper function for calculating the estimated straight line (Euclidean) distance between current- and end node
double Heuristics(const Node* currentNode, const Node* endNode)
{
    // Find, and then calculate, the difference in the X and Y UTM-coordinates between both nodes
    double dx = endNode->UTMx_m - currentNode->UTMx_m;
    double dy = endNode->UTMy_m - currentNode->UTMy_m;

    // Then use Pythagoras to calculate the Euclidean distance, meaning an estimate of how far from the destination we are
    return sqrt(dx * dx + dy * dy);
}

Path *AStar(Node* startNode, Node* endNode, Graph* graph)
{
    // Check if input is valid
    if (startNode == NULL || endNode == NULL || graph == NULL ||
        graph->nodes == NULL || graph->nodeCount <= 0)
    {
        return NULL;
    }

    // Get the number of nodes in the graph
    int nodeCount = graph->nodeCount;

    // Check if node IDs are valid
    if (startNode->nodeID < 0 || startNode->nodeID >= nodeCount ||
        endNode->nodeID < 0 || endNode->nodeID >= nodeCount)
    {
        return NULL;
    }
    // Creates a min-heap for the AStar algorithm
    minHeap heap;

    // Initial capacity for the heap is set to the number of nodes
    int heapCapacity = nodeCount;

    // Initializes heap
    if (initHeap(&heap, heapCapacity) != 0)
    {
        printf("Heap initialization failed");
        return NULL;
    }

    // Array for each vertex (node)
    // Stores the actual distance from the start node to each node (g-value)
    // Initial value is infinity, because no paths have been found yet
    double *dist = malloc(nodeCount * sizeof(double));

    // Boolean array that checks whether each vertex has been marked
    // Initially all vertices are unmarked (false)
    bool *marked = malloc(nodeCount * sizeof(bool));

    // Array of predecessor edges
    // Stores the edge used to reach each node in the path
    Edge **predEdge = malloc(nodeCount * sizeof(Edge*));

    // Check if memory allocation was successful
    if (dist == NULL || marked == NULL || predEdge == NULL)
    {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Initialize arrays
    for (int i = 0; i < nodeCount; i++)
    {
        marked[i] = false;
        dist[i] = INFINITY;
        predEdge[i] = NULL;
    }

    // Gets the node ID of the start node
    // Used to access the corresponding position in the arrays
    int startID = startNode->nodeID;

    // Gets the node ID of the end node
    // Used to identify when the destination has been reached, and corresponding position
    int endID = endNode->nodeID;

    // Distance from start node to itself is 0
    dist[startID] = 0;

    // Calculates the initial heuristics from the start node to the destination
    // Since the actual distance start distance is just 0, the initial priority is just h(start)
    double startPriority = Heuristics(startNode,endNode);

    if (!isfinite(startPriority))
    {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Push start node into the heap using its estimated total distance
    if (push(&heap, startPriority, startNode) != 0)
    {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // AStar algorithm
    while (heap.size > 0) {
        // Pop the node with the lowest estimated total distance from the heap
        heapEntry cur = pop(&heap);

        // Get the node ID of the current node
        int u = cur.node->nodeID;

        // Checks if the current node ID is valid
        // Used as an index when accessing the arrays
        if (u < 0 || u >= nodeCount)
        {
            free(dist);
            free(marked);
            free(predEdge);
            free(heap.entry);
            return NULL;
        }

        // Stops if node is marked, since the best route is already finalized
        if (marked[u] == true)
        {
            continue;
        }
        marked[u] = true;

        // Stops when at the end node (destination)
        if (u == endID)
        {
            break;
        }

        // Look through all outgoing edges from the current node
        for (int i = 0; i < cur.node->amountOfOutgoingEdges; i++) {
            // Get the current outgoing edge
            Edge *curEdge = cur.node->outgoingEdges[i];

            // Checks that the edge and its destination exists
            if (curEdge == NULL || curEdge->toNode == NULL)
            {
                free(dist);
                free(marked);
                free(predEdge);
                free(heap.entry);
                return NULL;
            }

            int v = curEdge->toNodeID;

            // Check that the end node ID is valid
            if (v < 0 || v >= nodeCount || curEdge->toNode->nodeID != v)
            {
                free(dist);
                free(marked);
                free(predEdge);
                free(heap.entry);
                return NULL;
            }

            // AStar requires non-negative edge weights
            if (curEdge->lengthM < 0 || !isfinite(curEdge->lengthM))
            {
                free(dist);
                free(marked);
                free(predEdge);
                free(heap.entry);
                return NULL;
            }

            // Ignore nodes that have already been finalized
            if (marked[v])
            {
                continue;
            }

            // Calculate the actual distance to the end node through u
            double newDist = dist[u] + curEdge->lengthM;

            if (!isfinite(newDist))
            {
                free(dist);
                free(marked);
                free(predEdge);
                free(heap.entry);
                return NULL;
            }

            // Check if a shorter route to the end node was found
            if (newDist < dist[v])
            {

                // Update the actual distance and store the predecessor edge
                dist[v] = newDist;
                predEdge[v] = curEdge;

                // Calculate the estimated remaining distance to the end node
                double h = Heuristics(curEdge->toNode, endNode);

                // Calculate the AStar priority using f(n) = g(n) + h(n)
                // g(n) is the actual distance and h(n) is the heuristic estimate
                double priority = newDist + h;

                // Check that the calculated priority is valid
                if (!isfinite(priority))
                {
                    free(dist);
                    free(marked);
                    free(predEdge);
                    free(heap.entry);
                    return NULL;
                }

                // Add the updated node to the heap using its AStar priority
                if (push(&heap, priority, curEdge->toNode) != 0)
                {
                    free(dist);
                    free(marked);
                    free(predEdge);
                    free(heap.entry);
                    return NULL;

                }
            }
        }
    }

    // Check if end node was reached
    if (marked[endID] == false)
    {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Count the number of edges in the shortest path
    int edgeCount = 0;
    // Start from the end node and trace back to the start node using the predecessor edges
    int current = endID;

    while (current != startID)
    {
        // Check that a predecessor edge exists
        // Prevent infinite loop and check for valid predecessor
        if (predEdge[current] == NULL || edgeCount >= nodeCount)
        {
            free(dist);
            free(marked);
            free(predEdge);
            free(heap.entry);
            return NULL;
        }

        // Get the edge that leads to the current node
        Edge *e= predEdge[current];

        // Move to the predecessor node
        current = e->fromNodeID;

        if (current < 0 || current >= nodeCount)
        {
            free(dist);
            free(marked);
            free(predEdge);
            free(heap.entry);
            return NULL;
        }


        // Increment the edge count
        edgeCount++;
    }

    // Initialize path
    Path *path = calloc(1, sizeof(Path));

    if (path == NULL)
    {
        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Associate the path with the graph
    path->associatedGraph = graph;
    // Set the number of edges traversed in the path
    path->edgesTraversed = edgeCount;
    // Set the number of nodes traversed in the path (edges + 1), because the number of nodes is always one more than the number of edges in a path
    path->nodesTraversed = edgeCount + 1;

    // Allocate memory for path edges and nodes
    path->edges = malloc(edgeCount * sizeof(Edge*));
    path->nodes = malloc((edgeCount + 1) * sizeof(Node*));

    // Check for allocation failure
    if ((edgeCount > 0 && path->edges == NULL) || (path->nodes == NULL))
    {
        free(path->edges);
        free(path->nodes);
        free(path);

        free(dist);
        free(marked);
        free(predEdge);
        free(heap.entry);
        return NULL;
    }

    // Reconstruct path backwards, starting from end node
    current = endID;

    // Last node is the end node
    path->nodes[edgeCount] = endNode;

    // Fill in the edges and nodes in reverse order
    for (int i = edgeCount - 1; i >= 0; i--)
    {
        // Get the edge that leads to the current node
        Edge *e = predEdge[current];

        // Store the edge leading to the current node in the path
        path->edges[i] = e;

        // Move to the predecessor node
        current = e->fromNodeID;

        // Store the predecessor node in the path
        path->nodes[i] = &graph->nodes[current];
    }

    // Free allocated memory for temporary arrays that are no longer needed
    free(dist);
    free(predEdge);
    free(marked);
    free(heap.entry);

    // Return the constructed path
    return path;
}


int PrintPathToConsole(const Path* path)
{
    if (path == NULL)
    {
        printf("No path to print. Path pointer is NUll!\n");
        return -1;
    }

    // Printing the resulting path
    printf("Path found:\n");
    for (int i = 0; i < path->nodesTraversed; i++)
    {
        printf("%d", path->nodes[i]->nodeID);

        if (i < path->nodesTraversed - 1)
        {
            printf(" -> ");
        }
    }
    return 0;
}

double CalculatePathLength(const Path* path)
{
    double totalDistance = 0;
    for (int i = 0; i < path->edgesTraversed; i++) {
        totalDistance += path->edges[i]->lengthM;
    }
    return totalDistance;
}
// This does make a graph eulerian, but it does not guarantee it being the minimum-cost flow problem solution
Graph* MakeEulerian(Graph* graph, bool useAStar)
{
    // No graph
    if (graph == NULL) return NULL;
    // No edges or no nodes
    if (graph->nodeCount == 0 || graph->edgeCount == 0) return graph;
    // Broken nodes array
    if (graph->nodeCount > 0 && graph->nodes == NULL) return graph;
    // Broken edges array
    if (graph->edgeCount > 0 && graph->edges == NULL) return graph;

    // Copy graph
    Graph* copy = CopyGraph(graph);
    // Error when copying
    if (copy == NULL) return NULL;
    int originalNodeCount = copy->nodeCount;
    int originalEdgeCount = copy->edgeCount;

    // Discard all the old paths
    for (int i = 0; i < copy->pathCount; i++)
    {
        free(copy->paths[i].edges);
        free(copy->paths[i].nodes);
    }
    free(copy->paths);

    copy->paths = NULL;
    copy->pathCount = 0;

    // Allocate balancing paths array here
    int pathCount = 0;
    Path* paths = NULL;

    // Allocate and calculate initial node balances
    int* nodeBalances = calloc(originalNodeCount, sizeof(int));
    if (nodeBalances == NULL)
    {
        FreeGraph(copy);
        return NULL;
    }

    for (int i = 0; i < originalNodeCount; i++)
    {
        const Node* node = &copy->nodes[i];
        nodeBalances[i] = CalculateNodeImbalance(node);
    }

    while (1)
    {
        // Check if there are any node imbalances left
        bool imbalancesLeft = false;
        for (int i = 0; i < originalNodeCount; i++)
        {
            if (nodeBalances[i] != 0) {
                imbalancesLeft = true;
                break;
            }
        }
        // There are no imbalances left to correct. Stop checking for this
        if (!imbalancesLeft)
        {
            break;
        }


        // Loops over and corrects a node imbalance from each surplus node to a deficit node
        for (int i = 0; i < originalNodeCount; i++)
        {
            //We are only going from surplus to deficit
            if (nodeBalances[i] <= 0)
            {
                continue;
            }
            Path* balancingPath = NULL;
            if (!useAStar) {
                balancingPath = DijkstraToDeficitNode(&copy->nodes[i], copy, nodeBalances);
            } else {
                //Calculate nearest deficit node using straight-line heuristic helper function
                Node* nearestDeficitNode = NULL;
                double bestHeuristic = INFINITY;
                for (int j = 0; j < copy->nodeCount; j++) {
                    if (nodeBalances[j] < 0) {
                        double candidate = Heuristics(&copy->nodes[i],&copy->nodes[j]);
                        if (candidate < bestHeuristic) {
                            bestHeuristic = candidate;
                            nearestDeficitNode = &copy->nodes[j];
                        }
                    }
                }
                balancingPath = AStar(&copy->nodes[i],nearestDeficitNode, copy);
            }

            // Path to deficit node from surplus node

            if (balancingPath == NULL)
            {
                printf("No reachable deficit node found!\n");

                // Clean up before returning.
                FreeGraph(copy);

                return NULL;
            }

            // Try to add the found path to paths-array
            Path* temp = realloc(paths, (pathCount + 1) * sizeof(Path));
            if (temp == NULL)
            {
                printf("Failed to allocate paths array\n");

                free(balancingPath->edges);
                free(balancingPath->nodes);
                free(balancingPath);

                FreeGraph(copy);
                return NULL;
            }
            paths = temp;
            paths[pathCount] = *balancingPath;
            free(balancingPath);
            pathCount++;
            // Update the node imbalances
            const int startID = paths[pathCount - 1].nodes[0]->nodeID;
            const int endID = paths[pathCount - 1].nodes[paths[pathCount - 1].nodesTraversed - 1]->nodeID;
            nodeBalances[startID]--;
            nodeBalances[endID]++;
        }
    }


    // Turn all the found paths into "duplicated" edges
    /*
     * Count the amount of added edges
     * Use this to make one big re-alloc of the edges array
     */
    int numberOfDuplicateEdges = 0;
    for (int i = 0; i < pathCount; i++)
    {
        numberOfDuplicateEdges += paths[i].edgesTraversed;
    }
    // No duplicated edges, no node imbalances were present
    if (numberOfDuplicateEdges == 0)
    {
        free(paths);
        free(nodeBalances);
        return copy;
    }

    // The edges array will be re-allocated shortly, this would invalidate all the found paths, as such all
    // the edge IDs that should be duplicated are stored, which will then be used to duplicate a new edge, update its edge ID
    // and transfer over all the information
    int* duplicateEdgeIDs = malloc(sizeof(int) * (size_t)numberOfDuplicateEdges);

    if (duplicateEdgeIDs == NULL)
    {
        FreeGraph(copy);
        return NULL;
    }

    int index = 0;

    for (int i = 0; i < pathCount; i++)
    {
        for (int j = 0; j < paths[i].edgesTraversed; j++)
        {
            duplicateEdgeIDs[index++] = paths[i].edges[j]->edgeID;
        }
    }
    // We now no longer need the paths, as all the relevant data in there (the IDs of the duplicated edges)
    // Has been transferred into the duplicateEdgeIDs array
    for (int i = 0; i < pathCount; i++)
    {
        free(paths[i].edges);
        free(paths[i].nodes);
    }

    free(paths);

    free(nodeBalances);

    Edge* temp = realloc(copy->edges, sizeof(Edge) * (numberOfDuplicateEdges+originalEdgeCount));
    if (temp == NULL)
    {
        printf("Error in MakeEulerian when allocating new edges\n");
        return NULL;
    }
    copy->edges = temp;

    /*
     * For each duplicated edge
     * Copy the edge into the new edges array, including making new string pointers
     * Increment counter by 1
     */
    int amountOfAddedEdges = 0;

    for (int i = 0; i < numberOfDuplicateEdges; i++)
    {
        const Edge* originalEdge = &copy->edges[duplicateEdgeIDs[i]];
        Edge* newEdge = &copy->edges[originalEdgeCount + amountOfAddedEdges];
        memcpy(newEdge, originalEdge, sizeof(Edge));
        int newEdgeID = originalEdgeCount + amountOfAddedEdges;
        newEdge->edgeID = newEdgeID;

        // Reset pointers.
        newEdge->fromNode = NULL;
        newEdge->toNode = NULL;
        newEdge->reverseEdge = NULL;

        newEdge->roadName = NULL;
        newEdge->roadType = NULL;
        newEdge->linestringGeometry = NULL;
        newEdge->OSMEdgeID = NULL;

        // Include this edge in the graph's owned array
        // before allocating its strings, so FreeGraph can clean it up.
        copy->edgeCount = newEdgeID + 1;

        // Deep-copy strings.
        newEdge->roadName = DuplicateString(originalEdge->roadName);
        newEdge->roadType = DuplicateString(originalEdge->roadType);
        newEdge->linestringGeometry = DuplicateString(originalEdge->linestringGeometry);
        newEdge->OSMEdgeID = DuplicateString(originalEdge->OSMEdgeID);

        if ((originalEdge->roadName != NULL && newEdge->roadName == NULL) ||
            (originalEdge->roadType != NULL && newEdge->roadType == NULL) ||
            (originalEdge->linestringGeometry != NULL &&
             newEdge->linestringGeometry == NULL) ||
            (originalEdge->OSMEdgeID != NULL && newEdge->OSMEdgeID == NULL))
        {
            printf("Failed to copy edge strings\n");

            FreeGraph(copy);
            free(duplicateEdgeIDs);

            return NULL;
        }

        amountOfAddedEdges++;
    }
    // Reset adjacency arrays and node pointers and edge pointers
    for (int i = 0; i < copy->nodeCount; i++)
    {
        Node* node = &copy->nodes[i];
        free(node->incomingEdges);
        free(node->outgoingEdges);
        node->incomingEdges = NULL;
        node->outgoingEdges = NULL;
        node->amountOfIncomingEdges = 0;
        node->amountOfOutgoingEdges = 0;
    }


    // Relink by IDs
    if (LinkNodesAndEdgesByLinearID(copy) != 0)
    {
        printf("Failed to link nodes and edges by linear ID in MakeEulerian\n");
        return NULL;
    }

    bool isEulerian = true;
    for (int i = 0; i < copy->nodeCount; i++)
    {
        const Node* node = &copy->nodes[i];
        if (CalculateNodeImbalance(node) != 0)
        {
            isEulerian = false;
            break;
        }
    }
    if (isEulerian)
    {
        // Return the now eulerian graph
        return copy;
    }
    else
    {
        // For some reason the graph wasn't strongly connected.
        printf("Error when making graph eulerian");
        return NULL;
    }
}
typedef struct lp LinkPath;
typedef struct lp
{
    LinkPath* predLink;

    Node* node;
    Edge* outgoingEdge;
    LinkPath* nextLink;

}LinkPath;

Path* Hierholzer(Graph* graph) {
    if (graph == NULL || graph->edgeCount <= 0 || graph->nodeCount <= 0 ||
        graph->nodes == NULL || graph->edges == NULL) {
        printf("Invalid graph in Hierholzer's\n");
        return NULL;
        }

    //This should use a linked list to temporary store the path,
    //then at the very end transfer it to a Path and then return that Path
    //Linked list current path
    LinkPath* currentPath = calloc(1, sizeof(LinkPath));
    //Link list return path
    LinkPath* resultPath = calloc(1, sizeof(LinkPath));

    //This keeps track of visited edges to prevent backtracking
    //gives fast and easy lookup, no need to loop through some crazy linked lists
    bool* visitedEdges = calloc(graph->edgeCount, sizeof(bool));
    bool everyEdgeVisited = false;

    int visitedCount = 0;

    if (currentPath == NULL || resultPath == NULL || visitedEdges == NULL) {
        printf("Error when allocating memory in Hierholzer's\n");
        return NULL;
    }

    //set up the first node in the LinkPath resultPath
    resultPath->node = &graph->nodes[0];
    resultPath->nextLink = resultPath;
    resultPath->predLink = resultPath;
    resultPath->outgoingEdge = NULL;

    //While there are edges not yet visit by the path generated by Hierholzer's algorithm
    while (!everyEdgeVisited) {
        //Find a new starting node from the result path that has unvisited edges
        //This becomes the start of a new currentPath

        LinkPath* currentLink = resultPath;
        bool hasUnvisitedEdge = false;
        Edge* outgoing = NULL;

        do {
            const Node* curNode = currentLink->node;

            //Identify if curNode has any unvisited edges
            for (int i = 0; i < curNode->amountOfOutgoingEdges; i++) {
                if (visitedEdges[curNode->outgoingEdges[i]->edgeID] != true) {
                    hasUnvisitedEdge = true;
                    outgoing = curNode->outgoingEdges[i];
                    break;
                }
            }

            if (hasUnvisitedEdge) {
                break;
            }
            currentLink = currentLink->nextLink;
        } while (!hasUnvisitedEdge);
        if (!hasUnvisitedEdge) {
            break;
        }
        //Start of new currentPath
        currentPath = currentLink;

        const bool initialLoop = (visitedCount == 0);

        //Take a copy of currentPath here, to save the predLink and nextLink?
        LinkPath* loopOrigin = NULL;

        if (!initialLoop) {
            loopOrigin = calloc(1, sizeof(LinkPath));
            if (loopOrigin == NULL) {
                printf("Error when allocating memory in Hierholzer's\n");
                return NULL;
            }
            memcpy(loopOrigin, currentPath, sizeof(LinkPath));

        }
        //Continue down currentPath route, marking the traversed edges as visited, until you return to the starting node
        LinkPath* curLink = currentPath;
        Edge* nextOutgoing = outgoing;

        while (true) {
            //This is the outgoing edge we went through
            curLink->outgoingEdge = nextOutgoing;

            //mark curLink outgoingEdge as visited
            visitedEdges[curLink->outgoingEdge->edgeID] = true;
            visitedCount++;

            //check if the current path has reached back to the start
            if (nextOutgoing->toNode == currentPath->node) {

                if (initialLoop) {
                    //Since it's the initial loop we don't need to "stitch it in", we can just close it now
                    curLink->nextLink = currentPath;
                    currentPath->predLink = curLink;
                } else {

                    //Connect the end of the new loop to loopOrigin.
                    curLink->nextLink = loopOrigin;
                    loopOrigin->predLink = curLink;

                    //a loop consisting of one self-loop (this generally doesn't happen)
                    if (curLink == currentPath) {
                        currentPath->nextLink = loopOrigin;
                    }

                    //Restore the predecessor relationship to the node that was originally after
                    //the node where we started the loop from
                    loopOrigin->nextLink->predLink = loopOrigin;
                }

                break;
            }

            //The loop hasn't reached back to the start
            //So we create the next link
            LinkPath* link = calloc(1, sizeof(LinkPath));
            if (link == NULL) {
                printf("Error when allocating memory in Hierholzer's\n");
                return NULL;
            }

            //The new link is the destination of the old edge
            link->node = nextOutgoing->toNode;
            link->predLink = curLink;

            curLink->nextLink = link;
            curLink = link;

            nextOutgoing = NULL;
            for (int i = 0; i < curLink->node->amountOfOutgoingEdges; i++) {
                if (!visitedEdges[curLink->node->outgoingEdges[i]->edgeID]) {
                    //We found an outgoing edge from the current link that hasn't been visited
                    nextOutgoing = curLink->node->outgoingEdges[i];
                    break;

                }
            }
            if (nextOutgoing == NULL) {
                printf("Could not complete the current Eulerian loop\n");
                printf("Current link node id is: %d\n", curLink->node->nodeID);
                return NULL;
            }
        }
        //Check if every edge has been visited
        everyEdgeVisited = true;
        for (int i = 0; i < graph->edgeCount; i++) {
            if (visitedEdges[i] == false) {
                everyEdgeVisited = false;
                break;
            }
        }
    }

    //Turn the linked list into a Path

    //Since we know how many edges there are in the whole graph
    //And we know that each edge is visited exactly once
    //This hopefully makes it relatively easy to allocate the returnPath
    Path* retPath = calloc(1, sizeof(Path));
    if (retPath == NULL) {
        printf("Error when allocating memory in Hierholzer's\n");
        return NULL;
    }
    retPath->edges = calloc(graph->edgeCount, sizeof(Edge*));
    retPath->nodes = calloc(graph->edgeCount+1, sizeof(Node*));
    if (retPath->nodes == NULL || retPath->edges == NULL) {
        printf("Error when allocating memory in Hierholzer's\n");
        return NULL;
    }
    retPath->associatedGraph = graph;
    retPath->edgesTraversed = graph->edgeCount;
    retPath->nodesTraversed = graph->edgeCount+1;
    LinkPath* currentlyAdding = resultPath;
    //Loop through linked list and add each individual piece to returnPaths
    for (int i = 0; i < graph->edgeCount; i++) {
        retPath->edges[i] = currentlyAdding->outgoingEdge;
        retPath->nodes[i] = currentlyAdding->node;

        currentlyAdding = currentlyAdding->nextLink;
    }

    //Add the final node (the destination of the last edge)
    retPath->nodes[graph->edgeCount] = retPath->edges[graph->edgeCount - 1]->toNode;

    //Freeing
    LinkPath* nextToFree = resultPath->nextLink;
    for (int i = 0; i < graph->edgeCount-1; i++) {
        LinkPath* freeing = nextToFree;
        nextToFree = nextToFree->nextLink;
        free(freeing);
    }
    free(resultPath);

    //Free visitedEdges array
    free(visitedEdges);
    //We only need to free the LinkPath for resultPath because every LinkPath will be contained in it
    //Return the path
    return retPath;
}

double CalculateDeadheading(const Graph* original, const Graph* strongEulerian) {
    double originalDistance = 0;
    for (int i = 0; i < original->edgeCount; i++) {
        originalDistance += original->edges[i].lengthM;
    }
    double strongDistance = 0;
    for (int i = 0; i < strongEulerian->edgeCount; i++) {
        strongDistance += strongEulerian->edges[i].lengthM;
    }
    const double deadheadingDistance = strongDistance-originalDistance;

    return deadheadingDistance;
}

