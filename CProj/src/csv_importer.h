#ifndef CSV_IMPORTER_H
#define CSV_IMPORTER_H
#include "graph.h"


void LoadNodesFromCSVToGraph(FILE* nodesCSV, Graph* graph);
void LoadEdgesFromCSVToGraph(FILE* edgesCSV, Graph* graph);
int LinkNodesAndEdgesByCSVID(Graph* graph);
int AppendOutgoingEdgeToNode(Edge* edge, Node* node);
int AppendIncomingEdgeToNode(Edge* edge, Node* node);
void OpenCSVsFromPath(FILE** nodesCSV, const char *nodesCSVPath, FILE** edgeCSV, const char *edgeCSVPath);
int FreeGraph(Graph* graph);

#endif // CSV_IMPORTER_H
