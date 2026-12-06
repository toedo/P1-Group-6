
#include "pathAlgorithms.h"
#include <stdio.h>
#include <stdlib.h>

// Creates a small graph for testing Dijkstra
Graph* CreateTestGraph(void)
{
    Graph* graph = calloc(1, sizeof(Graph));

    if (graph == NULL) {
        return NULL;
    }

    graph->nodeCount = 4;
    graph->edgeCount = 5;

    // Allocate nodes and edges
    graph->nodes = calloc(graph->nodeCount, sizeof(Node));
    graph->edges = calloc(graph->edgeCount, sizeof(Edge));

    if (graph->nodes == NULL || graph->edges == NULL) {
        FreeGraph(graph);
        return NULL;
    }

    // Initialize node IDs
    for (int i = 0; i < graph->nodeCount; i++) {
        graph->nodes[i].nodeID = i;
    }

    // Edge 0: Node 0 -> Node 1, distance 4
    graph->edges[0].edgeID = 0;
    graph->edges[0].fromNodeID = 0;
    graph->edges[0].toNodeID = 1;
    graph->edges[0].lengthM = 4;

    // Edge 1: Node 1 -> Node 3, distance 2
    graph->edges[1].edgeID = 1;
    graph->edges[1].fromNodeID = 1;
    graph->edges[1].toNodeID = 3;
    graph->edges[1].lengthM = 2;

    // Edge 2: Node 0 -> Node 2, distance 1
    graph->edges[2].edgeID = 2;
    graph->edges[2].fromNodeID = 0;
    graph->edges[2].toNodeID = 2;
    graph->edges[2].lengthM = 1;

    // Edge 3: Node 2 -> Node 1, distance 2
    graph->edges[3].edgeID = 3;
    graph->edges[3].fromNodeID = 2;
    graph->edges[3].toNodeID = 1;
    graph->edges[3].lengthM = 2;

    // Edge 4: Node 2 -> Node 3, distance 5
    graph->edges[4].edgeID = 4;
    graph->edges[4].fromNodeID = 2;
    graph->edges[4].toNodeID = 3;
    graph->edges[4].lengthM = 5;

    // All edges are one-way in this test
    for (int i = 0; i < graph->edgeCount; i++) {
        graph->edges[i].isOneway = true;
        graph->edges[i].reverseEdgeID = -1;
    }

    // Connect edges and nodes
    if (LinkNodesAndEdgesByLinearID(graph) != 0) {
        printf("Failed to link nodes and edges!\n");
        FreeGraph(graph);
        return NULL;
    }

    return graph;
}


int main(void)
{
    printf("Starting Dijkstra test...\n\n");

    // Create test graph
    Graph* graph = CreateTestGraph();

    if (graph == NULL) {
        printf("Failed to create test graph!\n");
        return 1;
    }

    // Select start and end nodes
    Node* startNode = &graph->nodes[0];
    Node* endNode = &graph->nodes[3];

    // Run Dijkstra
    Path* path = Dijkstras(startNode, endNode, graph);

    if (path == NULL) {
        printf("Dijkstra failed to find a path!\n");
        FreeGraph(graph);
        return 1;
    }

    // Print the resulting path
    printf("Path found:\n");

    for (int i = 0; i < path->nodesTraversed; i++) {
        printf("%d", path->nodes[i]->nodeID);

        if (i < path->nodesTraversed - 1) {
            printf(" -> ");
        }
    }

    // Calculate total distance
    double totalDistance = 0;

    for (int i = 0; i < path->edgesTraversed; i++) {
        totalDistance += path->edges[i]->lengthM;
    }

    printf("\nTotal distance: %.2f meters\n", totalDistance);

    // Check whether the result is correct
    int expectedPath[] = {0, 2, 1, 3};
    int expectedNodeCount = 4;

    int correct = (path->nodesTraversed == expectedNodeCount);

    if (correct) {
        for (int i = 0; i < expectedNodeCount; i++) {
            if (path->nodes[i]->nodeID != expectedPath[i]) {
                correct = 0;
                break;
            }
        }
    }

    if (correct && totalDistance == 5.0) { // The expected total distance is 5.0 meters (0 -> 2 -> 1 -> 3)
        printf("\nSUCCESS: Dijkstra found the expected shortest path!\n");
    } else {
        printf("\nFAILED: Dijkstra did not return the expected result.\n");
    }

    // Free the path (it is not stored in graph->paths)
    free(path->edges);
    free(path->nodes);
    free(path);

    // Free the graph
    FreeGraph(graph);

    return correct && totalDistance == 5.0 ? 0 : 1; // Return 0 for success, 1 for failure
}
