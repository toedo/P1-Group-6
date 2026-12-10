#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "csv_importer.h"
#include "graph.h"
//The pathfinding algorithms Djikstras and A* are (to a degree) interchangeable (they use the same start and end nodes)

//Dijkstras algorithm, finds shortest path between two points
Path *Dijkstras(Node *startNode, Node *endNode, Graph* graph);
//Dijkstras algorithm, modified for use in the larger Chinese Postman algorithm
Path *DijkstrasToDeficitNode(Node* surplusNode, Graph* graph, const int* nodeImbalances);
//The A* algorithm
Path *AStar(Node* startNode, Node* endNode, Graph* graph);

//Implementation of the chinese postman problem
//We do not necessarily know the end node, if its a eulerian circuit the start- and end node are identical.
//It could also just be a complete random node somewhere
Path* ChinesePostman(Node* startNode, Graph* graph);
int CalculateNodeImbalance(Node* node);
//Structure of heaps (double because travel times have decimal values)
typedef struct
{
    double dist;
    Node* node;
} heapEntry;

typedef struct
{
    int size;
    int capacity;
    heapEntry* entry;
} minHeap;

int rightChild(int i);
int leftChild(int i);
int parent(int i);

//Function returns -1 if memory allocation for the heap entry failed
int push(minHeap *heap, double dist, Node* node);
//The function removes and then returns the minimum heap entry, so that the algorithm can access the node and its priority(distance)
heapEntry pop(minHeap *heap);
//Function returns -1 if memory allocation for the heap failed
int initHeap(minHeap *heap, int capacity);
void heapEntrySwap(heapEntry *a, heapEntry *b);

int PrintPathToConsole(const Path* path);
double CalculatePathLength(const Path* path);
Graph* MakeEulerian(Graph* graph);
Path* Hierholzers(Graph* graph);
#endif