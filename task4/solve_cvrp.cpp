#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <cmath>
#include <iomanip>
#include <scip/scip.h>
#include <scip/scipdefplugins.h>
#include "pugixml.hpp"

using namespace std;

const double MyBigM = 100000.0;
const double TIME_LIMIT = 7200.0; // 2 hours in seconds

struct Customer {
    int id;
    int x, y;
    double demand;
};

struct CVRPInstance {
    string filename;
    int depotId;
    int depotX, depotY;
    int numVehicles;
    double vehicleCapacity;
    vector<Customer> customers;
    map<pair<int, int>, double> distances; // (from, to) -> distance
    
    double getDistance(int from, int to) const {
        auto key = make_pair(from, to);
        if (distances.find(key) != distances.end()) {
            return distances.at(key);
        }
        return MyBigM; // No arc exists
    }
};

struct Route {
    int vehicleId;
    vector<int> nodes; // sequence of customer IDs
    double distance;
};

struct CVRPSolution {
    string instanceName;
    double totalDistance;
    double optimality_gap;
    int numVehiclesUsed;
    vector<Route> routes;
    double solvingTime;
    bool optimal;
};

// Helper function to convert int to string
string itos(int i) {
    return to_string(i);
}

// Read CVRP instance from XML
CVRPInstance readCVRPInstance(const string& filename) {
    CVRPInstance instance;
    instance.filename = filename;
    
    pugi::xml_document doc;
    if (!doc.load_file(filename.c_str())) {
        cerr << "Failed to load XML file: " << filename << endl;
        exit(1);
    }
    
    pugi::xml_node root = doc.child("cvrp_instance");
    
    // Read depot
    pugi::xml_node depot = root.child("depot");
    instance.depotId = depot.attribute("id").as_int();
    instance.depotX = depot.attribute("x").as_int();
    instance.depotY = depot.attribute("y").as_int();
    
    // Read fleet
    pugi::xml_node fleet = root.child("fleet");
    instance.numVehicles = fleet.attribute("num_vehicles").as_int();
    instance.vehicleCapacity = fleet.attribute("capacity").as_double();
    
    // Read customers
    pugi::xml_node customers = root.child("customers");
    for (pugi::xml_node customer : customers.children("customer")) {
        Customer c;
        c.id = customer.attribute("id").as_int();
        c.x = customer.attribute("x").as_int();
        c.y = customer.attribute("y").as_int();
        c.demand = customer.attribute("demand").as_double();
        instance.customers.push_back(c);
    }
    
    // Read network (arcs/distances)
    pugi::xml_node network = root.child("network");
    for (pugi::xml_node arc : network.children("arc")) {
        int from = arc.attribute("from").as_int();
        int to = arc.attribute("to").as_int();
        double distance = arc.attribute("distance").as_double();
        instance.distances[make_pair(from, to)] = distance;
    }
    
    cout << "Loaded instance: " << filename << endl;
    cout << "  Depot: " << instance.depotId << endl;
    cout << "  Customers: " << instance.customers.size() << endl;
    cout << "  Vehicles: " << instance.numVehicles << " (capacity: " << instance.vehicleCapacity << ")" << endl;
    cout << "  Arcs: " << instance.distances.size() << endl;
    
    return instance;
}

// Solve CVRP using SCIP
CVRPSolution solveCVRP(CVRPInstance& instance) {
    CVRPSolution solution;
    solution.instanceName = instance.filename;
    
    cout << "\n=== Solving CVRP: " << instance.filename << " ===" << endl;
    
    // Create all node IDs (depot + customers)
    vector<int> allNodes;
    allNodes.push_back(instance.depotId);
    for (const auto& c : instance.customers) {
        allNodes.push_back(c.id);
    }
    
    int n = allNodes.size();
    int K = instance.numVehicles;
    
    // Create SCIP environment
    SCIP* scip = nullptr;
    SCIPcreate(&scip);
    SCIPincludeDefaultPlugins(scip);
    SCIPcreateProbBasic(scip, ("CVRP_" + instance.filename).c_str());
    
    // Set time limit
    SCIPsetRealParam(scip, "limits/time", TIME_LIMIT);
    
    // Create routing variables X[i][j][k]
    map<tuple<int, int, int>, SCIP_VAR*> X;
    
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i != j) {
                int nodeI = allNodes[i];
                int nodeJ = allNodes[j];
                double cost = instance.getDistance(nodeI, nodeJ);
                
                for (int k = 0; k < K; k++) {
                    SCIP_VAR* var = nullptr;
                    string varName = "X_" + itos(nodeI) + "_" + itos(nodeJ) + "_" + itos(k);
                    
                    SCIPcreateVarBasic(scip, &var, varName.c_str(),
                                      0.0, 1.0, cost, SCIP_VARTYPE_BINARY);
                    SCIPaddVar(scip, var);
                    X[make_tuple(i, j, k)] = var;
                }
            }
        }
    }
    
    // Create position variables U[i][k] for subtour elimination
    map<pair<int, int>, SCIP_VAR*> U;
    for (int i = 1; i < n; i++) { // Skip depot
        for (int k = 0; k < K; k++) {
            SCIP_VAR* var = nullptr;
            string varName = "U_" + itos(allNodes[i]) + "_" + itos(k);
            
            SCIPcreateVarBasic(scip, &var, varName.c_str(),
                              1.0, (double)n, 0.0, SCIP_VARTYPE_CONTINUOUS);
            SCIPaddVar(scip, var);
            U[make_pair(i, k)] = var;
        }
    }
    
    // Constraint 1: Each customer must be visited exactly once
    for (int i = 1; i < n; i++) {
        SCIP_CONS* cons = nullptr;
        string consName = "VisitCustomer_" + itos(allNodes[i]);
        
        SCIPcreateConsBasicLinear(scip, &cons, consName.c_str(),
                                  0, nullptr, nullptr, 1.0, 1.0);
        
        for (int j = 0; j < n; j++) {
            if (i != j) {
                for (int k = 0; k < K; k++) {
                    auto key = make_tuple(i, j, k);
                    if (X.find(key) != X.end()) {
                        SCIPaddCoefLinear(scip, cons, X[key], 1.0);
                    }
                }
            }
        }
        
        SCIPaddCons(scip, cons);
        SCIPreleaseCons(scip, &cons);
    }
    
    // Constraint 2: Flow conservation for each vehicle
    for (int k = 0; k < K; k++) {
        for (int i = 0; i < n; i++) {
            SCIP_CONS* cons = nullptr;
            string consName = "FlowConserv_" + itos(allNodes[i]) + "_" + itos(k);
            
            SCIPcreateConsBasicLinear(scip, &cons, consName.c_str(),
                                      0, nullptr, nullptr, 0.0, 0.0);
            
            // Incoming arcs
            for (int j = 0; j < n; j++) {
                if (i != j) {
                    auto key = make_tuple(j, i, k);
                    if (X.find(key) != X.end()) {
                        SCIPaddCoefLinear(scip, cons, X[key], 1.0);
                    }
                }
            }
            
            // Outgoing arcs
            for (int j = 0; j < n; j++) {
                if (i != j) {
                    auto key = make_tuple(i, j, k);
                    if (X.find(key) != X.end()) {
                        SCIPaddCoefLinear(scip, cons, X[key], -1.0);
                    }
                }
            }
            
            SCIPaddCons(scip, cons);
            SCIPreleaseCons(scip, &cons);
        }
    }
    
    // Constraint 3: Vehicle capacity
    for (int k = 0; k < K; k++) {
        SCIP_CONS* cons = nullptr;
        string consName = "Capacity_" + itos(k);
        
        SCIPcreateConsBasicLinear(scip, &cons, consName.c_str(),
                                  0, nullptr, nullptr, 0.0, instance.vehicleCapacity);
        
        for (int i = 1; i < n; i++) {
            double demand = instance.customers[i-1].demand;
            for (int j = 0; j < n; j++) {
                if (i != j) {
                    auto key = make_tuple(i, j, k);
                    if (X.find(key) != X.end()) {
                        SCIPaddCoefLinear(scip, cons, X[key], demand);
                    }
                }
            }
        }
        
        SCIPaddCons(scip, cons);
        SCIPreleaseCons(scip, &cons);
    }
    
    // Constraint 4: Subtour elimination (MTZ constraints)
    for (int i = 1; i < n; i++) {
        for (int j = 1; j < n; j++) {
            if (i != j) {
                for (int k = 0; k < K; k++) {
                    SCIP_CONS* cons = nullptr;
                    string consName = "MTZ_" + itos(allNodes[i]) + "_" + itos(allNodes[j]) + "_" + itos(k);
                    
                    SCIPcreateConsBasicLinear(scip, &cons, consName.c_str(),
                                              0, nullptr, nullptr, -MyBigM, (double)n);
                    
                    auto keyU_i = make_pair(i, k);
                    auto keyU_j = make_pair(j, k);
                    auto keyX = make_tuple(i, j, k);
                    
                    if (U.find(keyU_i) != U.end() && U.find(keyU_j) != U.end() && X.find(keyX) != X.end()) {
                        SCIPaddCoefLinear(scip, cons, U[keyU_i], 1.0);
                        SCIPaddCoefLinear(scip, cons, U[keyU_j], -1.0);
                        SCIPaddCoefLinear(scip, cons, X[keyX], (double)(n + 1));
                    }
                    
                    SCIPaddCons(scip, cons);
                    SCIPreleaseCons(scip, &cons);
                }
            }
        }
    }
    
    // Set objective sense
    SCIPsetObjsense(scip, SCIP_OBJSENSE_MINIMIZE);
    
    // Solve
    cout << "Starting optimization (time limit: " << TIME_LIMIT << "s)..." << endl;
    SCIPsolve(scip);
    
    // Extract solution
    SCIP_SOL* sol = SCIPgetBestSol(scip);
    
    if (sol != nullptr) {
        solution.totalDistance = SCIPgetPrimalbound(scip);
        solution.optimality_gap = SCIPgetGap(scip) * 100.0; // Convert to percentage
        solution.solvingTime = SCIPgetSolvingTime(scip);
        solution.optimal = (SCIPgetStatus(scip) == SCIP_STATUS_OPTIMAL);
        
        cout << "\n=== Solution Found ===" << endl;
        cout << "Status: " << (solution.optimal ? "OPTIMAL" : "FEASIBLE") << endl;
        cout << "Total Distance: " << fixed << setprecision(2) << solution.totalDistance << endl;
        cout << "Optimality Gap: " << fixed << setprecision(2) << solution.optimality_gap << "%" << endl;
        cout << "Solving Time: " << fixed << setprecision(2) << solution.solvingTime << "s" << endl;
        
        // Extract routes
        map<int, vector<pair<int, int>>> vehicleArcs; // vehicle -> list of (from, to)
        
        for (const auto& entry : X) {
            int i = get<0>(entry.first);
            int j = get<1>(entry.first);
            int k = get<2>(entry.first);
            
            if (SCIPgetSolVal(scip, sol, entry.second) > 0.5) {
                int nodeI = allNodes[i];
                int nodeJ = allNodes[j];
                vehicleArcs[k].push_back(make_pair(nodeI, nodeJ));
                cout << "  Vehicle " << k << ": " << nodeI << " -> " << nodeJ << endl;
            }
        }
        
        // Build routes from arcs
        solution.numVehiclesUsed = 0;
        for (const auto& va : vehicleArcs) {
            if (!va.second.empty()) {
                solution.numVehiclesUsed++;
                
                Route route;
                route.vehicleId = va.first;
                route.distance = 0.0;
                
                // Build route sequence starting from depot
                int current = instance.depotId;
                route.nodes.push_back(current);
                
                vector<pair<int, int>> arcs = va.second;
                while (!arcs.empty()) {
                    bool found = false;
                    for (auto it = arcs.begin(); it != arcs.end(); ++it) {
                        if (it->first == current) {
                            current = it->second;
                            route.nodes.push_back(current);
                            route.distance += instance.getDistance(it->first, it->second);
                            arcs.erase(it);
                            found = true;
                            break;
                        }
                    }
                    if (!found) break;
                }
                
                solution.routes.push_back(route);
            }
        }
        
        cout << "\nVehicles Used: " << solution.numVehiclesUsed << endl;
        for (const auto& route : solution.routes) {
            cout << "  Route (Vehicle " << route.vehicleId << "): ";
            for (size_t i = 0; i < route.nodes.size(); i++) {
                cout << route.nodes[i];
                if (i < route.nodes.size() - 1) cout << " -> ";
            }
            cout << " | Distance: " << fixed << setprecision(2) << route.distance << endl;
        }
        
    } else {
        cout << "No solution found!" << endl;
        solution.totalDistance = -1;
        solution.optimality_gap = 100.0;
        solution.numVehiclesUsed = 0;
    }
    
    // Release variables
    for (auto& entry : X) {
        SCIPreleaseVar(scip, &entry.second);
    }
    for (auto& entry : U) {
        SCIPreleaseVar(scip, &entry.second);
    }
    
    SCIPfree(&scip);
    
    return solution;
}

// Export solution to XML
void exportSolutionToXML(const CVRPSolution& solution, const CVRPInstance& instance, const string& outputFilename) {
    pugi::xml_document doc;
    
    pugi::xml_node root = doc.append_child("cvrp_solution");
    root.append_attribute("instance") = solution.instanceName.c_str();
    
    // Summary
    pugi::xml_node summary = root.append_child("summary");
    summary.append_attribute("total_distance") = solution.totalDistance;
    summary.append_attribute("optimality_gap_percent") = solution.optimality_gap;
    summary.append_attribute("vehicles_used") = solution.numVehiclesUsed;
    summary.append_attribute("solving_time_seconds") = solution.solvingTime;
    summary.append_attribute("status") = solution.optimal ? "optimal" : "feasible";
    
    // Routes
    pugi::xml_node routes = root.append_child("routes");
    for (const auto& route : solution.routes) {
        pugi::xml_node routeNode = routes.append_child("route");
        routeNode.append_attribute("vehicle_id") = route.vehicleId;
        routeNode.append_attribute("distance") = route.distance;
        
        // Node sequence
        pugi::xml_node sequence = routeNode.append_child("node_sequence");
        for (int nodeId : route.nodes) {
            pugi::xml_node node = sequence.append_child("node");
            node.append_attribute("id") = nodeId;
        }
        
        // Arcs for visualization
        pugi::xml_node arcs = routeNode.append_child("arcs");
        for (size_t i = 0; i < route.nodes.size() - 1; i++) {
            pugi::xml_node arc = arcs.append_child("arc");
            arc.append_attribute("from") = route.nodes[i];
            arc.append_attribute("to") = route.nodes[i + 1];
            arc.append_attribute("distance") = instance.getDistance(route.nodes[i], route.nodes[i + 1]);
        }
    }
    
    if (!doc.save_file(outputFilename.c_str())) {
        cerr << "Failed to save solution to: " << outputFilename << endl;
    } else {
        cout << "\nSolution exported to: " << outputFilename << endl;
    }
}

int main() {
    vector<string> instanceFiles = {
        "../task3/CVRP1.xml",
        "../task3/CVRP2.xml",
        "../task3/CVRP3.xml",
        "../task3/CVRP4.xml",
        "../task3/CVRP5.xml"
    };
    
    cout << "========================================" << endl;
    cout << "  CVRP Solver using SCIP" << endl;
    cout << "========================================" << endl;
    
    vector<CVRPSolution> allSolutions;
    
    for (const string& filename : instanceFiles) {
        cout << "\n\n" << endl;
        
        // Read instance
        CVRPInstance instance = readCVRPInstance(filename);
        
        // Solve
        CVRPSolution solution = solveCVRP(instance);
        allSolutions.push_back(solution);
        
        // Export solution
        size_t lastSlash = filename.find_last_of("/\\");
        string baseName = (lastSlash != string::npos) ? filename.substr(lastSlash + 1) : filename;
        string outputFile = "solution_" + baseName;
        exportSolutionToXML(solution, instance, outputFile);
    }
    
    // Summary report
    cout << "\n\n========================================" << endl;
    cout << "  SUMMARY OF ALL INSTANCES" << endl;
    cout << "========================================" << endl;
    cout << setw(15) << "Instance" 
         << setw(15) << "Distance" 
         << setw(15) << "Gap (%)"
         << setw(15) << "Vehicles"
         << setw(15) << "Time (s)"
         << setw(15) << "Status" << endl;
    cout << string(90, '-') << endl;
    
    for (const auto& sol : allSolutions) {
        cout << setw(15) << sol.instanceName
             << setw(15) << fixed << setprecision(2) << sol.totalDistance
             << setw(15) << fixed << setprecision(2) << sol.optimality_gap
             << setw(15) << sol.numVehiclesUsed
             << setw(15) << fixed << setprecision(2) << sol.solvingTime
             << setw(15) << (sol.optimal ? "OPTIMAL" : "FEASIBLE") << endl;
    }
    
    return 0;
}
