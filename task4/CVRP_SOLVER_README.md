# CVRP Solver using SCIP

This program reads CVRP instances from XML files, formulates them as Mixed Integer Linear Programs (MILP), solves them using SCIP, and exports the solutions.

## Features

- Reads CVRP instances in XML format
- Formulates complete CVRP MILP with:
  - Routing variables X[i][j][k]
  - Position variables U[i][k] for subtour elimination
  - Customer visit constraints
  - Flow conservation constraints
  - Vehicle capacity constraints
  - MTZ subtour elimination constraints
- 2-hour time limit per instance
- Performance reporting:
  - Total travel distance
  - Optimality gap
  - Number of vehicles used
  - Individual route distances
  - Solving time
- Exports solutions to XML with route visualization data

## Compilation

### Prerequisites

- MinGW/g++ with C++17 support
- SCIP library (with MinGW import library)
- pugixml library

### Compile Command

```powershell
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
```

### Quick Compile Script

Save as `compile.ps1`:
```powershell
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
if ($LASTEXITCODE -eq 0) {
    Write-Host "Compilation successful!" -ForegroundColor Green
} else {
    Write-Host "Compilation failed!" -ForegroundColor Red
}
```

Run with: `.\compile.ps1`

## Usage

### Input Format

The program expects CVRP instance XML files in this format:

```xml
<cvrp_instance>
  <depot id="0" x="1" y="1"/>
  <fleet num_vehicles="5" capacity="15"/>
  <customers>
    <customer id="1" x="3" y="1" demand="0.25"/>
    ...
  </customers>
  <network>
    <arc from="0" to="1" distance="2.0"/>
    ...
  </network>
</cvrp_instance>
```

### Running the Solver

```powershell
.\solve_cvrp.exe
```

The program will:
1. Read all CVRP instance files (CVRP1.xml through CVRP5.xml)
2. Solve each instance with 2-hour time limit
3. Export solutions to `solution_CVRP*.xml` files
4. Print summary report

### Output Format

Solution XML files contain:

```xml
<cvrp_solution instance="CVRP1.xml">
  <summary 
    total_distance="45.23" 
    optimality_gap_percent="0.0" 
    vehicles_used="2"
    solving_time_seconds="123.45"
    status="optimal"/>
  <routes>
    <route vehicle_id="0" distance="22.5">
      <node_sequence>
        <node id="0"/>
        <node id="1"/>
        <node id="2"/>
        <node id="0"/>
      </node_sequence>
      <arcs>
        <arc from="0" to="1" distance="2.0"/>
        <arc from="1" to="2" distance="3.5"/>
        <arc from="2" to="0" distance="4.2"/>
      </arcs>
    </route>
    ...
  </routes>
</cvrp_solution>
```

## MILP Formulation

### Decision Variables

- **X[i][j][k]**: Binary variable, 1 if vehicle k travels from node i to node j
- **U[i][k]**: Continuous variable for position of node i in vehicle k's route (MTZ formulation)

### Objective Function

Minimize: ∑∑∑ distance[i][j] * X[i][j][k]

### Constraints

1. **Customer Visit**: Each customer visited exactly once
   - ∑_j ∑_k X[i][j][k] = 1, ∀i ∈ Customers

2. **Flow Conservation**: Incoming = Outgoing for each node and vehicle
   - ∑_j X[j][i][k] - ∑_j X[i][j][k] = 0, ∀i, ∀k

3. **Vehicle Capacity**: Total demand on route ≤ vehicle capacity
   - ∑_i demand[i] * ∑_j X[i][j][k] ≤ capacity, ∀k

4. **Subtour Elimination** (Miller-Tucker-Zemlin):
   - U[i][k] - U[j][k] + n*X[i][j][k] ≤ n-1, ∀i,j ∈ Customers, ∀k

## Performance Metrics

The solver reports:

- **Total Distance**: Sum of all route distances
- **Optimality Gap**: (UB - LB) / UB * 100%
  - 0% means proven optimal
  - >0% means best feasible solution found
- **Vehicles Used**: Number of vehicles with non-empty routes
- **Route Distances**: Individual distance for each route
- **Solving Time**: CPU time in seconds
- **Status**: OPTIMAL or FEASIBLE

## Time Limit

Each instance has a 2-hour (7200 seconds) time limit:
- If optimal found before limit: Status = OPTIMAL, Gap = 0%
- If time limit reached: Status = FEASIBLE, Gap > 0%

## Troubleshooting

### Missing DLLs

Copy SCIP DLLs to the same directory:
```powershell
copy C:\scip\bin\*.dll .
```

### File Not Found

Update file paths in `main()` to match your directory structure:
```cpp
vector<string> instanceFiles = {
    "C:/full/path/to/CVRP1.xml",
    ...
};
```

### Memory Issues

For large instances, you may need to:
- Reduce time limit
- Use SCIP parameters to limit memory
- Process instances one at a time

## SCIP Parameters

You can adjust SCIP settings in the code:

```cpp
// Set time limit
SCIPsetRealParam(scip, "limits/time", TIME_LIMIT);

// Set memory limit (MB)
SCIPsetRealParam(scip, "limits/memory", 4096.0);

// Set MIP gap tolerance
SCIPsetRealParam(scip, "limits/gap", 0.01); // 1%
```

## References

- SCIP Documentation: https://www.scipopt.org/doc/
- CVRP Formulations: Toth & Vigo (2002), "The Vehicle Routing Problem"
- MTZ Subtour Elimination: Miller, Tucker & Zemlin (1960)
