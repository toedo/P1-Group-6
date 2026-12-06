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
    Vector2 point0 = (Vector2){57.0225985592961, 9.956098867146762};
    Vector2 point1 = (Vector2){57.02168357591078, 10.00721121717937};
    Vector2 point2 = (Vector2){57.00395132741809, 10.006370726330475};
    Vector2 point3 = (Vector2){56.99945972286572, 9.952841965093862};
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


    printf("Using our Dijkstra algorithm\n");

}
