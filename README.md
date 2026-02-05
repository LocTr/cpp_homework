# CVRP Project - Complete Execution Guide

This guide shows you how to run each step of the CVRP project using direct commands.

## Overview

The project has 3 main tasks:
1. **Task 2**: Create weighted graph with Floyd-Warshall
2. **Task 3**: Generate CVRP instances from the weighted graph
3. **Task 4**: Solve CVRP instances using SCIP

---

## Task 2: Create Weighted Graph

### Purpose
Read graph from XML, assign weights to nodes, and apply Floyd-Warshall algorithm.

### Steps

```powershell
# Navigate to task2 folder
cd C:\code\Exam3\2026\task2

# Compile
g++ -std=c++17 create_weighted_graph.cpp pugixml.cpp -o create_weighted_graph

# Run
.\create_weighted_graph.exe
```

### Input
- `graph.xml` - Original graph file

### Output
- `weighted_graph.xml` - Graph with node weights assigned
- Console output showing Floyd-Warshall results

---

## Task 3: Generate CVRP Instances

### Purpose
Create 5 CVRP instances (CVRP1-CVRP5) from the weighted graph.

### Steps

```powershell
# Navigate to task3 folder
cd C:\code\Exam3\2026\task3

# Compile
g++ -std=c++17 create_cvrp_instance.cpp pugixml.cpp -o create_cvrp_instance

# Run
.\create_cvrp_instance.exe
```

### Input
- `weighted_graph.xml` - From task 2

### Output
- `CVRP1.xml` - Instance with 4 customers (node_1)
- `CVRP2.xml` - Instance with 8 customers (node_1 + node_2)
- `CVRP3.xml` - Instance with 13 customers (node_1 + node_2 + node_3)
- `CVRP4.xml` - Instance with 18 customers (node_1 + node_2 + node_3 + node_4)
- `CVRP5.xml` - Instance with 24 customers (all nodes)

---

## Task 4: Solve CVRP Instances

### Purpose
Solve all CVRP instances using SCIP optimization and generate solution files.

### Steps

#### 1. Prepare Environment

```powershell
# Navigate to task4 folder
cd C:\code\Exam3\2026\task4

# Copy pugixml files (if not already present)
copy ..\task3\pugixml.cpp .
copy ..\task3\pugixml.hpp .
copy ..\task3\pugiconfig.hpp .

# Copy SCIP DLLs (required for running)
copy C:\scip\bin\*.dll .
```

#### 2. Compile the Solver

```powershell
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
```

#### 3. Run the Solver

```powershell
.\solve_cvrp.exe
```

### Input
- `../task3/CVRP1.xml` through `../task3/CVRP5.xml`

### Output
- `solution_CVRP1.xml` - Solution for instance 1
- `solution_CVRP2.xml` - Solution for instance 2
- `solution_CVRP3.xml` - Solution for instance 3
- `solution_CVRP4.xml` - Solution for instance 4
- `solution_CVRP5.xml` - Solution for instance 5
- Console output with detailed solving progress and summary

### Expected Solving Times

- **CVRP1** (4 customers): < 1 second
- **CVRP2** (8 customers): < 10 seconds
- **CVRP3** (13 customers): 1-2 minutes
- **CVRP4** (18 customers): 10-120 minutes
- **CVRP5** (24 customers): 30 minutes - 2 hours (may hit time limit)

**Note**: Each instance has a 2-hour (7200 seconds) time limit.

---

## Solution File Format

Each solution XML contains:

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
        <node id="0"/>  <!-- depot -->
        <node id="1"/>
        <node id="2"/>
        <node id="0"/>  <!-- return to depot -->
      </node_sequence>
      <arcs>
        <arc from="0" to="1" distance="2.0"/>
        <arc from="1" to="2" distance="3.5"/>
        <arc from="2" to="0" distance="4.2"/>
      </arcs>
    </route>
  </routes>
</cvrp_solution>
```

---

## Understanding the Results

### Status
- **optimal**: Proven optimal solution found
- **feasible**: Good solution found, but not proven optimal (hit time limit)

### Optimality Gap
- **0%**: Solution is proven optimal
- **>0%**: Gap between best solution and theoretical lower bound
- Example: 10% gap means solution is within 10% of optimal

### Vehicles Used
- Number of vehicles with non-empty routes
- May be less than available vehicles if capacity allows

---

## Troubleshooting

### Problem: "DLL not found" error

**Solution**: Copy SCIP DLLs to the task4 folder
```powershell
copy C:\scip\bin\*.dll C:\code\Exam3\2026\task4\
```

### Problem: "pugixml.hpp not found"

**Solution**: Copy pugixml files to the current folder
```powershell
copy ..\task3\pugixml.* .
```

### Problem: Compilation fails with SCIP errors

**Solution**: Verify SCIP paths are correct
```powershell
# Check if SCIP is installed
dir C:\scip\include\scip
dir C:\scip\lib\libscip.a
```

### Problem: Solver running very long

**Solution**: This is normal for larger instances
- CVRP4 and CVRP5 may take hours
- Wait for the 2-hour time limit
- You'll get the best solution found so far

### Problem: Out of memory

**Solution**: 
- Process one instance at a time (modify main() to comment out other instances)
- Close other applications
- Reduce time limit in code

---

## Full Workflow Example

Complete sequence to run everything:

```powershell
# Task 2: Create weighted graph
cd C:\code\Exam3\2026\task2
g++ -std=c++17 create_weighted_graph.cpp pugixml.cpp -o create_weighted_graph
.\create_weighted_graph.exe

# Task 3: Generate CVRP instances
cd ..\task3
g++ -std=c++17 create_cvrp_instance.cpp pugixml.cpp -o create_cvrp_instance
.\create_cvrp_instance.exe

# Task 4: Solve CVRP instances
cd ..\task4
copy ..\task3\pugixml.* .
copy C:\scip\bin\*.dll .
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
.\solve_cvrp.exe
```

---

## Quick Reference

### Compile Commands by Task

**Task 2:**
```powershell
g++ -std=c++17 create_weighted_graph.cpp pugixml.cpp -o create_weighted_graph
```

**Task 3:**
```powershell
g++ -std=c++17 create_cvrp_instance.cpp pugixml.cpp -o create_cvrp_instance
```

**Task 4:**
```powershell
g++ -std=c++17 solve_cvrp.cpp pugixml.cpp -IC:\scip\include -LC:\scip\lib -lscip -o solve_cvrp
```

### Run Commands

All tasks:
```powershell
.\program_name.exe
```

---

## Files Overview

### Task 2 Files
- `create_weighted_graph.cpp` - Source code
- `graph.xml` - Input graph
- `weighted_graph.xml` - Output with weights

### Task 3 Files
- `create_cvrp_instance.cpp` - Source code
- `weighted_graph.xml` - Input from task 2
- `CVRP1.xml` to `CVRP5.xml` - Generated instances

### Task 4 Files
- `solve_cvrp.cpp` - Source code
- `pugixml.cpp`, `pugixml.hpp` - XML library
- `libscip.dll` and other DLLs - SCIP runtime
- `CVRP*.xml` - Input instances (from task 3)
- `solution_CVRP*.xml` - Generated solutions
