#include "graph.h"

/**
 * Creates a new graph, that is a subset of originalGraph, which is inside a polygon
 * defined by an array of raylib Vector2 points. Then returns this new graph.
 *
 * PATHS ARE NOT PRESERVED.
 * @param originalGraph The input graph where the return graph is initially copied from.
 * @param points Array pointer to an array of raylib Vector2 points.
 * @param pointCount The number of Vector2 points.
 * @return Returns a graph where all the nodes are inside the polygon defined by the points array.
 */
Graph* TrimGraphByPolygon(const Graph* originalGraph, Vector2* points, int pointCount) {
    //We don't make changes to the original
    //instead it depends on the implementation
    //if the graph needs freeing or not
    Graph* newGraph = CopyGraph(originalGraph);

    //Delete paths from newGraph
    for (int i = 0; i < newGraph->pathCount; i++) {
        Path* path = &newGraph->paths[i];
        free(path->edges);
        free(path->nodes);
    }
    free(newGraph->paths);

    //deleting the adjacency arrays, as these will break
    //when the nodes and edges are moved into the new arrays
    for (int i = 0; i < newGraph->nodeCount; i++) {
        Node* node = &newGraph->nodes[i];
        free(node->outgoingEdges);
        free(node->incomingEdges);
    }

    //Setting all the pointers in the edges to null
    //As these will otherwise break when the edges are moved into the new arrays
    for (int i = 0; i < newGraph->edgeCount; i++) {
        Edge* edge = &newGraph->edges[i];
        edge->reverseEdge = NULL;
        edge->fromNode = NULL;
        edge->toNode = NULL;
    }

    //allocating space for the trimmed nodes and edges
    int numberOfTrimmedNodes = 0;
    Node* trimmedNodes = NULL;
    int numberOfTrimmedEdges = 0;
    Edge* trimmedEdges = NULL;


    //For each node in the new graph, check if said node is inside the defined bounds
    for (int i = 0; i < newGraph->nodeCount; i++) {
        Node* node = &newGraph->nodes[i];
        bool isInSideShape = CheckCollisionPointPoly(node->coords, points, pointCount);
        if (isInSideShape) {
            int tempCount = numberOfTrimmedNodes++;
            Node* temp = realloc(trimmedNodes, sizeof(Node) * tempCount);
            if (temp == NULL) {
                printf("Memory allocation failed");
                exit(EXIT_FAILURE);
            }
            trimmedNodes = temp;
            numberOfTrimmedNodes = tempCount;
            memcpy(&trimmedNodes[numberOfTrimmedNodes-1], node, sizeof(Node));
        }
    }
    //For each edge, check if both it's to-node and from-node are inside the defined bounds
    for (int i = 0; i < newGraph->edgeCount; i++) {
        Edge* edge = &newGraph->edges[i];
        //checking if the nodes were added to the array of nodes that were inside the shape
        int toNodeIndex = binarySearchForNodeID(trimmedNodes, 0, numberOfTrimmedNodes, edge->toNodeID);
        int fromNodeIndex = binarySearchForNodeID(trimmedNodes, 0, numberOfTrimmedNodes, edge->fromNodeID);
        if (toNodeIndex == -1 || fromNodeIndex == -1) {
            continue; //Skips to next iteration since the to-node or from-node wasn't found
        }
        //Loop will only reach here if both the to-node and the from-node is present
        //Copies edge into the array of edges inside the shape
        int tempCount = numberOfTrimmedEdges++;
        Edge* temp = realloc(trimmedEdges, sizeof(Edge) * tempCount);
        if (temp == NULL) {
            printf("Memory allocation failed");
            exit(EXIT_FAILURE);
        }
        trimmedEdges = temp;
        numberOfTrimmedEdges = tempCount;
        memcpy(&trimmedEdges[numberOfTrimmedEdges-1], edge, sizeof(Edge));
    }

    //Then update the associated nodeID for each node to be its array index, this should be 0-indexed
    //update each edge accordingly (this is going to be one expensive operation T_T)
    RecalculateLinearID(newGraph);
    //For each edge connecting to that node, update the associated pointers and ids etc.
    LinkNodesAndEdgesByLinearID(newGraph);
    return newGraph;
}

/**
 * Requires nodes array to be sorted by nodeID.
 * Iterates over the nodes array, updating the toNodeID and fromNodeID
 * for matching edges to the current node, setting them to the array index of the node.
 * Then recalculating nodeID to be the array index.
 * @param graph
 */
void RecalculateLinearID(Graph* graph) {
    //For each node in the graph...
    for (int i = 0; i < graph->nodeCount; i++) {
        Node* node = &graph->nodes[i];

        //for each of the matching edges',
        //update toNodeID and fromNodeID
        //to the current array index of the current node (0, 1.. nodeCount)
        for (int j = 0; j < graph->edgeCount; j++) {
            Edge* edge = &graph->edges[j];
            if (edge->fromNodeID == node->nodeID) {
                edge->fromNodeID = i;
            }
            if (edge->toNodeID == node->nodeID) {
                edge->toNodeID = i;
            }
        }
        //then lastly update the own node's nodeID
        //to the current array index
        node->nodeID = i;
    }
}

/**
 * Makes a copy of the original graph, setting up pointers and arrays for everything.
 * Nothing in the new graph points back at the original graph.
 * (Otherwise memory could accidentally be freed twice, and ownership would be a nightmare)
 * @param originalGraph
 * @return Returns a pointer to an independent copy of the original Graph.
 */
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
    //First removing old copied pointers, to prevent accidentally messing up the original graph
    for (int i = 0; i < originalGraph->pathCount; i++) {
        newGraph->paths[i].edges = NULL;
        newGraph->paths[i].nodes = NULL;
    }

    //TODO: Maybe some error checking in the path copying part?
    for (int i = 0; i < originalGraph->pathCount; i++) {
        Path* originalPath = &originalGraph->paths[i];
        Path* newPath = &newGraph->paths[i];
        newPath->associatedGraph = newGraph;

        //Updating all the edge pointers for the new path
        newPath->edges = calloc(originalPath->edgesTraversed,sizeof(*newPath->edges));
        //check for null
        for (int j = 0; j < originalPath->edgesTraversed; j++) {
            newPath->edges[j] = &newGraph->edges[originalPath->edges[j]->edgeID];
        }

        //Updating all the edge pointers for the new path
        newPath->nodes = calloc(originalPath->nodesTraversed,sizeof(*newPath->nodes));
        for (int j = 0; j < originalPath->nodesTraversed; j++) {
            newPath->nodes[j] = &newGraph->nodes[originalPath->nodes[j]->nodeID];
        }

    }

    //Now everything (nodes, edges, paths) should have been copied properly, and pointers should have been updated
    return newGraph;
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

/**
 * Assumes edgeID is equivalent to array index, assumes nodeID is equivalent to array index.
 * Because that's the way it is in the data we are working from.
 * Creates pointers between corresponding associated notes and edges
 * @param graph
 * @return returns 0 on success, otherwise an error has occurred
 */
int LinkNodesAndEdgesByLinearID(Graph* graph) {
    int retVal = 0;
    //loop over edges array
    for (int i = 0; i < graph->edgeCount; i++) {
        Edge* edge = &graph->edges[i];
        //Checks that the fromNodeID and the toNodeID are both valid indexes
        if (edge->fromNodeID < 0 || edge->fromNodeID >= graph->nodeCount
            || edge->toNodeID < 0 || edge->toNodeID >= graph->nodeCount) {
            retVal = -1;
            printf("Error: fromNodeID or toNodeID missing! Skipped adding edge.\n");
            continue;
        }
        //Since both of these indexes exist, both of the corresponding nodes have pointers added at once
        //This prevents any kind of "hanging chad" where an edge only has one of the proper pointers
        //For example if a graph was trimmed down and happened to "cut" between two connected nodes
        edge->fromNode = &graph->nodes[edge->fromNodeID];
        edge->toNode = &graph->nodes[edge->toNodeID];
        //Now the fromNode should have the current edge added to its outgoingEdges
        if (AppendOutgoingEdgeToNode(edge, edge->fromNode) != 0) {
            printf("Error: Failed to connect outgoing edge to start node.\n");
            retVal = -1;
            continue;
        }
        //And the toNode should have the current edge added to its incomingEdges
        if (AppendIncomingEdgeToNode(edge, edge->toNode) != 0) {
            //If the previous append operation succeeded, but the current one failed
            //Undo the previous append operation and skip the rest of this edge
            printf("Error: Failed to connect incoming edge to destination node.\n");
            edge->fromNode->amountOfOutgoingEdges--;
            retVal = -1;
            continue;
        }

        //reverse edge pointers
        if (!edge->isOneway) {
            if (edge->reverseEdgeID < 0 || edge->reverseEdgeID >= graph->edgeCount) {
                retVal = -1;
                continue;
            }
            edge->reverseEdge = &graph->edges[edge->reverseEdgeID];
        }
    }

    return retVal;
}

/**
 * Helper function that creates pointers between an edge that starts at a node
 * Returns 0 on success, -1 for an error
 * @param edge outgoing edge
 * @param node start node
 * @return returns 0 on success
 */
int AppendOutgoingEdgeToNode(Edge* edge, Node* node) {
    //Temporary values are used to prevent overwriting existing memory in case of a realloc failure.
    int newCount = node->amountOfOutgoingEdges + 1;
    Edge** temp = realloc(node->outgoingEdges,sizeof(Edge*)*newCount);
    if (temp == NULL) {
        printf("Memory allocation failed");
        return -1;
    }

    //Adds the outgoing edge to the node
    temp[newCount-1] = edge;
    node->outgoingEdges = temp;
    node->amountOfOutgoingEdges = newCount;

    return 0;
}

/**
 * Helper function that creates pointers between an edge that ends at a node
 * Returns 0 on success, -1 for an error
 * @param edge incoming edge
 * @param node end node
 * @return returns 0 on success
 */
int AppendIncomingEdgeToNode(Edge* edge, Node* node) {
    //Temporary values are used to prevent overwriting existing memory in case of a realloc failure.
    int newCount = node->amountOfIncomingEdges + 1;
    Edge** temp = realloc(node->incomingEdges,sizeof(*node->incomingEdges)*newCount);
    if (temp == NULL) {
        printf("Memory allocation failed");
        return -1;
    }

    //Adds the incoming edge to the node
    temp[newCount-1] = edge;
    node->incomingEdges = temp;
    node->amountOfIncomingEdges = newCount;

    return 0;
}

/**
 * Binary search through a nodes array sorted by nodeID (where each ID should be unique).
 * @param nodes Array of nodes sorted by nodeID with no nodes having the same ID.
 * @param left Should usually be 0, lowest array index being searched in nodes.
 * @param right Should usually be nodesCount, highest array index being check in nodes.
 * @param targetNodeID The nodeID being search for.
 * @return Returns the array index of the first node found to have the targeted NodeID.
 */
int binarySearchForNodeID(Node* nodes, int left, int right, int targetNodeID)
{
    // While there are still nodes left to be searched through
    while (left <= right)
    {
        // calculating midpoint
        int mid = left + (right - left) / 2;

        // Check if we found the target node ID
        if (nodes[mid].nodeID == targetNodeID)
        {
            return mid;
        }

        // If targetNodeID greater than nodes[mid].nodeID
        // ignore left half (the smaller half)
        if (nodes[mid].nodeID < targetNodeID)
        {
            left = mid + 1;
        }

        // If targetNodeID is smaller than or equal to nodes[mid].nodeID,
        // ignore right half (the bigger half)
        else
        {
            right = mid - 1;
        }
    }

    // If we reach here, then element was not present
    return -1;
}
