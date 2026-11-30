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
    heap->entry = malloc(capacity * sizeof(heapEntry));
    if (heap->entry == NULL) {
        return -1;
    }
    heap->size = 0;
    heap->capacity = capacity;

    return 0;

}

void push(minHeap *heap, double dist, Node* node) //Push new entry into heap to pop later
{
    if (heap->size == heap->capacity) {
        printf("heap full mghhh so full\n");
        return;
    }
    heap->size++;
    int i = heap->size++;
    heap->entry[i].dist = dist;
    heap->entry[i].node = node;

    while (i != 0 && heap->entry[parent(i)].dist > heap->entry[i].dist) { //Swaps entry with it's parent until minHeap property is kept
        heapEntrySwap(&heap->entry[i], &heap->entry[parent(i)]);
        i = parent(i);
    }
//TODO: let function reallocate memory to expand heap capacity
}

void siftdown(minHeap *heap, int i) {
    while (1) {
        int l = leftChild(i), r = rightChild(i), smallest = i;
        if (l < heap->size && heap->entry[l].dist < heap->entry[smallest].dist) {smallest = l;}
        if (r < heap->size && heap->entry[r].dist < heap->entry[smallest].dist) {smallest = r;}
        if (smallest == i) {break;}
        heapEntrySwap(&heap->entry[i], &heap->entry[smallest]);
        i = smallest;
    }
}

heapEntry pop(minHeap *heap)
{
    //Pops entry, deletes root by replacing it with the last element
    //New root is then sifted down to preserve minHeap property
    heapEntry top = heap->entry[0];
    heap->size--;
    heap->entry[0] = heap->entry[heap->size];
    siftdown(heap,0);
    return top;
}

void heapEntrySwap(heapEntry *a, heapEntry *b) {
    heapEntry tmp = *a;
    *a = *b;
    *b = tmp;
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

/*If this tries to use array indicies
 *without using the graph struct
 *(which stores the size of the nodes array and the size of the edges array)
 *this is going to cause problems
 *(most likely out-of-bounds memory read errors)
*/
Path *Dijkstras(Node *startNode, Node *endNode, Graph* graph)
{
    int nodeCount = graph->nodeCount;

    minHeap heap;
    int heapCapacity = nodeCount;
    if (initHeap(&heap, heapCapacity) != 0)//Initializes heap
    {
        printf("Heap initialization failed");
    }

    //Array for each vertex (node)
    //Stores the shortest route between start vertex d[s] and d[v]
    //initial value is infinity
    int *dist = malloc(nodeCount * sizeof(int));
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

    while (heap.size > 0) //CHANGE LATER!! DOESNT WORK LIKE THIS I DONT THINK!!
    {
        heapEntry cur = pop(&heap);
        int u = cur.node->nodeID;

        if (marked[u] == true){continue;}
        marked[u] = true;

        if (cur.node == endNode){break;}

        for (int i = 0; i < cur.node->amountOfOutgoingEdges; i++) {

        }
    }

    free(dist);
    free(pred);
    free(marked);
}

double heuristic (Node* currentNode, Node* endNode)
{
    //Not added yet for A star
    return 0;
}

Path *AStar(Node* startNode, Node* endNode, Graph* graph)
{

}


//TODO: Vertex relaxation helper function

void relax(minHeap *heap, int *dist, int *pred, bool *marked, Node *u, Edge *e) {

}