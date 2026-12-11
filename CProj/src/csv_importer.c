#include "csv_importer.h"
#define MAX_STR_BUFFER 256
#define MAX_GEOMETRY_BUFFER 8192 //This can be much longer than the others


/**
 * Should only be run once at the start of the program.
 * Loads in the edges into the graph's array from the csv file.
 * @param nodesCSV .csv file containing nodes
 * @param graph the graph where the edges are saved
 */
void LoadNodesFromCSVToGraph(FILE* nodesCSV, Graph* graph) {
    //Skip the first line
    char c = '-';
    while (c != '\n') {
        printf("%c", c);
        c = fgetc(nodesCSV); // NOLINT(*-narrowing-conversions)
    }
    printf("\n");

    Node* node = calloc(1, sizeof(Node));
    if (node == NULL) {
        printf("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    int i = 0;
    //node_id,lon,lat,x_m,y_m,osm_node_id
    while (6 == fscanf(nodesCSV, "%d,%f,%f,%lf,%lf,%d", &node->nodeID, &node->coords.x, &node->coords.y, &node->UTMx_m, &node->UTMy_m, &node->OSMNodeID)) {
        if (i<graph->nodeCount) {
            //while not exceeding the size of Node* nodes, overwrite
            memcpy(&graph->nodes[i],node,sizeof(Node));
        } else {
            //if there are more nodes than the size of Node* nodes, realloc Node* nodes
            //realloc
            graph->nodeCount++;
            Node* temp = realloc(graph->nodes, sizeof(Node)*graph->nodeCount);
            //exit cleanly in case of memory allocation failure
            if (temp == NULL) {
                printf("Memory allocation failed");
                exit(EXIT_FAILURE);
            }
            graph->nodes = temp;
            //write node to newly allocated memory
            memcpy(&graph->nodes[graph->nodeCount-1],node,sizeof(Node));
        }
        i++;
    }
    free(node);
}


/**
 * Should only be run once at the start of the program.
 * Loads in the edges into the graph's array from the csv file.
 * @param edgesCSV .csv file containing edges
 * @param graph the graph where the edges are saved
 */
void LoadEdgesFromCSVToGraph(FILE* edgesCSV, Graph* graph) {
    //skip the first line
    char c = '-';
    while (c != '\n') {
        printf("%c", c);
        c = fgetc(edgesCSV); // NOLINT(*-narrowing-conversions)
    }
    printf("\n");
    //edge struct for holding and formatting data while its being imported
    Edge* edge = calloc(1, sizeof(Edge));
    if (edge == NULL) {
        printf("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    //Buffers for string values
    char roadNameBuffer[MAX_STR_BUFFER];
    char roadTypeBuffer[MAX_STR_BUFFER];
    char isOnewayBuffer[6];
    char LSGBuffer[MAX_GEOMETRY_BUFFER];
    char OSMEdgeIDBuffer[MAX_STR_BUFFER];

    int i = 0;
    //The number before the scan-sets, except for the isOnewayBuffer in the file-scan-formatted
    //should be the size of MAX_STR_BUFFER - 1
    //edge_id,u,v,length_m,speed_kmh,travel_time_s,priority,route,name,road_type,oneway,reverse_edge_id,geometry,osm_edge_id
    while (1) {

        const long position = ftell(edgesCSV);

        // Read the first 8 fields, ending immediately after routeNumber
        //This is done because many roads, such as highway off-ramps have no name
        //And this was interfering with the old reader
        int fieldsRead = fscanf(edgesCSV,
            "%d,%d,%d,%lf,%d,%lf,%d,%d,",
            &edge->edgeID,
            &edge->fromNodeID,
            &edge->toNodeID,
            &edge->lengthM,
            &edge->speedKMH,
            &edge->travelTimeS,
            &edge->serviceClassPriority,
            &edge->routeNumber
        );

        if (fieldsRead == EOF) {
            break;
        }

        if (fieldsRead != 8) {
            printf("Failed to parse initial edge fields (The 8 numbers in a row)\n");
            printf("Edge csv position: %ld\n", position);
            exit(EXIT_FAILURE);
        }

        /*
         * Road name
         */

        int ch = fgetc(edgesCSV);
        if (ch == EOF) {
            printf("Unexpected end of edge CSV\n");
            exit(EXIT_FAILURE);
        }
        if (ch == ',') {
            // Empty road name.
            roadNameBuffer[0] = '\0';
        } else {
            //It wasn't a comma, so we have to unget a character to prevent the first letter of the road name
            //from getting "eaten" by the file-get-character
            ungetc(ch, edgesCSV);

            //Now we simply try to read the road name by itself, because this was the thing causing issues before
            //Hopefully there aren't issues with the other string bits
            //We are basically just splitting the old, big, file-scan-formatted into smaller pieces that are used differently
            //depending on if there is a road name or not
            if (fscanf(edgesCSV, "%255[^,]", roadNameBuffer) != 1) {
                printf("Failed to parse road name\n");
                printf("Edge csv position: %ld\n", position);
                exit(EXIT_FAILURE);
            }
            //Consume the comma after the road name
            //TODO: Maybe this can be done in the above code block where the road name is scanned in
            if (fgetc(edgesCSV) != ',') {
                printf("Expected comma after road name\n");
                exit(EXIT_FAILURE);
            }

        }

        //remaining values
        int remainingFields = fscanf(edgesCSV,
            "%255[^,],%5[^,],%d,\"%8191[^\"]\",%255[^\r\n]",
            roadTypeBuffer,
            isOnewayBuffer,
            &edge->reverseEdgeID,
            LSGBuffer,
            OSMEdgeIDBuffer
        );
        /*
        if (remainingFields != 5) {
            printf("Failed to parse remaining edge fields: %d\n",
                remainingFields);
            printf("Edge CSV position: %ld\n", ftell(edgesCSV));
            exit(EXIT_FAILURE);
        }
        */
        if (remainingFields != 5) {
            int nextChar = fgetc(edgesCSV);

            printf("Failed to parse remaining edge fields: %d\n",
                remainingFields);

            printf("Edge CSV position: %ld\n", ftell(edgesCSV));

            if (nextChar == EOF) {
                printf("Next character: EOF\n");
            }
            else if (nextChar == '\n') {
                printf("Next character: NEWLINE\n");
            }
            else if (nextChar == '\r') {
                printf("Next character: CARRIAGE RETURN\n");
            }
            else {
                printf("Next character: '%c' (ASCII %d)\n",
                    nextChar, nextChar);
            }

            exit(EXIT_FAILURE);
        }

        //Fill out edge data
        //NumOfElements is strlen + 1 to account for string terminator.
        edge->roadName = calloc(strlen(roadNameBuffer)+1, sizeof(char));
        if (edge->roadName == NULL) {
            printf("Memory allocation failed");
            exit(EXIT_FAILURE);
        }
        strcpy(edge->roadName, roadNameBuffer);
        edge->roadType = calloc(strlen(roadTypeBuffer)+1, sizeof(char));
        if (edge->roadType == NULL) {
            printf("Memory allocation failed");
            exit(EXIT_FAILURE);
        }
        strcpy(edge->roadType, roadTypeBuffer);
        /*TODO: At the current moment in time, some of our data is bad, where reverseEdgeID = -1, but isOneWay is false
         *TODO: In the future we could duplicate and flip the edges, but for now it would take too long
         */
        if (strcmp(isOnewayBuffer, "True") == 0 || edge->reverseEdgeID == -1) {
            edge->isOneway = true;
        } else {
            edge->isOneway = false;
        }
        edge->linestringGeometry = calloc(strlen(LSGBuffer)+1, sizeof(char));
        if (edge->linestringGeometry == NULL) {
            printf("Memory allocation failed");
            exit(EXIT_FAILURE);
        }
        strcpy(edge->linestringGeometry, LSGBuffer);
        edge->OSMEdgeID = calloc(strlen(OSMEdgeIDBuffer)+1, sizeof(char));
        if (edge->OSMEdgeID == NULL) {
            printf("Memory allocation failed");
            exit(EXIT_FAILURE);
        }
        strcpy(edge->OSMEdgeID, OSMEdgeIDBuffer);

        if (i<graph->edgeCount) {
            //While not exceeding the size of Edge* edges, overwrite
            memcpy(&graph->edges[i],edge,sizeof(Edge));
        } else {
            //Else, realloc Edge* edges
            graph->edgeCount++;
            Edge* temp = realloc(graph->edges, sizeof(Edge)*graph->edgeCount);
            if (temp == NULL) {
                printf("Memory allocation failed");
                exit(EXIT_FAILURE);
            }
            graph->edges = temp;
            memcpy(&graph->edges[graph->edgeCount-1],edge,sizeof(Edge));
        }

        i++;
    }
    free(edge);
}


/**
 * Used to open to CSV files for nodes and edges respectively
 * @param nodesCSV Used as a return variable for the nodes
 * @param nodesCSVPath Absolute or local path from working directory to node csv file
 * @param edgeCSV Used as a return variable for the edges
 * @param edgeCSVPath Absolute or local path from working directory to edges csv file
 */
void OpenCSVsFromPath(FILE** nodesCSV, const char *nodesCSVPath, FILE** edgeCSV, const char *edgeCSVPath) {
    *nodesCSV = fopen(nodesCSVPath,"r");
    if (nodesCSV == NULL) {
        printf("Error opening csv file\n");
        exit(EXIT_FAILURE);
    }
    //File path should be passed in as an argument when running the program
    *edgeCSV = fopen(edgeCSVPath,"r");
    if (edgeCSV == NULL) {
        printf("Error opening csv file\n");
        exit(EXIT_FAILURE);
    }
}


