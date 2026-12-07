#include <math.h>

#include "csv_importer.h"
#include "graph.h"
#include "pathAlgorithms.h"

int main (int argc, char *argv[]) {
    FILE* nodesCSV = NULL;
    FILE* edgesCSV = NULL;
    //open the nodes file, open the edges file
    if (argc != 1 && argc != 3) {
        printf("Usage: %s [<nodes csv path> <edges csv path>]\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    if (argc == 3) { OpenCSVsFromPath(&nodesCSV, argv[2], &edgesCSV, argv[2]); }
    //TODO: Make default path separator take executing OS path separator into account
    if (argc == 1) { OpenCSVsFromPath(&nodesCSV, "dataset\\nodes.csv",&edgesCSV,"dataset\\edges.csv"); }

    //When making the Graph, it should 0-initialized
    Graph* aalborgGraph = calloc(1, sizeof(Graph));
    if (aalborgGraph == NULL) {
        printf("Error allocating graph\n");
        exit(EXIT_FAILURE);
    }
    printf("Successfully allocated aalborg graph!\n");
    LoadNodesFromCSVToGraph(nodesCSV, aalborgGraph);
    LoadEdgesFromCSVToGraph(edgesCSV, aalborgGraph);
    printf("Successfully loaded the two CSV files into memory!\n");
    fclose(nodesCSV);
    fclose(edgesCSV);
    printf("Successfully closed the two csv files\n");
    int linkResult = LinkNodesAndEdgesByLinearID(aalborgGraph);
    printf("LinkNodesAndEdgesByLinearID(aalborgGraph) gave the following result: %d\n",linkResult);


    /*
     * This is the part where we trim
     * (This is the part where we trims it)
     */
    //57.01331999303618, 9.990505546854468
    Vector2 point0 = (Vector2){9.990505546854468,57.01331999303618};
    //57.01326105033794, 9.995350274775852
    Vector2 point1 = (Vector2){9.995350274775852,57.01326105033794};
    //57.0098274774626, 9.995584842609071
    Vector2 point2 = (Vector2){9.995584842609071,57.0098274774626};
    //57.01001905854705, 9.987420077678687
    Vector2 point3 = (Vector2){9.987420077678687,57.01001905854705};
    Vector2* shape = calloc(4, sizeof(Vector2));
    shape[0] = point0;
    shape[1] = point1;
    shape[2] = point2;
    shape[3] = point3;
    int pointCount = 4;
    Graph* cassiopeiaGraph = TrimGraphByPolygon(aalborgGraph,shape, pointCount);
    printf("Trimmed aalborg graph down to (hopefully) the area around Cassiopeia\n");
    printf("Here's some data about cassiopeiaGraph:\n");
    printf("Node count: %d, Edge Count: %d\n",cassiopeiaGraph->nodeCount, cassiopeiaGraph->edgeCount);
    FreeGraph(aalborgGraph);


    printf("Using our Dijkstra algorithm\n");
    Node* startNode = &cassiopeiaGraph->nodes[0];
    Node* endNode = &cassiopeiaGraph->nodes[cassiopeiaGraph->nodeCount-1];

    //This part here is basically the same as it is in test_dijkstra.c
    Path* path = Dijkstras(startNode, endNode, cassiopeiaGraph);
    if (path == NULL) {
        printf("No path found!\n");
        exit(EXIT_FAILURE);
    }

    PrintPathToConsole(path);
    double totalDistance = CalculatePathLength(path);
    printf("\nTotal distance: %.2f meters\n", totalDistance);

    DrawGraph(cassiopeiaGraph);
    free(cassiopeiaGraph);
    free(path);
    return 0;
}
