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

    Node* startNode = &aalLSCC->nodes[0];
    Node* endNode = &aalLSCC->nodes[aalLSCC->nodeCount-1];
    const int testCount = 1000;

    //Starting time measurement
    gettimeofday(&start, NULL);
    for (int i = 0; i < testCount; i++) {
        Path* temp = Dijkstra(startNode, endNode, aalLSCC);
        free(temp);
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);
    printf("Took %lu microseconds with Dijkstras\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);


    //Starting time measurement
    gettimeofday(&start, NULL);
    for (int i = 0; i < testCount; i++) {
        Path* temp = AStar(startNode, endNode, aalLSCC);
        free(temp);
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);
    printf("Took %lu microseconds with A*\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);

    Path* di = Dijkstra(startNode, endNode, aalLSCC);
    Path* as = AStar(startNode, endNode, aalLSCC);

    double dl = CalculatePathLength(di);
    double al = CalculatePathLength(as);

    printf("For %d tests of each, from the same start- and end node:\nLength of dijkstra: %lf\nLength of AStar: %lf\n", testCount, dl, al);

    printf("Now doing %d tests but with random start node and random end node\n", testCount);
    //Setting up randomness
    const unsigned int min = 0;
    const unsigned int max = aalLSCC->nodeCount - 1;
    if (min >= max) {
        printf("Min rand value must be lower than max rand value!\n");
        exit(EXIT_FAILURE);
    }
    srand(time(NULL));
    int range = max-min+1;
    //Random start node
    int randomNum = rand();
    randomNum %= range;
    randomNum += min;
    startNode = &aalLSCC->nodes[randomNum];
    //Random end node
    randomNum = rand();
    randomNum %= range;
    randomNum += min;
    endNode = &aalLSCC->nodes[randomNum];
    //
    //Doing the tests for both A* and Dijkstras with random end nodes
    //

    //Starting time measurement
    gettimeofday(&start, NULL);
    for (int i = 0; i < testCount; i++) {
        Path* temp = Dijkstra(startNode, endNode, aalLSCC);
        free(temp);
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);
    printf("Took %lu microseconds with random Dijkstras\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);


    //Starting time measurement
    gettimeofday(&start, NULL);
    for (int i = 0; i < testCount; i++) {
        Path* temp = AStar(startNode, endNode, aalLSCC);
        free(temp);
    }
    //Ending time measurement
    gettimeofday(&stop, NULL);
    printf("Took %lu microseconds with random A*\n", (stop.tv_sec - start.tv_sec) * 1000000 + stop.tv_usec - start.tv_usec);

    di = Dijkstra(startNode, endNode, aalLSCC);
    as = AStar(startNode, endNode, aalLSCC);
    dl = CalculatePathLength(di);
    al = CalculatePathLength(as);

    printf("For %d tests of each, from the same start- and end node:\nLength of dijkstra: %lf\nLength of AStar: %lf\n", testCount, dl, al);
    
    FreeGraph(aalLSCC);
    return 0;
}