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
    Vector2 point0 = (Vector2){9.956098867146762,57.0225985592961};
    Vector2 point1 = (Vector2){10.00721121717937,57.02168357591078};
    Vector2 point2 = (Vector2){10.006370726330475,57.00395132741809};
    Vector2 point3 = (Vector2){9.952841965093862,56.99945972286572};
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

    //TODO: Here would be a really cool place to use raylib
    //
    //Calculating the geographic midpoint for all the nodes and using this as a reference to draw all the nodes from
    double UTMx_mMean = 0;
    double UTMy_mMean = 0;
    for (int i = 0; i < cassiopeiaGraph->nodeCount; i++) {
        UTMx_mMean += cassiopeiaGraph->nodes[i].UTMx_m;
        UTMy_mMean += cassiopeiaGraph->nodes[i].UTMy_m;
    }
    UTMx_mMean /= cassiopeiaGraph->nodeCount;
    UTMy_mMean /= cassiopeiaGraph->nodeCount;

    //Calculating the largest deviations
    double minX = cassiopeiaGraph->nodes[0].UTMx_m;
    double maxX = cassiopeiaGraph->nodes[0].UTMx_m;
    double minY = cassiopeiaGraph->nodes[0].UTMy_m;
    double maxY = cassiopeiaGraph->nodes[0].UTMy_m;
    for (int i = 0; i < cassiopeiaGraph->nodeCount; i++) {
        Node* node = &cassiopeiaGraph->nodes[i];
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

    //Screen / display settings, these can be changed to alter the view
    const int screenWidth = 900;
    const int screenHeight = 900;
    const double padding = 10.0;
    const Color nodeColor = BLUE;

    //Translating the UTM coordinates to scalings compared to the screen size
    double availableWidth = screenWidth - 2.0 * padding;
    double availableHeight = screenHeight - 2.0 * padding;
    double scaleX = availableWidth / graphWidth;
    double scaleY = availableHeight / graphHeight;
    //The smallest of the two scales is used to make sure everything is within the screen
    //Only one scaling is used because otherwise
    //it would be stretched out / warped in either width or height
    double scale = fmin(scaleX, scaleY);
    InitWindow(screenWidth, screenHeight, "Cassiopeia + East - W");
    SetTargetFPS(30);

    while (!WindowShouldClose()) {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        //Drawing all the nodes
        for (int i = 0; i < cassiopeiaGraph->nodeCount; i++) {
            Node* node = &cassiopeiaGraph->nodes[i];
            double screenX = (node->UTMx_m - centerX)*scale + screenWidth/2;
            double screenY = -(node->UTMy_m - centerY)*scale + screenHeight/2;
            DrawCircle(screenX, screenY, 2, nodeColor);
        }

        //Drawing all the edges
        for (int i = 0; i < cassiopeiaGraph->nodeCount; i++) {
            Node* fromNode = &cassiopeiaGraph->nodes[i];
            if (fromNode->amountOfOutgoingEdges == 0) continue;

            double fromX = (fromNode->UTMx_m - centerX)*scale + screenWidth/2;
            double fromY = -(fromNode->UTMy_m - centerY)*scale + screenHeight/2;

            for (int j = 0; j < fromNode->amountOfOutgoingEdges; j++) {
                Node* toNode = fromNode->outgoingEdges[j]->toNode;
                double toX = (toNode->UTMx_m - centerX)*scale + screenWidth/2;
                double toY = -(toNode->UTMy_m - centerY)*scale + screenHeight/2;
                //DrawLine(int startPosX, int startPosY, int endPosX, int endPosY, Color color)
                DrawLine(fromX, fromY, toX, toY, BLACK);
            }
        }
        EndDrawing();
    }
    free(cassiopeiaGraph);
    free(path);
    return 0;
}
