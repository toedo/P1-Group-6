#ifndef CSV_IMPORTER_H
#define CSV_IMPORTER_H
#include "graph.h"


void LoadNodesFromCSVToGraph(FILE* nodesCSV, Graph* graph);
void LoadEdgesFromCSVToGraph(FILE* edgesCSV, Graph* graph);
void OpenCSVsFromPath(FILE** nodesCSV, const char *nodesCSVPath, FILE** edgeCSV, const char *edgeCSVPath);

#endif // CSV_IMPORTER_H
