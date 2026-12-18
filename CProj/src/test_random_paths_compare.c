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

    Graph* aalLSCC = ExtractLargestStronglyConnectedComponent(aalborgGraph);
    if (aalLSCC == NULL) {
        printf("Error allocating uniLSCC\n");
        exit(EXIT_FAILURE);
    }
    FreeGraph(aalborgGraph);

    //Selecting random start nodes and random endnodes
    const int randomStartNodeCount = 10;
    const int randomEndNodeCount = 10;
    if (randomStartNodeCount < 1 && randomEndNodeCount < 1) {
        printf("Number of randomly selected test end nodes and start nodes must be at least 1 each\n");
        exit(EXIT_FAILURE);
    }

    const unsigned int min = 0;
    const unsigned int max = aalLSCC->nodeCount - 1;
    if (min >= max) {
        printf("Min rand value must be lower than max rand value!\n");
        exit(EXIT_FAILURE);
    }

    Node* startNodes = calloc(randomStartNodeCount, sizeof(Node));
    Node* endNodes = calloc(randomEndNodeCount, sizeof(Node));
    if (startNodes == NULL || endNodes == NULL) {
        printf("Error allocating nodes\n");
        exit(EXIT_FAILURE);
    }

    srand(time(NULL));

    int range = max-min+1;

    for (int i = 0; i < randomStartNodeCount; i++) {
        int randomNum = rand();
        randomNum %= range;
        randomNum += min;
        startNodes[i] = aalLSCC->nodes[randomNum];
    }

    for (int i = 0; i < randomEndNodeCount; i++) {
        int randomNum = rand();
        randomNum %= range;
        randomNum += min;
        endNodes[i] = aalLSCC->nodes[randomNum];
    }
    //
    // A* randoms
    //
    //Starting time measurement
    gettimeofday(&start, NULL);
    for (int i = 0; i < randomStartNodeCount; i++) {
        Node* randStart = &startNodes[i];
        for (int j = 0; j < randomEndNodeCount; j++) {
            Node* randEnd = &endNodes[j];
            Path* temp = Dijkstra(randStart, randEnd, aalLSCC);
            double length = CalculatePathLength(temp);
            printf("Random path length: %lf", length);
            free(temp);
        }
        printf("\n");
    }
    gettimeofday(&stop, NULL);
    printf("Took %lu microseconds for randoms with A*\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);

    //
    // Dijkstras randoms
    //
    //Starting time measurement
    gettimeofday(&start, NULL);
    for (int i = 0; i < randomStartNodeCount; i++) {
        Node* randStart = &startNodes[i];
        for (int j = 0; j < randomEndNodeCount; j++) {
            Node* randEnd = &endNodes[j];
            Path* temp = Dijkstra(randStart, randEnd, aalLSCC);
            double length = CalculatePathLength(temp);
            printf("Random path length: %lf |", length);
            free(temp);
        }
        printf("\n");
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);
    printf("Took %lu microseconds for randoms with Dijkstra\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);



    free(startNodes);
    free(endNodes);
    FreeGraph(aalLSCC);
    return 0;
}