#include "graph.h"

//TODO: Fix
Graph* CopyGraph(const Graph* originalGraph) {
    //Allocating new arrays / structs
    Graph* newGraph = calloc(1, sizeof(Graph));
    Node* newNodes = calloc(originalGraph->nodeCount,sizeof(Node));
    Edge* newEdges = calloc(originalGraph->edgeCount,sizeof(Edge));
    Path* newPaths = calloc(originalGraph->pathCount,sizeof(Path));
    //Making sure they were allocated correctly
    if (newNodes == NULL || newEdges == NULL || newPaths == NULL || newGraph == NULL) {
        printf("Failed to allocate memory for new graph");
        exit(EXIT_FAILURE);
    }
    //
    //Copying over the data begins
    //

    /*
     *To properly structure / order the copying of this data
     *a "top-down" approach is used
     *Where first variables directly inside the graph struct is copied
     *then the arrays, then the structs inside those arrays,
     *and then references between those structs in the arrays
     */
    newGraph->nodeCount = originalGraph->nodeCount;
    newGraph->edgeCount = originalGraph->edgeCount;
    newGraph->pathCount = originalGraph->pathCount;

    newGraph->nodes = newNodes;
    newGraph->edges = newEdges;
    newGraph->paths = newPaths;

    memcpy(newGraph->nodes, originalGraph->nodes, sizeof(Node) * originalGraph->nodeCount);
    memcpy(newGraph->edges, originalGraph->edges, sizeof(Edge) * originalGraph->edgeCount);
    memcpy(newGraph->paths, originalGraph->paths, sizeof(Path) * originalGraph->pathCount);

    //
    //Nodes have their data copied over and the pointers are corrected
    //
    for (int i = 0; i < newGraph->nodeCount; i++) {
        Node* newNode = &newNodes[i]; //The new node in the array
        Node* referenceNode = &originalGraph->nodes[i]; //The "same" node in the old array

        newNode->outgoingEdges = calloc(newNode->amountOfOutgoingEdges, sizeof(*newNode->outgoingEdges));
        newNode->incomingEdges = calloc(newNode->amountOfIncomingEdges, sizeof(*newNode->incomingEdges));
        if (newNode->outgoingEdges == NULL || newNode->incomingEdges == NULL) {
            printf("Failed to allocate memory for new node incoming and outgoing edges");
            exit(EXIT_FAILURE);
        }

        for (int j = 0; j < newNode->amountOfOutgoingEdges; j++) {
            newNode->outgoingEdges[j] = &newGraph->edges[referenceNode->outgoingEdges[j]->edgeID];
        }
        for (int j = 0; j < newNode->amountOfIncomingEdges; j++) {
            newNode->incomingEdges[j] = &newGraph->edges[referenceNode->incomingEdges[j]->edgeID];
        }

    }
    //
    //Now it's time for edges to have their data copies over
    //
    for (int i = 0; i < newGraph->edgeCount; i++) {
        Edge* newEdge = &newEdges[i]; //New edge to put the data in and add the correct pointers to
        Edge* referenceEdge = &originalGraph->edges[i]; //The "original edge

        //To and from node pointers
        newEdge->fromNode = &newGraph->nodes[newEdge->fromNodeID];
        newEdge->toNode = &newGraph->nodes[newEdge->toNodeID];
        //And the pointer to the reverse edge
        if (referenceEdge->reverseEdge != NULL) {
            newEdge->reverseEdge = &newGraph->edges[referenceEdge->reverseEdgeID];
        } else {
            newEdge->reverseEdge = NULL;
        }
        //String arrays are allocated
        newEdge->roadName = calloc(strlen(referenceEdge->roadName)+1, sizeof(char));
        newEdge->roadType = calloc(strlen(referenceEdge->roadType)+1, sizeof(char));
        newEdge->linestringGeometry = calloc(strlen(referenceEdge->linestringGeometry)+1, sizeof(char));
        newEdge->OSMEdgeID = calloc(strlen(referenceEdge->OSMEdgeID)+1, sizeof(char));
        if (newEdge->roadName == NULL || newEdge->roadType == NULL || newEdge->linestringGeometry == NULL || newEdge->OSMEdgeID == NULL) {
            printf("Failed to allocate memory copied edge strings");
            exit(EXIT_FAILURE);
        }
        //The data is copied over into the new string arrays
        strcpy(newEdge->roadName, referenceEdge->roadName);
        strcpy(newEdge->roadType, referenceEdge->roadType);
        strcpy(newEdge->linestringGeometry, referenceEdge->linestringGeometry);
        strcpy(newEdge->OSMEdgeID, referenceEdge->OSMEdgeID);
    }
    //
    //And then it is time for the path data to be copied over
    //
    for (int i = 0; i < newGraph->pathCount; i++) {
        Path* path = &newPaths[i];
        path->associatedGraph = newGraph;

        for (int j = 0; j <path->edgesTraversed; j++) {

        }

        for (int j = 0; j < path->nodesTraversed; j++) {
            
        }

    }

    return newGraph;
}

Graph* TrimGraphByLonLat(Graph* originalGraph, double lon1, double lon2, double lat1, double lat2) {
    //We don't make changes to the original
    //instead it depends on the implementation
    //if the graph needs freeing or not
    Graph* newGraph = CopyGraph(originalGraph);

    //For each node in the new graph, check if said node is inside the defined bounds

    //Then update the associated ID to that node, this should be 0-indexed
    //For each edge connecting to that node, update the associated
    return NULL;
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

//Helper function for CopyGraph to help find copy errors
Edge* FindCopiedEdge(const Graph* originalGraph, Graph* newGraph, const Edge* originalEdge) {
    if (originalEdge == NULL) {
        return NULL;
    }

    for (int i = 0; i < originalGraph->edgeCount; i++) {
        if (originalEdge == &originalGraph->edges[i]) {
            return &newGraph->edges[i];
        }
    }

    return NULL;
}

Node* FindCopiedNode(const Graph* originalGraph, Graph* newGraph, const Node* originalNode) {
    if (originalNode == NULL) {
        return NULL;
    }

    for (int i = 0; i < originalGraph->nodeCount; i++) {
        if (originalNode == &originalGraph->nodes[i]) {
            return &newGraph->nodes[i];
        }
    }

    return NULL;
}