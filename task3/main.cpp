#include <iostream>
#include <vector>
#include <tuple>
#include <algorithm>
#include <limits>
#include <map>
#include "pugixml.hpp" 

using namespace std;

const double INF = numeric_limits<double>::infinity();

typedef pair<int, int> node;
typedef tuple<int, int, double> weightedNode;
typedef tuple<int, int, double> arc;

struct Graph
{
    int V;  // Number of vertices
    vector<vector<double>> dist;  // Adjacency matrix for distances
    vector<int> existingNodes;  // List of nodes that actually exist
    vector<arc> originalEdges;  // Store original edges before Floyd-Warshall
    map<int, node> nodeCoordinates;  // Store x,y coordinates for each node
    map<int, weightedNode> weightedNotesCoordinates; // Store weighted notes coordinates (x, y, weight)
    
    // Constructor
    Graph(int V) : V(V) 
    {
        // Initialize distance matrix
        dist.resize(V, vector<double>(V, INF));
        
        // Distance from vertex to itself is 0
        for (int i = 0; i < V; i++)
            dist[i][i] = 0;
    }
    
    // Add node to existing nodes list
    void addNode(int id, int x = 0, int y = 0)
    {
        existingNodes.push_back(id);
        nodeCoordinates[id] = {x, y};
    }

    // Sort nodes by increasing ID and assign weights from sequence
    void sortWeightedNode() {
        vector<double> sequence = {0.25, 0.5, 0.75, 1.0, 0.75, 0.5, 0.25};
        
        // Create a copy of existing nodes and sort by ID
        vector<int> sortedNodes = existingNodes;
        sort(sortedNodes.begin(), sortedNodes.end());
        
        // Assign weights based on position in sorted list
        weightedNotesCoordinates.clear();
        for (size_t i = 0; i < sortedNodes.size(); i++) {
            int nodeId = sortedNodes[i];
            node coords = nodeCoordinates[nodeId];
            
            double weight;
            if (i == 0) {
                // First node is depot, assign INF
                weight = INF;
            } else {
                // Get weight from sequence for non-depot nodes, cycling if necessary
                weight = sequence[(i - 1) % sequence.size()];
            }
            
            // Store as (x, y, weight)
            weightedNotesCoordinates[nodeId] = make_tuple(coords.first, coords.second, weight);
        }
    }
    
    // Add edge (or update edge weight)
    void addEdge(int u, int v, double w)
    {
        dist[u][v] = w;
        originalEdges.emplace_back(u, v, w);  // Save original edge
        // For undirected graph, also set:
        // dist[v][u] = w;
    }
};



Graph parseGraphFromXML(const string &filename)
{
    vector<arc> edges;
    int V = 0;

    pugi::xml_document doc;
    if (!doc.load_file(filename.c_str()))
    {
        cerr << "Failed to load XML file: " << filename << endl;
        exit(1);
    }

    // Get the graph root element
    pugi::xml_node graph = doc.child("graph");
    
    pugi::xml_node vertices = graph.child("nodes");
    for (pugi::xml_node vertex : vertices.children("node"))
    {
        int id = vertex.attribute("id").as_int();
        V = max(V, id + 1);  // +1 because IDs are 0-indexed
    }

    pugi::xml_node arcs = graph.child("arcs");
    for (pugi::xml_node arc : arcs.children("arc"))
    {
        int orig = arc.attribute("frm").as_int();
        int dest = arc.attribute("to").as_int();
        double length = arc.attribute("length").as_double();
        edges.emplace_back(orig, dest, length);
    }

    // Create graph with V vertices
    Graph g(V);
    
    // Add existing nodes to the graph
    vertices = graph.child("nodes");
    for (pugi::xml_node vertex : vertices.children("node"))
    {
        int id = vertex.attribute("id").as_int();
        int x = vertex.attribute("x").as_int();
        int y = vertex.attribute("y").as_int();
        g.addNode(id, x, y);
    }
    
    // Sort the existing nodes list
    sort(g.existingNodes.begin(), g.existingNodes.end());
    
    // Add all edges to the graph
    for (const auto &edge : edges)
    {
        int u = get<0>(edge);
        int v = get<1>(edge);
        double w = get<2>(edge);
        g.addEdge(u, v, w);
    }

    return g;
}

void makeXMLfromGraph(const Graph &g, const string &filename)
{
    pugi::xml_document doc;

    // Create root node
    pugi::xml_node graph = doc.append_child("graph");

    // Create nodes element
    pugi::xml_node nodes = graph.append_child("nodes");
    for (int id : g.existingNodes)
    {
        pugi::xml_node node = nodes.append_child("node");
        node.append_attribute("id") = id;
        
        // Use weighted nodes if available, otherwise fall back to regular nodes
        if (g.weightedNotesCoordinates.find(id) != g.weightedNotesCoordinates.end()) {
            auto weightedCoords = g.weightedNotesCoordinates.at(id);
            node.append_attribute("x") = get<0>(weightedCoords);
            node.append_attribute("y") = get<1>(weightedCoords);
            node.append_attribute("weight") = get<2>(weightedCoords);
        } else {
            auto coords = g.nodeCoordinates.at(id);
            node.append_attribute("x") = coords.first;
            node.append_attribute("y") = coords.second;
        }
    }

    // Create arcs element - use computed shortest paths (all-pairs shortest paths)
    pugi::xml_node arcs = graph.append_child("arcs");
    for (const auto &edge : g.originalEdges)
    {
        pugi::xml_node arc = arcs.append_child("arc");
        arc.append_attribute("frm") = get<0>(edge);
        arc.append_attribute("to") = get<1>(edge);
        arc.append_attribute("length") = get<2>(edge);
    }

    // Save to file
    if (!doc.save_file(filename.c_str()))
    {
        cerr << "Failed to save XML file: " << filename << endl;
    }
}

int main()
{
    
    string filename = "input_graph.xml"; 
    Graph g = parseGraphFromXML(filename);

    // Sort and assign weights to nodes
    g.sortWeightedNode();
    
    makeXMLfromGraph(g, "weighted_graph.xml");

    return 0;
}
