#include "graph.h"
void AddNodeAndUpdateEdges() {

}
//TODO: Fix
Graph* CopyGraph(Graph* originalGraph) {
    //Allocating new arrays / structs
    Graph* newGraph = calloc(1, sizeof(Graph));
    Node* newNodes = calloc(originalGraph->nodeCount,sizeof(Node));
    Edge* newEdges = calloc(originalGraph->edgeCount,sizeof(Edge));
    Path* newPaths = calloc(originalGraph->pathCount,sizeof(Path));
    //Making sure they were allocated correctly
    if (newNodes == NULL || newEdges == NULL || newPaths == NULL) {
        printf("Failed to allocate memory for new graph");
        exit(EXIT_FAILURE);
    }
    //Copying over all the data
    newGraph->nodeCount = originalGraph->nodeCount;
    newGraph->edgeCount = originalGraph->edgeCount;
    newGraph->pathCount = originalGraph->pathCount;

    newGraph->nodes = newNodes;
    newGraph->edges = newEdges;
    newGraph->paths = newPaths;

    memcpy(newGraph->nodes, originalGraph->nodes, sizeof(Node) * originalGraph->nodeCount);
    memcpy(newGraph->edges, originalGraph->edges, sizeof(Edge) * originalGraph->edgeCount);
    memcpy(newGraph->paths, originalGraph->paths, sizeof(Path) * originalGraph->pathCount);

    //TODO: Relink the nodes and edges with pointers - (Noah laver den her senere 1/12/2026)
    //This should NOT depend on csv_importer or similar, as this would restrict large parts
    //of the program to relying on this, it would instead be preferable to find a better solution

    //Overwriting the incorrect pointers in newGraph that go to originalGraph data
    //With correct pointers to other elements in newGraph
    for (int i = 0; i < newGraph->nodeCount; i++) {
        Node* newNode = &newNodes[i];
        Node* referenceNode = &originalGraph->nodes[i];

        newNode->outgoingEdges = calloc(newNode->amountOfOutgoingEdges, sizeof(Edge));
        newNode->incomingEdges = calloc(newNode->amountOfIncomingEdges, sizeof(Edge));
        //NULL pointer checks

        //The array ids for the various stuff should basically
        //be transferred one-to-one so I can just use the old array ids
        //and find the new pointers using the array ids
        for (int j = 0; j < newNode->amountOfOutgoingEdges; j++) {
            //TODO: Continue writing this
            if (referenceNode->outgoingEdges[j] == NULL) {
                break;
            }
            //TODO: FIX
            //This is wrong it needs to be *appended* to the already existing outgoingEdges
            newNode->outgoingEdges[j] = &newGraph->edges[referenceNode->outgoingEdges[j]->edgeID];

        }

        for (int j = 0; j < newNode->amountOfIncomingEdges; j++) {

        }

    }
    for (int i = 0; i < newGraph->edgeCount; i++) {
        Edge* edge = &newEdges[i];
        edge->fromNode = NULL;
        edge->toNode = NULL;
        edge->roadName = NULL;
        edge->roadType = NULL;
        edge->linestringGeometry = NULL;
        edge->OSMEdgeID = NULL;
    }

    return newGraph;
}

Graph* TrimGraphByLonLat(Graph* originalGraph, double lon1, double lon2, double lat1, double lat2) {
    //We dont make changes to the original
    //instead it depends on the implementation
    //if the graph needs freeing or not
    Graph* newGraph = CopyGraph(originalGraph);

    //For each node in the new graph, check if said node is inside the defined bounds

    //Then update the associated ID to that node, this should be 0-indexed
    //For each edge connecting to that node, update the associated
}

bool IsGraphStronglyConnected(Graph* graph) {
    return false;
}

/**
 * Frees a Graph, includes nodes array and edges array
 * Consequently, arrays of nodes and edges MUST be associated with only one graph
 * Otherwise other graphs could try to access freed memory
 * @param graph Pointer to the graph struct to be freed
 * @return 0 on success, otherwise an error occurred
 */
int FreeGraph(Graph* graph) {
    if (graph == NULL) {
        printf("Failed to free graph, as graph pointer was NULL\n");
        return -1;
    }
    //freeing edges content
    for (int i = 0; i < graph->edgeCount; i++) {
        Edge* edge = &graph->edges[i];
        //First freeing the strings pointed to by each edge
        free(edge->roadName);
        free(edge->roadType);
        free(edge->linestringGeometry);
        free(edge->OSMEdgeID);
    }
    //Freeing each of the node adjacency arrays
    for (int i = 0; i < graph->nodeCount; i++) {
        Node* node = &graph->nodes[i];
        free(node->outgoingEdges);
        free(node->incomingEdges);
    }

    //Freeing each of the associated paths
    for (int i = 0; i < graph->pathCount; i++) {
        Path* path = &graph->paths[i];
        free(path->edges);
        free(path->nodes);
    }

    //freeing the arrays with the edges etc. themselves
    free(graph->edges);
    free(graph->nodes);
    free(graph->paths);

    //lastly freeing the graph itself
    free(graph);

    return 0;
}