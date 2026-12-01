#include "pathAlgorithms.h"
#include <math.h>

// Returns index of parent
int parent(int i) { return (i - 1) / 2; }

// Returns index of left child
int leftChild(int i) { return 2 * i + 1; }

// Returns index of right child
int rightChild(int i) { return 2 * i + 2; }

int initHeap(minHeap *heap, int capacity) //Initializes heap
{
    heap->entry = malloc(capacity * sizeof(heapEntry)); //Assigns memory based on input capacity
    if (heap->entry == NULL) {
        return -1;
    }
    heap->size = 0; //No elements are in at the moment
    heap->capacity = capacity;

    return 0;

}

void heapEntrySwap(heapEntry *a, heapEntry *b) {
    heapEntry tmp = *a;
    *a = *b;
    *b = tmp;
}


int push(minHeap *heap, double dist, Node* node) //Push new entry into heap to pop later
{
    if (heap->size == heap->capacity) { //Doubles allocated memory if the capacity is reached
        int newCap = heap->capacity * 2;
        heapEntry *tmp = realloc(heap->entry, newCap * sizeof(heap->entry));
        if (tmp == NULL) {return -1;}
        heap->entry = tmp;
        heap->capacity = newCap;
    }
    int i = heap->size++; //Size goes up by 1
    heap->entry[i].dist = dist; //the input distance is assigned to the new element
    heap->entry[i].node = node; //Same with input node

    while (i != 0 && heap->entry[parent(i)].dist > heap->entry[i].dist) { //Swaps entry with it's parent until minHeap property is kept
        heapEntrySwap(&heap->entry[i], &heap->entry[parent(i)]);
        i = parent(i);
    }
    return 0;

}

void siftdown(minHeap *heap, int i) {
    while (1) {
        int l = leftChild(i), r = rightChild(i), smallest = i;
        if (l < heap->size && heap->entry[l].dist < heap->entry[smallest].dist) {smallest = l;} //If left child is inside the heap size and smaller than it's parent, l is assigned as smallest
        if (r < heap->size && heap->entry[r].dist < heap->entry[smallest].dist) {smallest = r;} //Same but with right child
        if (smallest == i) {break;} //If smallest is the input parameter, neither left nor right are smaller, thus it breaks
        heapEntrySwap(&heap->entry[i], &heap->entry[smallest]);
        i = smallest;
    }
}

heapEntry pop(minHeap *heap)     //Pops entry, deletes root by replacing it with the last element
{
    heapEntry top = heap->entry[0]; //Root is replaced by last element in the heap
    heap->size--;  //Size goes down by one
    heap->entry[0] = heap->entry[heap->size];
    siftdown(heap,0);  //New root is then sifted down to preserve minHeap property
    return top;
}


void relax(minHeap *heap, double *dist, int *pred, bool *marked, Node *u, Edge *e) {
    int v = e->toNodeID; //Node that the edge goes to
    if (marked[v] == true){ return;} //If marked, no need to do the rest

    double newDist = dist[u->nodeID] + e->lengthM; //Adds previous distance and the new edge length
    if (newDist < dist[v]) { //Changes distance to newDist if newDist is smaller
        dist[v] = newDist;
        pred[v] = u->nodeID;
        push(heap, newDist, e->toNode); //Pushes newDist and node to the heap
    }
}




/*If this tries to use array indicies
 *without using the graph struct
 *(which stores the size of the nodes array and the size of the edges array)
 *this is going to cause problems
 *(most likely out-of-bounds memory read errors)
*/
Path *Dijkstras(Node *startNode, Node *endNode, Graph* graph) //TODO: Stop if at endNode, return Path, Make sure it doesn't loop into it self
{
    int nodeCount = graph->nodeCount;

    minHeap heap;
    int heapCapacity = nodeCount;
    if (initHeap(&heap, heapCapacity) != 0)//Initializes heap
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
    int *pred = malloc(nodeCount * sizeof(int)); //Array of predecessor vertices


    for (int i = 0; i < nodeCount; i++) {
        marked[i] = false;
        dist[i] = INFINITY;
        pred[i] = -1;
    }
    dist[startNode->nodeID] = 0;
    push(&heap, 0, startNode);
    while (heap.size > 0)
    {
        heapEntry cur = pop(&heap);
        int u = cur.node->nodeID;

        if (marked[u] == true){continue;} //stops if node is marked since best route is found
        marked[u] = true;

        if (cur.node == endNode){break;} //Stops if at endnode

        for (int i = 0; i < cur.node->amountOfOutgoingEdges; i++) { //For each outgoing edge of node, relax is called
            Edge *curEdge = cur.node->outgoingEdges[i];
            relax(&heap,dist, pred,marked,cur.node,curEdge);
        }
    }

    free(dist);
    free(pred);
    free(marked);
    free(heap.entry);
}

double heuristic (Node* currentNode, Node* endNode)
{
    //Not added yet for A star
    return 0;
}

Path *AStar(Node* startNode, Node* endNode, Graph* graph)
{

}

//A helper function for Dijkstra and AStar pathfinding
Path* FindPath(Node* startNode, Node* endNode, Graph* graph, Path*(*ptr)(Node* startNode, Node* endNode, Node* nodeArray, int nodeCount))
{
    Node* nodes = graph->nodes;
    int nodeCount = graph->nodeCount;

    //Initializes path
    Path* path = calloc(1, sizeof(Path));

    //Check if input is valid
    if (startNode == 0 || endNode == NULL || nodes == 0 || nodeCount <= 0)
    {
        return path;
    }

}

