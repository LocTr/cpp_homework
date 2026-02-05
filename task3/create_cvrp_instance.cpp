#include <iostream>
#include <vector>
#include <tuple>
#include <algorithm>
#include <limits>
#include <map>
#include <string>
#include <set>
#include "pugixml.hpp" 

using namespace std;

const double INF = numeric_limits<double>::infinity();

// cleaned id: 170425
vector<int> node_1 = {6, 7, 8, 9};
vector<int> node_2 = {39, 40, 41, 42};
// exclude the node 0 as it is the depot
vector<int> node_3 = {1, 2, 3, 4, 5};
vector<int> node_4 = {22, 23, 24, 25, 26};
vector<int> node_5 = {27, 28, 29, 30, 31, 32};

struct Node {
    int id;
    int x, y;
    double weight;
};

struct Arc {
    int from, to;
    double length;
};

struct CVRPInstance {
    int depotId;
    vector<Node> customers;
    vector<Arc> arcs;
    int numVehicles;
    double vehicleCapacity;
};

// Parse weighted_graph.xml
void parseWeightedGraph(const string &filename, map<int, Node> &nodes, vector<Arc> &arcs) {
    pugi::xml_document doc;
    if (!doc.load_file(filename.c_str())) {
        cerr << "Failed to load XML file: " << filename << endl;
        exit(1);
    }

    pugi::xml_node graph = doc.child("graph");
    
    // Parse nodes
    pugi::xml_node nodesElement = graph.child("nodes");
    for (pugi::xml_node nodeElement : nodesElement.children("node")) {
        Node node;
        node.id = nodeElement.attribute("id").as_int();
        node.x = nodeElement.attribute("x").as_int();
        node.y = nodeElement.attribute("y").as_int();
        node.weight = nodeElement.attribute("weight").as_double();
        nodes[node.id] = node;
    }

    // Parse arcs
    pugi::xml_node arcsElement = graph.child("arcs");
    for (pugi::xml_node arcElement : arcsElement.children("arc")) {
        Arc arc;
        arc.from = arcElement.attribute("frm").as_int();
        arc.to = arcElement.attribute("to").as_int();
        arc.length = arcElement.attribute("length").as_double();
        arcs.push_back(arc);
    }
}

// Create CVRP instance with specific customers
CVRPInstance createCVRPInstance(const map<int, Node> &allNodes, const vector<Arc> &allArcs,
                                 const vector<int> &customerIds, int numVehicles, double capacity) {
    CVRPInstance instance;
    instance.depotId = 0;
    instance.numVehicles = numVehicles;
    instance.vehicleCapacity = capacity;

    // Create set of relevant nodes (depot + customers)
    set<int> relevantNodes;
    relevantNodes.insert(0); // depot
    for (int id : customerIds) {
        relevantNodes.insert(id);
        if (allNodes.find(id) != allNodes.end()) {
            instance.customers.push_back(allNodes.at(id));
        }
    }

    // Filter arcs that connect relevant nodes
    for (const Arc &arc : allArcs) {
        if (relevantNodes.count(arc.from) && relevantNodes.count(arc.to)) {
            instance.arcs.push_back(arc);
        }
    }

    return instance;
}

// Export CVRP instance to XML
void exportCVRPtoXML(const CVRPInstance &instance, const map<int, Node> &allNodes,
                     const string &filename) {
    pugi::xml_document doc;

    pugi::xml_node root = doc.append_child("cvrp_instance");
    
    // Depot information
    pugi::xml_node depot = root.append_child("depot");
    if (allNodes.find(instance.depotId) != allNodes.end()) {
        const Node &depotNode = allNodes.at(instance.depotId);
        depot.append_attribute("id") = depotNode.id;
        depot.append_attribute("x") = depotNode.x;
        depot.append_attribute("y") = depotNode.y;
    }

    // Fleet information
    pugi::xml_node fleet = root.append_child("fleet");
    fleet.append_attribute("num_vehicles") = instance.numVehicles;
    fleet.append_attribute("capacity") = instance.vehicleCapacity;

    // Customers
    pugi::xml_node customers = root.append_child("customers");
    for (const Node &customer : instance.customers) {
        pugi::xml_node customerNode = customers.append_child("customer");
        customerNode.append_attribute("id") = customer.id;
        customerNode.append_attribute("x") = customer.x;
        customerNode.append_attribute("y") = customer.y;
        customerNode.append_attribute("demand") = customer.weight;
    }

    // Network (arcs)
    pugi::xml_node network = root.append_child("network");
    for (const Arc &arc : instance.arcs) {
        pugi::xml_node arcNode = network.append_child("arc");
        arcNode.append_attribute("from") = arc.from;
        arcNode.append_attribute("to") = arc.to;
        arcNode.append_attribute("distance") = arc.length;
    }

    if (!doc.save_file(filename.c_str())) {
        cerr << "Failed to save XML file: " << filename << endl;
    } else {
        cout << "Successfully created: " << filename << endl;
    }
}

int main() {
    map<int, Node> allNodes;
    vector<Arc> allArcs;

    // Parse the weighted graph
    parseWeightedGraph("weighted_graph.xml", allNodes, allArcs);

    // Fleet configuration
    int numVehicles = 5;
    double vehicleCapacity = 15.0;

    // Create CVRP instances
    vector<pair<string, vector<int>>> instances = {
        {"CVRP1.xml", node_1},
        {"CVRP2.xml", {}},
        {"CVRP3.xml", {}},
        {"CVRP4.xml", {}},
        {"CVRP5.xml", {}}
    };

    // Build cumulative customer lists
    instances[1].second = node_1;
    instances[1].second.insert(instances[1].second.end(), node_2.begin(), node_2.end());

    instances[2].second = instances[1].second;
    instances[2].second.insert(instances[2].second.end(), node_3.begin(), node_3.end());

    instances[3].second = instances[2].second;
    instances[3].second.insert(instances[3].second.end(), node_4.begin(), node_4.end());

    instances[4].second = instances[3].second;
    instances[4].second.insert(instances[4].second.end(), node_5.begin(), node_5.end());

    // Generate each CVRP instance
    for (const auto &inst : instances) {
        CVRPInstance cvrp = createCVRPInstance(allNodes, allArcs, inst.second, 
                                                numVehicles, vehicleCapacity);
        exportCVRPtoXML(cvrp, allNodes, inst.first);
    }

    cout << "\nAll CVRP instances created successfully!" << endl;
    cout << "Fleet: " << numVehicles << " vehicles, Capacity: " << vehicleCapacity << " each" << endl;

    return 0;
}
