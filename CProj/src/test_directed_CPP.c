#include "csv_importer.h"
#include "graph.h"
#include "pathAlgorithms.h"
#include <sys/time.h>

int main(int argc, char *argv[]) {
    //Setting up for time measurement
    struct timeval stop, start;

    FILE* nodesCSV = NULL;
    FILE* edgesCSV = NULL;
    //open the nodes file, open the edges file
    OpenCSVsFromPath(&nodesCSV, "dataset\\nodes.csv",&edgesCSV,"dataset\\edges.csv");

    //When making the Graph, it should 0-initialized
    Graph* aalborgGraph = calloc(1, sizeof(Graph));
    if (aalborgGraph == NULL) {
        printf("Error allocating graph\n");
        exit(EXIT_FAILURE);
    }
    LoadNodesFromCSVToGraph(nodesCSV, aalborgGraph);
    LoadEdgesFromCSVToGraph(edgesCSV, aalborgGraph);
    fclose(nodesCSV);
    fclose(edgesCSV);
    int linkResult = LinkNodesAndEdgesByLinearID(aalborgGraph);
    printf("LinkNodesAndEdgesByLinearID(aalborgGraph) gave the following result: %d\n",linkResult);

    //University Area
    Vector2 point0 = (Vector2){9.956098867146762,57.0225985592961}; // NOLINT(*-narrowing-conversions)
    Vector2 point1 = (Vector2){10.00721121717937,57.02168357591078}; // NOLINT(*-narrowing-conversions)
    Vector2 point2 = (Vector2){10.006370726330475,57.00395132741809}; // NOLINT(*-narrowing-conversions)
    Vector2 point3 = (Vector2){9.952841965093862,56.99945972286572}; // NOLINT(*-narrowing-conversions)
    Vector2* shape = calloc(4, sizeof(Vector2));
    shape[0] = point0;
    shape[1] = point1;
    shape[2] = point2;
    shape[3] = point3;
    int pointCount = 4;
    Graph* uniGraph = TrimGraphByPolygon(aalborgGraph,shape, pointCount);
    if (uniGraph == NULL) {
        printf("Error allocating uniGraph\n");
        exit(EXIT_FAILURE);
    }
    FreeGraph(aalborgGraph);

    Graph* uniLSCC = ExtractLargestStronglyConnectedComponent(uniGraph);
    if (uniLSCC == NULL) {
        printf("Error allocating uniLSCC\n");
        exit(EXIT_FAILURE);
    }
    FreeGraph(uniGraph);
    double originalGraphLength = CalculateGraphLength(uniLSCC);

    //
    //A*
    //

    //Starting time measurement
    gettimeofday(&start, NULL);

    Graph* AStarEuler = MakeEulerian(uniLSCC, true);
    if (AStarEuler == NULL) {
        printf("Error allocating AStarEuler\n");
        exit(EXIT_FAILURE);
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);


    Path* AStarDCPPS = Hierholzer(AStarEuler);
    if (AStarDCPPS == NULL) {
        printf("Error allocating AStarDCPPS\n");
        exit(EXIT_FAILURE);
    }

    PrintPathToConsole(AStarDCPPS);
    double astarDeadheading = CalculateGraphLength(AStarEuler)-CalculateGraphLength(uniLSCC);
    printf("\nLength of all roads in connected graph: %lf\n", originalGraphLength);
    printf("Deadheading for A* DCPP in meters: %f\n", astarDeadheading);
    printf("Took %lu microseconds with A*\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);

    //
    //Dijkstra
    //

    //Starting time measurement
    gettimeofday(&start, NULL);

    //Uses dijkstra to make it eulerian
    Graph* eulerianUniLSCC = MakeEulerian(uniLSCC, false);
    if (eulerianUniLSCC == NULL) {
        printf("Error allocating eulerianUniLSCC\n");
        exit(EXIT_FAILURE);
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);

    Path* DCPPS = Hierholzer(eulerianUniLSCC);
    if (DCPPS == NULL) {
        printf("Error allocating DCPPS\n");
        exit(EXIT_FAILURE);
    }
    PrintPathToConsole(DCPPS);
    double deadheading = CalculateGraphLength(eulerianUniLSCC) - CalculateGraphLength(uniLSCC);

    printf("\nLength of all roads in connected graph: %lf\n", originalGraphLength);
    printf("Deadheading for dijkstra's DCPP in meters: %f\n", deadheading);
    printf("Took %lu microseconds with Dijkstras\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);

    FreeGraph(AStarEuler);
    FreeGraph(uniLSCC);
    FreeGraph(eulerianUniLSCC);
    return 0;
}
