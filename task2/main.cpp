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
typedef tuple<int, int, double> arc;

struct Graph
{
    int V;  // Number of vertices
    vector<vector<double>> dist;  // Adjacency matrix for distances
    vector<int> existingNodes;  // List of nodes that actually exist
    vector<arc> originalEdges;  // Store original edges before Floyd-Warshall
    vector<arc> computedPaths;  // Store all shortest paths after Floyd-Warshall
    map<int, node> nodeCoordinates;  // Store x,y coordinates for each node
    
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
    
    // Add edge (or update edge weight)
    void addEdge(int u, int v, double w)
    {
        dist[u][v] = w;
        originalEdges.emplace_back(u, v, w);  // Save original edge
        // For undirected graph, also set:
        // dist[v][u] = w;
    }
    
    // Floyd-Warshall algorithm
    void floydWarshall();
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
        auto coords = g.nodeCoordinates.at(id);
        node.append_attribute("x") = coords.first;
        node.append_attribute("y") = coords.second;
    }

    // Create arcs element - use computed shortest paths (all-pairs shortest paths)
    pugi::xml_node arcs = graph.append_child("arcs");
    for (const auto &edge : g.computedPaths)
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

// Floyd-Warshall algorithm implementation
void Graph::floydWarshall()
{
    // Apply Floyd-Warshall algorithm
    for (int k = 0; k < V; k++)
    {
        for (int i = 0; i < V; i++)
        {
            for (int j = 0; j < V; j++)
            {
                // If vertex k is on the shortest path from i to j,
                // then update the value of dist[i][j]
                if (dist[i][k] != INF && dist[k][j] != INF && 
                    dist[i][k] + dist[k][j] < dist[i][j])
                {
                    dist[i][j] = dist[i][k] + dist[k][j];
                }
            }
        }
    }
    
    // Store all shortest paths (from all nodes to all nodes)
    computedPaths.clear();
    for (int i : existingNodes)
    {
        for (int j : existingNodes)
        {
            if (i != j && dist[i][j] != INF)
            {
                computedPaths.emplace_back(i, j, dist[i][j]);
            }
        }
    }

    // Print the shortest distance matrix only for existing nodes
    cout << "Shortest distances between every pair of vertices:" << endl;
    cout << "From\tTo\tDistance" << endl;
    cout << "------------------------" << endl;
    
    for (int i : existingNodes)
    {
        for (int j : existingNodes)
        {
            if (i != j)  // Skip same node pairs
            {
                cout << i << "\t" << j << "\t";
                if (dist[i][j] == INF)
                    cout << "INF (No path)" << endl;
                else
                    cout << dist[i][j] << endl;
            }
        }
    }
    
    cout << "\nDistance Matrix (existing nodes only):" << endl;
    cout << "\t";
    for (int j : existingNodes)
        cout << j << "\t";
    cout << endl;
    
    for (int i : existingNodes)
    {
        cout << i << "\t";
        for (int j : existingNodes)
        {
            if (dist[i][j] == INF)
                cout << "INF\t";
            else
                cout << dist[i][j] << "\t";
        }
        cout << endl;
    }
}

int main()
{
    
    string filename = "graph.xml"; 
    Graph g = parseGraphFromXML(filename);


    cout << "Running Floyd-Warshall Algorithm..." << endl << endl;
    g.floydWarshall();
    
    makeXMLfromGraph(g, "output_graph.xml");

    return 0;
}
