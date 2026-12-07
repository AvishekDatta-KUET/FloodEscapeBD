# FloodEscape BD

**Dynamic Flood Evacuation & Survival Simulator**

FloodEscape BD is a C++14 project developed for the **Data Structures and Algorithms Laboratory (CSE 2105)** at **Khulna University of Engineering & Technology (KUET)**. It demonstrates how data structures and graph algorithms can be combined to simulate evacuation planning in changing flood conditions.

The simulation models a flood-affected community as a grid containing roads, houses, schools, hospitals, shelters and rivers. As the water level changes, the program updates affected locations, road accessibility, shelter availability, risk levels and evacuation priorities.

> **Educational project:** The maps and flood model are simulated. This project does not use live hydrological, weather or elevation data and must not be used for real-world emergency decisions.

## Features

- Four scenarios: Rural Riverine Village, Haor Region, Coastal Area and Urban Flooding.
- Dynamic flood progression, changing road conditions and random events.
- Location-risk calculation and evacuation-priority management.
- Route planning to available shelters and shelter-capacity management.
- Rescue-boat scheduling and convoy-arrival processing.
- What-if controls, undo, and simulation-history navigation.
- Console visualizations, map heat views and route/algorithm comparisons.
- Exportable HTML report, SVG map, CSV datasets, JSON summary and text report.

## Data structures and algorithms

The project includes hand-written implementations of several data structures and applies them to specific simulation tasks.

| Data structure / algorithm | Example role in the project |
|---|---|
| Dynamic array | Map cells, graph data and simulation information |
| Stack | DFS backtracking, expression conversion/evaluation and parameter undo |
| Queue | BFS, evacuation processing and topological sorting |
| Singly linked list | Evacuation-route representation |
| Circular linked list | Round-robin rescue-boat management |
| Doubly linked list | Simulation snapshot history and rewind/forward |
| Binary heap / priority queue | Emergency prioritization, route processing and convoy scheduling |
| Binary search tree (BST) | Shelter lookup and best-fit capacity search |
| Binary indexed tree (Fenwick tree) | Population-range queries |
| BFS and DFS | Graph traversal and connectivity analysis |
| Dijkstra's algorithm | Minimum-cost / safest-route calculation |
| Topological sorting (Kahn's algorithm) | Ordering dependent emergency operations |
| Bubble, Selection, Insertion, Quick and Merge Sort | Ranking locations by risk |

## Project structure

```text
FloodEscapeBD/
├── algorithms.cpp
├── algorithms.h
├── data_structures.h
├── dashboard_html.h
├── main.cpp
├── report.cpp
├── report.h
├── simulation.cpp
├── simulation.h
├── world.cpp
├── world.h
├── FloodEscapeBD.cbp
├── sample_output/
│   ├── flood_map.svg
│   ├── flood_report.html
│   ├── summary.json
│   ├── report.txt
│   └── *.csv
└── docs/
    ├── FloodEscapeBD_Project_Report.docx
    ├── FloodEscapeBD_Presentation.pptx
    └── PROJECT_VIDEO.md
```

## Requirements

- A C++ compiler with **C++14** support (for example, GCC / MinGW-w64).
- **Code::Blocks** is the included IDE project format and can be used on Windows.
- No third-party C++ libraries are required by the source files.

## Build and run

### Option A — Code::Blocks on Windows

1. Install Code::Blocks with a GCC/MinGW compiler. Make sure the compiler is included in the installation.
2. Download this repository and extract it, or clone it using Git (see the GitHub setup instructions below).
3. Open `FloodEscapeBD.cbp` in Code::Blocks.
4. Select **Build → Build and Run** (usually `F9`).
5. Select a mission/scenario from the menu.

The Code::Blocks project is configured to use the GNU GCC compiler and the C++14 standard.

### Option B — Terminal with GCC / MinGW

Open a terminal in the project root (the directory containing `main.cpp`) and compile all five implementation files together.

**Windows (PowerShell / MinGW):**

```powershell
g++ -std=c++14 -O2 -Wall -Wextra main.cpp world.cpp algorithms.cpp simulation.cpp report.cpp -o FloodEscapeBD.exe
.\FloodEscapeBD.exe
```

**Linux / macOS:**

```bash
g++ -std=c++14 -O2 -Wall -Wextra main.cpp world.cpp algorithms.cpp simulation.cpp report.cpp -o FloodEscapeBD
./FloodEscapeBD
```

Run the executable from the project root so that the program creates its output and score files in the expected location.

## Basic usage

- Choose one of the four scenarios from the mission menu.
- Press **Enter** to advance the simulation by one tick.
- Type `start` to run automatically.
- Type `help` in the application to see the available commands.

Some useful commands include:

| Command | Purpose |
|---|---|
| `home` | Return to the main screen |
| `menu` | Open the mission list |
| `step 10` | Advance by a number of ticks |
| `back` / `fwd` | Navigate simulation history |
| `undo` | Undo the most recent what-if parameter change |
| `scen 1-4` | Select a scenario |
| `sandbag auto` | Let the simulator suggest a sandbag placement |
| `viz` | Open visualization options |
| `compare` | Compare route algorithms |
| `sorts` | View sorting information/statistics |
| `ops` | View the operation plan |
| `find CODE` / `fit N` / `range R1 R2` | Use the search and range-query tools |
| `export` | Export the report files |
| `scores` | View the leaderboard |

Use `help` inside the program for the complete command list and syntax.

## Generated output

The program creates a `flood_output/` directory when reports are exported. It can contain:

- `flood_report.html` — interactive simulation report/replay page.
- `flood_map.svg` — map visualization.
- `timeline.csv`, `events.csv`, `shelters.csv`, `priority_queue.csv`, `leaderboard.csv` — tabular data.
- `summary.json` and `report.txt` — summary and text report.

A sample set of outputs is kept in [`sample_output/`](sample_output/). The generated `flood_output/` directory and local leaderboard file are ignored by Git so personal run data does not get committed accidentally.

### Sample flood map

![Sample flood map](sample_output/flood_map.svg)

You can also open the [sample HTML report](sample_output/flood_report.html) after downloading the repository. GitHub may display HTML source rather than run the report as a live webpage.

## Project documentation and demo

- [Project report (DOCX)](docs/FloodEscapeBD_Project_Report.docx)
- [Presentation slides (PPTX)](docs/FloodEscapeBD_Presentation.pptx)
- [Project demonstration video](docs/PROJECT_VIDEO.md)

## Team and contributions

This project was developed collaboratively by three team members. The responsibilities below are based on the project presentation.

| Team member | Main responsibility | Major DSA / algorithms |
|---|---|---|
| **Najmul Hasan Naim** | Flood world and graph management | Graph, BFS, DFS, Queue |
| **Avishek Datta** | Risk, route and evacuation planning | Dijkstra, Max Heap, BST, Sorting |
| **Thowai Hla Gya Marma** | Rescue and operation management | Linked Lists, Min Heap, Topological Sort, Stack |

## Limitations and possible future work

- The simulation uses generated 32 × 16 maps rather than real elevation data.
- Flood progression is a simplified model with configurable rise, rain and drainage effects.
- People are represented in groups; individual movement and road traffic are not simulated.
- Simulation rewind is limited to the most recent 80 snapshots.
- The main interface is console-based; the exported report page provides the graphical view.
- The project currently includes four fixed scenarios and a fixed set of operation dependencies.

Possible extensions include real elevation and river-level data, live flood forecasts, larger maps, individual movement, traffic modelling, additional scenarios and more advanced route search such as A*.

## Academic context

Developed as a group laboratory project for **CSE 2105 — Data Structures and Algorithms Laboratory**, KUET.
