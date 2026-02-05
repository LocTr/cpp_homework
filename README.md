# CVRP Project

How to compile and run each task.

## Project Structure

- **Task 2**: Floyd-Warshall on weighted graph
- **Task 3**: Generate 5 CVRP instances
- **Task 4**: Solve with SCIP

## Task 2: Weighted Graph

Reads graph from XML, assigns weights, runs Floyd-Warshall.

```powershell
cd C:\code\Exam3\2026\task2
g++ -std=c++17 create_weighted_graph.cpp pugixml.cpp -o create_weighted_graph
.\create_weighted_graph.exe
```

Input: `graph.xml`  
Output: `weighted_graph.xml`

## Task 3: CVRP Instances

Creates 5 instances with increasing numbers of customers.

```powershell
cd C:\code\Exam3\2026\task3
g++ -std=c++17 create_cvrp_instance.cpp pugixml.cpp -o create_cvrp_instance
.\create_cvrp_instance.exe
```

Generates CVRP1.xml (4 customers) through CVRP5.xml (24 customers).

## Task 4: Solver

First copy dependencies:
```powershell
cd C:\code\Exam3\2026\task4
copy ..\task3\pugixml.* .
copy C:\scip\bin\*.dll .
```

Then compile and run:
```powershell
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
.\solve_cvrp.exe
```

Outputs solution_CVRP1.xml through solution_CVRP5.xml.

### Solving times
- CVRP1/2: seconds
- CVRP3: 1-2 min
- CVRP4: 10-120 min
- CVRP5: up to 2 hours

Time limit is 7200s per instance.

## Solution Format

Solutions are in XML with route details:

```xml
<cvrp_solution instance="CVRP1.xml">
  <summary total_distance="45.23" optimality_gap_percent="0.0" 
           vehicles_used="2" solving_time_seconds="123.45" status="optimal"/>
  <routes>
    <route vehicle_id="0" distance="22.5">
      <node_sequence>
        <node id="0"/>
        <node id="1"/>
        <node id="2"/>
        <node id="0"/>
      </node_sequence>
    </route>
  </routes>
</cvrp_solution>
```

Status: "optimal" = proven best solution, "feasible" = good solution but hit time limit  
Gap: 0% = optimal, >0% = percent away from theoretical best

## Common Issues

**DLL not found**
```powershell
copy C:\scip\bin\*.dll C:\code\Exam3\2026\task4\
```

**pugixml missing**
```powershell
copy ..\task3\pugixml.* .
```

**SCIP compile errors**
```powershell
dir C:\scip\include\scip
dir C:\scip\lib\libscip.a
```

**Takes forever**: CVRP4/5 are computationally hard, 2 hour limit is expected

## Run Everything

```powershell
cd C:\code\Exam3\2026\task2
g++ -std=c++17 create_weighted_graph.cpp pugixml.cpp -o create_weighted_graph
.\create_weighted_graph.exe

cd ..\task3
g++ -std=c++17 create_cvrp_instance.cpp pugixml.cpp -o create_cvrp_instance
.\create_cvrp_instance.exe

cd ..\task4
copy ..\task3\pugixml.* .
copy C:\scip\bin\*.dll .
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
.\solve_cvrp.exe
```
