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
Graph* TrimGraphByPolygon(const Graph* originalGraph, const Vector2* points, const int pointCount) {

    // Validate input
    if (originalGraph == NULL || points == NULL || pointCount < 3) {
        printf("Invalid arguments supplied to TrimGraphByPolygon\n");
        exit(EXIT_FAILURE);
    }
    //We don't make changes to the original
    //instead it depends on the implementation
    //if the graph needs freeing or not
    Graph* newGraph = CopyGraph(originalGraph);
    if (newGraph == NULL) {
        printf("Failed to allocate memory for new graph");
        exit(EXIT_FAILURE);
    }
    printf("Trim Graph By Polygon: Original vs copied graph: \n");
    printf("Original graph: %d nodes, %d edges\n",
    originalGraph->nodeCount, originalGraph->edgeCount);

    printf("Copied graph:   %d nodes, %d edges\n",
        newGraph->nodeCount, newGraph->edgeCount);


    // Store the original count before replacing the array
    const int originalEdgeCount = newGraph->edgeCount;

    //Delete paths from newGraph
    for (int i = 0; i < newGraph->pathCount; i++) {
        const Path* path = &newGraph->paths[i];
        free(path->edges);
        free(path->nodes);
    }
    free(newGraph->paths);
    newGraph->paths = NULL;
    newGraph->pathCount = 0;

    //deleting the adjacency arrays, as these will break
    //when the nodes and edges are moved into the new arrays

    //Deleting Node adjacency arrays
    for (int i = 0; i < newGraph->nodeCount; i++) {
        Node* node = &newGraph->nodes[i];

        free(node->outgoingEdges);
        free(node->incomingEdges);

        node->outgoingEdges = NULL;
        node->incomingEdges = NULL;

        node->amountOfOutgoingEdges = 0;
        node->amountOfIncomingEdges = 0;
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
    //oldToNewEdgeIndex maps an edge's old arrays index to its new arrays index
    // value of -1 means the edge was trimmed
    int* oldToNewEdgeIndex = NULL;

    if (originalEdgeCount > 0) {
        oldToNewEdgeIndex = malloc(sizeof(*oldToNewEdgeIndex) * originalEdgeCount);

        if (oldToNewEdgeIndex == NULL) {
            printf("Failed to allocate edge index mapping\n");
            exit(EXIT_FAILURE);
        }

        for (int i = 0; i < originalEdgeCount; i++) {
            oldToNewEdgeIndex[i] = -1;
        }
    }


    //For each node in the new graph, check if said node is inside the defined bounds
    for (int i = 0; i < newGraph->nodeCount; i++) {
        const Node* node = &newGraph->nodes[i];
        const bool isInSideShape = CheckCollisionPointPoly(node->coords, points, pointCount);
        if (!isInSideShape) {
            continue;
        }
        // Calculate the new array size
        const int newIndex = numberOfTrimmedNodes;
        const int newCount = newIndex + 1;

        // Allocate space for the additional node
        Node* temp = realloc(trimmedNodes,sizeof(*trimmedNodes) * newCount);

        if (temp == NULL) {
            printf("Failed to allocate trimmed nodes\n");
            exit(EXIT_FAILURE);
        }

        trimmedNodes = temp;

        // Copy the node data
        trimmedNodes[newIndex] = *node;

        // Reset adjacency pointers because they will be rebuilt later
        trimmedNodes[newIndex].outgoingEdges = NULL;
        trimmedNodes[newIndex].incomingEdges = NULL;

        trimmedNodes[newIndex].amountOfOutgoingEdges = 0;
        trimmedNodes[newIndex].amountOfIncomingEdges = 0;

        // Update the count only after successful insertion
        numberOfTrimmedNodes = newCount;
    }


    //For each edge, check if both it's to-node and from-node are inside the defined bounds
    for (int i = 0; i < newGraph->edgeCount; i++) {
        const Edge* edge = &newGraph->edges[i];

        //If there are no nodes just skip it, skip everything.
        if (numberOfTrimmedNodes == 0) {
            continue;
        }
        //checking if the nodes were added to the array of nodes that were inside the shape
        //Finding both node array indexes
        const int toNodeIndex = binarySearchForNodeID(trimmedNodes, 0, numberOfTrimmedNodes - 1, edge->toNodeID);
        const int fromNodeIndex = binarySearchForNodeID(trimmedNodes, 0, numberOfTrimmedNodes - 1, edge->fromNodeID);

        if (toNodeIndex == -1 || fromNodeIndex == -1) {
            continue; //Skips to next iteration since the to-node or from-node wasn't found
        }
        //Loop will only reach here if both the to-node and the from-node is present
        //Copies edge into the array of edges inside the shape
        const int newIndex = numberOfTrimmedEdges;
        const int newCount = newIndex + 1;

        Edge* temp = realloc(trimmedEdges, sizeof(Edge) * newCount);
        if (temp == NULL) {
            printf("Memory allocation failed\n");
            exit(EXIT_FAILURE);
        }

        trimmedEdges = temp;
        trimmedEdges[newIndex] = *edge;

        //The endpoint IDs must now refer to positions in the trimmed node array.
        trimmedEdges[newIndex].fromNodeID = fromNodeIndex;
        trimmedEdges[newIndex].toNodeID = toNodeIndex;

        // The edge's new ID is its new array index
        trimmedEdges[newIndex].edgeID = newIndex;

        // These pointers will be rebuilt later
        trimmedEdges[newIndex].fromNode = NULL;
        trimmedEdges[newIndex].toNode = NULL;
        trimmedEdges[newIndex].reverseEdge = NULL;

        // Remember where this edge ended up
        oldToNewEdgeIndex[i] = newIndex;

        // Update the count
        numberOfTrimmedEdges = newCount;
    }

    //All the edges inside the shape have now been found.
    //So we can translate old reverseEdgeIDs now
    //into the new array indexes.

    //Recalculating reverse edge IDs
    for (int i = 0; i < originalEdgeCount; i++) {
        const int newIndex = oldToNewEdgeIndex[i];

        // Skip edges that were not retained
        if (newIndex == -1) {
            continue;
        }

        const Edge* originalEdge = &newGraph->edges[i];
        Edge* trimmedEdge = &trimmedEdges[newIndex];

        // One-way edges do not need reverse edge pointers
        if (trimmedEdge->isOneway) {
            trimmedEdge->reverseEdge = NULL;
            trimmedEdge->reverseEdgeID = -1;
            continue;
        }

        const int oldReverseID = originalEdge->reverseEdgeID;
        //The original graph assumes reverseEdgeID corresponds to the original edge array index.
        //Here we are just verifying that the reverse edge exists and was retained properly
        //(As far as I know reverse Edges should ALWAYS be retained,
        //this is just a precaution in case something bad happened)
        if (oldReverseID < 0 || oldReverseID >= originalEdgeCount || oldToNewEdgeIndex[oldReverseID] == -1) {
            printf("Error: A retained edge has no retained reverse edge\n");
            exit(EXIT_FAILURE);
        }
        // Assign the new reverse edge ID
        trimmedEdge->reverseEdgeID = oldToNewEdgeIndex[oldReverseID];
    }

    //Recalculating  node IDs
    //Since the order of nodes was preserved, we can just set their id to their array index!
    for (int i = 0; i < numberOfTrimmedNodes; i++) {
        trimmedNodes[i].nodeID = i;
    }

    //String ownership and freeing discarded edges
    //The preserved edges got moved into trimmedEdges, including their string pointers,
    //ownership should move with it, so for completely discarded edges everything should be freed
    //But for copied over (trimmed) edges, only the old edge structs, but not their associated string pointers
    //should be freed
    for (int i = 0; i < originalEdgeCount; i++) {

        if (oldToNewEdgeIndex[i] != -1) {
            continue;
        }

        const Edge* edge = &newGraph->edges[i];

        free(edge->roadName);
        free(edge->roadType);
        free(edge->linestringGeometry);
        free(edge->OSMEdgeID);
    }
    //Now we move all of these new arrays etc. into our proper new graph and free the old data!
    free(newGraph->nodes);
    free(newGraph->edges);

    newGraph->nodes = trimmedNodes;
    newGraph->edges = trimmedEdges;

    newGraph->nodeCount = numberOfTrimmedNodes;
    newGraph->edgeCount = numberOfTrimmedEdges;

    //The mapping is no longer needed
    free(oldToNewEdgeIndex);


    //Rebuild all node and edge pointers

    if (LinkNodesAndEdgesByLinearID(newGraph) != 0) {

        printf("Failed to rebuild node and edge relationships\n");

        FreeGraph(newGraph);
        exit(EXIT_FAILURE);
    }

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
        //to the current array index of the current node (0, 1... nodeCount)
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
    if (originalGraph == NULL) {
        printf("Failed to copy graph, as original graph pointer was null\n");
        return NULL;
    }
    if (originalGraph->nodeCount == 0 || originalGraph->edgeCount == 0 || originalGraph->nodes == NULL || originalGraph->edges == NULL) {
        printf("Failed to copy graph, as original graph contained either no edges or no nodes");
        return NULL;
    }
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
        const Edge* referenceEdge = &originalGraph->edges[i]; //The "original edge"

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

    if (graph == NULL) {
        printf("Failed to link graph, as graph pointer was NULL\n");
        return -1;
    }

    int retVal = 0;
    //loop over edges array
    for (int i = 0; i < graph->edgeCount; i++) {

        Edge* edge = &graph->edges[i];
        //Checks that the fromNodeID and the toNodeID are both valid indexes
        if (edge->fromNodeID < 0 || edge->fromNodeID >= graph->nodeCount
            || edge->toNodeID < 0 || edge->toNodeID >= graph->nodeCount) {

            printf("\nINVALID ENDPOINT IDs\n");
            printf("Edge array index: %d\n", i);
            printf("Edge ID: %d\n", edge->edgeID);
            printf("FromNodeID: %d\n", edge->fromNodeID);
            printf("ToNodeID: %d\n", edge->toNodeID);
            printf("Node count: %d\n", graph->nodeCount);

            retVal = -1;
            continue;
        }



        //Since both of these indexes exist, both of the corresponding nodes have pointers added at once
        //This prevents any kind of "hanging chad" where an edge only has one of the proper pointers
        //For example if a graph was trimmed down and happened to "cut" between two connected nodes
        edge->fromNode = &graph->nodes[edge->fromNodeID];
        edge->toNode = &graph->nodes[edge->toNodeID];

        //Add outgoing edge
        if (AppendOutgoingEdgeToNode(edge, edge->fromNode) != 0) {
            printf("\nFAILED TO APPEND OUTGOING EDGE\n");
            printf("Edge index: %d\n", i);
            printf("FromNodeID: %d\n", edge->fromNodeID);

            retVal = -1;
            continue;
        }

        //Add incoming edge
        if (AppendIncomingEdgeToNode(edge, edge->toNode) != 0) {

            printf("\nFAILED TO APPEND INCOMING EDGE\n");
            printf("Edge index: %d\n", i);
            printf("ToNodeID: %d\n", edge->toNodeID);

            //If the previous append operation succeeded, but the current one failed
            //Undo the previous append operation and skip the rest of this edge
            edge->fromNode->amountOfOutgoingEdges--;
            retVal = -1;
            continue;
        }



        //reverse edge pointers
        if (!edge->isOneway) {
            //Error check for ids
            if (edge->reverseEdgeID < 0 || edge->reverseEdgeID >= graph->edgeCount) {
                printf("\nINVALID REVERSE EDGE ID\n");
                printf("Edge index: %d\n", i);
                printf("Edge ID: %d\n", edge->edgeID);
                printf("ReverseEdgeID: %d\n",edge->reverseEdgeID);
                printf("isOneway: %d\n", edge->isOneway);

                retVal = -1;
                continue;
            }
            edge->reverseEdge = &graph->edges[edge->reverseEdgeID];
        } else {
            // One-way edges legitimately have no reverse edge.
            //Making sure to EXPLICITLY set it to NULL, even though calloc should mostly handle it
            edge->reverseEdge = NULL;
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
int binarySearchForNodeID(const Node* nodes, int left, int right, int targetNodeID)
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
// Creates an independent copy of a string.
// NULL input remains NULL.
char* DuplicateString(const char* original)
{
    if (original == NULL) {
        return NULL;
    }

    unsigned long long length = strlen(original);

    char* copy = malloc(length + 1);

    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, original, length + 1);

    return copy;
}

//This is basically implemented using a version of Kosaraju's algorithm
//Which like, identifies strongly connected graph components
Graph* ExtractLargestStronglyConnectedComponent(const Graph* originalGraph) {

    //First checking if input is invalid
    if (originalGraph == NULL || originalGraph->nodeCount < 0 || originalGraph->edgeCount < 0 ||
        originalGraph->nodes == NULL || originalGraph->edges == NULL) {
        printf("Graph is invalid\n");
        return NULL;
    }

    for (int i = 0; i < originalGraph->nodeCount; i++) {
        Node* node = &originalGraph->nodes[i];
        if (node->amountOfIncomingEdges < 0 || node->amountOfOutgoingEdges < 0) {
            printf("Invalid adjacency array in node\n");
            return NULL;
        }
    }
    const int n = originalGraph->nodeCount;
    const int e = originalGraph->edgeCount;

    for (int i = 0; i < originalGraph->edgeCount; i++) {
        Edge* edge = &originalGraph->edges[i];
        if (edge->fromNodeID < 0 || edge->fromNodeID >= n || edge->toNodeID < 0 || edge->toNodeID >= n) {
            printf("Edge has invalid toNodeID or invalid fromNodeID\n");
            return NULL;
        }
    }

    //Allocating temporary memory for Kosaraju's algorithm
    bool* isVisited = calloc(originalGraph->nodeCount, sizeof(bool));
    bool* inLargestSCC = calloc(originalGraph->nodeCount, sizeof(bool));

    int* finishOrder = calloc(n, sizeof(int));
    int* stack = calloc(n, sizeof(int));
    int* nextEdge = calloc(n, sizeof(int));
    int* componentNodes = calloc(n, sizeof(int));

    int* oldToNewNodeIndex = calloc(n, sizeof(int));
    int* oldToNewEdgeIndex = calloc(e, sizeof(int));

    //Making sure memory was properly allocated
    if (isVisited == NULL || inLargestSCC == NULL || finishOrder == NULL ||
        stack == NULL || nextEdge == NULL || componentNodes == NULL ||
        oldToNewNodeIndex == NULL || oldToNewEdgeIndex == NULL) {
        free(isVisited);
        free(inLargestSCC);
        free(finishOrder);
        free(stack);
        free(nextEdge);
        free(componentNodes);
        free(oldToNewNodeIndex);
        free(oldToNewEdgeIndex);
        printf("Failed to allocate memory for Kosaraju's algorithm");
        return NULL;
    }
    memset(isVisited, false, sizeof(bool));
    memset(inLargestSCC, false, sizeof(bool));
    memset(oldToNewNodeIndex, -1, sizeof(int) * n);
    memset(oldToNewEdgeIndex, -1, sizeof(int) * e);

    //Okay so like Kosaraju's is like, fist a depth first search using outgoing edges
    //Afaik, this is like, the order / cost to traverse to a place? To like, prevent backtracking?
    int orderCount = 0;
    for (int start = 0; start < n; start++) {
        const Node* startNode = &originalGraph->nodes[start];

        //Filtering out lonely nodes. Edges = roads, no roads no road network.
        if (startNode->amountOfIncomingEdges == 0 && startNode->amountOfOutgoingEdges == 0) {
            continue;
        }

        //If this is already like, part of a bigger SCC, it would have been marked visited
        if (isVisited[start]) {
            continue;
        }
        //and then a depth first search using outgoing edges
        //We start the depth first search for the current node by setting the top of the heap to 0
        //(We are using indexes for all this)
        int top = 0;

        stack[top] = start; //The first element in the heap is the current start node
        nextEdge[top] = 0; //This stored the index for the next outgoing / ingoing edge to check
        isVisited[start] = true; //We mark the current node as visited, so we don't backtrack later

        //While the current heap is non-empty
        while (top >= 0) {
            //We start the depth first search from the top of the stack
            int currentIndex = stack[top];
            const Node* currentNode = &originalGraph->nodes[currentIndex];

            //We check if there are any outgoing edges left,
            //Since you start with a DFS for the outgoing edges in Kosaraju's
            //(This could technically also be done with incoming edges first)
            if (nextEdge[top] < currentNode->amountOfOutgoingEdges) {
                Edge* edge = currentNode->outgoingEdges[nextEdge[top]];
                nextEdge[top]++;

                //If the current edge is invalid
                if (edge == NULL || edge->fromNodeID != currentIndex || edge->toNodeID < 0 || edge->toNodeID >= n) {
                    printf("Invalid outgoing adjacency node\n");
                    return NULL; //TODO: Make some kinda cleanup. Right now there is memory not being freed
                }

                const int nextNode = edge->toNodeID;

                //If the next node hasn't been found yet, add it to the DFS stack
                if (!isVisited[nextNode]) {

                    isVisited[nextNode] = true;

                    top++;

                    stack[top] = nextNode;
                    nextEdge[top] = 0;
                }
            } else {

                //All outgoing edges have been explored, so now the finishing order is recorded
                //(This is still inside the loop, so it happens iteratively)
                finishOrder[orderCount] = currentIndex;
                orderCount++;
                top--;
            }
        }
    }

    //Now we run the depth first search in "reverse" (using incoming edges)
    //Segments that can like, reach each other in both segments are a strongly connected component (SCC)
    memset(isVisited, 0, sizeof(bool) * (size_t)n); //We have to reset isVisited, since this is a new DFS
    int largestSCCSize = 0;
    //This (effectively) flips the stack upside down, which is done in Kosaraju's algorithm
    //As it is counting from the top down
    for (int i = orderCount - 1; i >= 0; i--) {
        const int start = finishOrder[i];

        //Current value in the stack is already in another SCC
        if (isVisited[start]) {
            continue;
        }

        //We are setting up a DFS again here
        int top = 0;
        stack[top] = start;
        isVisited[start] = true;
        //However this time we are also preparing to count SCC size
        int componentSize = 0;
        componentNodes[componentSize++] = start;

        while (top >= 0) {
            int currentIndex = stack[top];
            //Now we are going to be "eating" the stack to create SCC
            top--;
            const Node* currentNode = &originalGraph->nodes[currentIndex];

            for (int j = 0; j < currentNode->amountOfIncomingEdges; j++) {
                Edge* edge = currentNode->incomingEdges[j];

                if (edge == NULL || edge->toNodeID != currentIndex || edge->fromNodeID < 0 || edge->fromNodeID >= n) {
                    printf("Invalid incoming adjacency node\n");
                    return NULL; //TODO: Make some kinda cleanup. Right now there is memory not being freed
                }

                int previousNode = edge->fromNodeID;
                //Preventing backtracking
                if (!isVisited[previousNode]) {
                    //We throw it on the DFS stack
                    isVisited[previousNode] = true;
                    top++;
                    stack[top] = previousNode;
                    //And add it to an SCC
                    componentNodes[componentSize] = previousNode;
                    componentSize++;
                }
            }
        }
        //Once we are done traversing through all the possible SCC-nodes, we check if this component is
        //larger than the previously discovered largest SCC
        if (componentSize > largestSCCSize) {
            largestSCCSize = componentSize;
            //Reset array keeping track of indexes in largesSCC
            memset(inLargestSCC, 0, sizeof(bool) * (size_t)n);
            //For each node in this (now largest) SCC, add it to the inLargestSCC array
            //Since they're in the largest SCC
            for (int j = 0; j < componentSize; j++) {
                const int nodeIndex = componentNodes[j];
                inLargestSCC[nodeIndex] = true;
            }
        }
    }
    if (largestSCCSize == 0) {
        printf("No non-isolated nodes found\n");
        return NULL; //TODO: Cleanup
    }

    //This is where Kosaraju's algorithm ends

    //When the biggest strongly connected graph is identified with all the nodes, count em up
    int newNodeCount = 0;
    for (int i = 0; i < n; i++) {
        if (inLargestSCC[i]) {
            //We are saving the conversion between node array indices here,
            //where i is the old nodeID, and newNodeCount is the new nodeID
            oldToNewNodeIndex[i] = newNodeCount;
            newNodeCount++;
        }
    }

    //Then identify all the edges where both the to and from nodes are in the SCC, and add these to
    int newEdgeCount = 0;

    for (int i = 0; i < e; i++) {
        const Edge* edge = &originalGraph->edges[i];
        //If both the fromNode and the toNode are in the largest SCC
        if (inLargestSCC[edge->fromNodeID] && inLargestSCC[edge->toNodeID]) {
            //Save this new edge
            oldToNewEdgeIndex[i] = newEdgeCount;
            newEdgeCount++;
        }
    }

    //Now we have both all of the nodes and edges in the largest strongly connected component
    //So we create a graph from the SCC
    Graph* newGraph = calloc(1, sizeof(Graph));

    if (newGraph == NULL) {
        printf("Failed to allocate new graph\n");
        return NULL; //TODO: Make something better than just returning NULL, this is really messy
    }

    Node* newNodes = calloc(newNodeCount, sizeof(Node));
    Edge* newEdges = NULL;
    if (newEdgeCount > 0) {
        newEdges = calloc(newEdgeCount, sizeof(Edge));
    }

    if (newNodes == NULL || (newEdgeCount > 0 && newEdges == NULL)) {
        free(newNodes);
        free(newEdges);
        free(newGraph);

        printf("Failed to allocate new graph arrays\n");
        return NULL; //TODO: Cleanup functionality
    }
    //Assign node pointers for

    newGraph->nodes = newNodes;
    newGraph->edges = newEdges;

    newGraph->nodeCount = newNodeCount;
    newGraph->edgeCount = newEdgeCount;

    newGraph->paths = NULL;
    newGraph->pathCount = 0;

    //Copy the nodes in the largest SCC to nodes array
    for (int i = 0; i < n; i++) {

        if (!inLargestSCC[i]) {
            continue;
        }

        int newIndex = oldToNewNodeIndex[i];
        newGraph->nodes[newIndex] = originalGraph->nodes[i];
        //Recalculate node ID.
        newGraph->nodes[newIndex].nodeID = newIndex;

        //Adjacency arrays will be rebuilt. They're set to NULL since the new nodes array was
        //created using calloc
        newGraph->nodes[newIndex].outgoingEdges = NULL;
        newGraph->nodes[newIndex].incomingEdges = NULL;
        newGraph->nodes[newIndex].amountOfOutgoingEdges = 0;
        newGraph->nodes[newIndex].amountOfIncomingEdges = 0;
    }

    //Copy edges where both endpoints were retained to the new edges array
    //Including setting up new strings
    int newIndex = 0;

    for (int i = 0; i < e; i++) {

        const Edge* originalEdge = &originalGraph->edges[i];

        if (oldToNewEdgeIndex[i] == -1) {
            continue;
        }

        Edge* newEdge = &newGraph->edges[newIndex];

        //Copy scalar data.
        *newEdge = *originalEdge;

        //Assign new edge ID.
        newEdge->edgeID = newIndex;

        //Remap endpoint IDs.
        newEdge->fromNodeID = oldToNewNodeIndex[originalEdge->fromNodeID];
        newEdge->toNodeID = oldToNewNodeIndex[originalEdge->toNodeID];

        //Reset pointers before copying owned strings.
        newEdge->fromNode = NULL;
        newEdge->toNode = NULL;
        newEdge->reverseEdge = NULL;

        newEdge->roadName = NULL;
        newEdge->roadType = NULL;
        newEdge->linestringGeometry = NULL;
        newEdge->OSMEdgeID = NULL;

        //copy strings
        newEdge->roadName = DuplicateString(originalEdge->roadName);
        newEdge->roadType = DuplicateString(originalEdge->roadType);
        newEdge->linestringGeometry = DuplicateString(originalEdge->linestringGeometry);
        newEdge->OSMEdgeID = DuplicateString(originalEdge->OSMEdgeID);

        if ((originalEdge->roadName != NULL && newEdge->roadName == NULL) ||
            (originalEdge->roadType != NULL && newEdge->roadType == NULL) ||
            (originalEdge->linestringGeometry != NULL && newEdge->linestringGeometry == NULL) ||
            (originalEdge->OSMEdgeID != NULL && newEdge->OSMEdgeID == NULL)) {

            printf("Failed to copy edge strings\n");

            FreeGraph(newGraph);
            return NULL; //TODO: Make this better
        }

        newIndex++;
    }

    //Reverse edge IDs
    //TODO: Continue from here
    int forcedOnewayCount = 0;

    for (int i = 0; i < e; i++) {
        const int newEdgeIndex = oldToNewEdgeIndex[i];
        if (newEdgeIndex == -1) {
            continue;
        }

        const Edge* originalEdge = &originalGraph->edges[i];
        Edge* newEdge = &newGraph->edges[newEdgeIndex];
        const int oldReverseID = originalEdge->reverseEdgeID;

        // Preserve the one-way convention used by the importer.
        // Also handle missing or discarded reverse edges.
        if (originalEdge->isOneway ||
            oldReverseID < 0 ||
            oldReverseID >= e ||
            oldToNewEdgeIndex[oldReverseID] == -1) {

            if (!originalEdge->isOneway) {
                forcedOnewayCount++;
            }

            newEdge->isOneway = true;
            newEdge->reverseEdgeID = -1;
            newEdge->reverseEdge = NULL;
            }
        else {

            newEdge->isOneway = false;

            newEdge->reverseEdgeID =
                oldToNewEdgeIndex[oldReverseID];

            newEdge->reverseEdge = NULL;
        }
    }

    //Re-link
    if (LinkNodesAndEdgesByLinearID(newGraph) != 0) {

        printf("Failed to rebuild relationships in largest SCC\n");

        FreeGraph(newGraph);
        return NULL; //TODO: Cleanup
    }

    //A little logging
    printf("\nLargest strongly connected component extracted!\n");
    printf("Original nodes: %d\n", n);
    printf("Original edges: %d\n", e);
    printf("Retained nodes: %d\n", newGraph->nodeCount);
    printf("Retained edges: %d\n", newGraph->edgeCount);

    if (forcedOnewayCount > 0) {
        printf(
            "Edges classified as one-way due to missing "
            "reverse references: %d\n",
            forcedOnewayCount
        );
    }

    //TODO: Copy these free parts into the sections marked for cleanup in this function
    //Free memory only used within the function
    free(isVisited);
    free(inLargestSCC);
    free(finishOrder);
    free(stack);
    free(nextEdge);
    free(componentNodes);
    free(oldToNewNodeIndex);
    free(oldToNewEdgeIndex);

    //Return the biggest connected component as a graph pointer
    return newGraph;
}

void DrawGraph(const Graph* graph) {

    //Screen / display settings, these can be changed to alter the view
    const int screenWidth = 1200;
    const int screenHeight = 900;
    const double padding = 10.0;
    const Color nodeColor = BLUE;
    const Color edgeColor = BLACK;

    //Calculating the largest deviations
    double minX = graph->nodes[0].UTMx_m;
    double maxX = graph->nodes[0].UTMx_m;
    double minY = graph->nodes[0].UTMy_m;
    double maxY = graph->nodes[0].UTMy_m;
    for (int i = 0; i < graph->nodeCount; i++) {
        Node* node = &graph->nodes[i];
        if (node->UTMx_m < minX) minX = node->UTMx_m;
        if (node->UTMx_m > maxX) maxX = node->UTMx_m;
        if (node->UTMy_m < minY) minY = node->UTMy_m;
        if (node->UTMy_m > maxY) maxY = node->UTMy_m;
    }
    //Finding the centers and max dimensions to determine
    //which direction to scale after and the offsets required in UTM coordinates
    double centerX = (minX + maxX) / 2;
    double centerY = (minY + maxY) / 2;
    double graphWidth = maxX - minX;
    double graphHeight = maxY - minY;

    //Translating the UTM coordinates to scalars compared to the screen size
    double availableWidth = screenWidth - 2.0 * padding;
    double availableHeight = screenHeight - 2.0 * padding;
    double scaleX = availableWidth / graphWidth;
    double scaleY = availableHeight / graphHeight;
    //The smallest of the two scales is used to make sure everything is within the screen
    //Only one scaling is used because otherwise
    //it would be stretched out / warped in either width or height
    double scale = fmin(scaleX, scaleY);
    InitWindow(screenWidth, screenHeight, "Graph - Nodes and Edges (Directionality Lacking)");
    SetTargetFPS(30);

    while (!WindowShouldClose()) {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        //Drawing all the nodes
        for (int i = 0; i < graph->nodeCount; i++) {
            Node* currentNode = &graph->nodes[i];
            const double fromX = (currentNode->UTMx_m - centerX)*scale + (float)screenWidth/2;
            const double fromY = -(currentNode->UTMy_m - centerY)*scale + (float)screenHeight/2;
            DrawCircle((int)fromX, (int)fromY, 2, nodeColor);

            if (currentNode->amountOfOutgoingEdges == 0) continue;

            for (int j = 0; j < currentNode->amountOfOutgoingEdges; j++) {

                Node* toNode = currentNode->outgoingEdges[j]->toNode;
                const double toX = (toNode->UTMx_m - centerX)*scale + (float)screenWidth/2;
                const double toY = -(toNode->UTMy_m - centerY)*scale + (float)screenHeight/2;

                //DrawLine(int startPosX, int startPosY, int endPosX, int endPosY, Color color)
                DrawLine((int)fromX, (int)fromY, (int)toX, (int)toY, edgeColor);
            }

        }
        EndDrawing();
    }
}


