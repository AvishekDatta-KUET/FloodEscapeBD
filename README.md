<div align="center">

# FloodEscape BD

### Dynamic Flood Evacuation &amp; Survival Simulator

**A KUET CSE team project — featured contributor: [Avishek Datta](https://github.com/AvishekDatta-KUET)**

Built with C++14 to explore how data structures and graph algorithms can support evacuation planning as flood conditions change.

<p>
  <img src="https://img.shields.io/badge/Language-C%2B%2B14-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++14">
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20GCC-3670A0?style=for-the-badge" alt="Windows and GCC">
  <img src="https://img.shields.io/badge/Project-DSA%20Simulation-1F6FEB?style=for-the-badge" alt="DSA Simulation">
</p>

<p>
  <a href="docs/FloodEscapeBD_Project_Report.docx">Project Report</a> ·
  <a href="docs/FloodEscapeBD_Presentation.pptx">Presentation</a> ·
  <a href="docs/PROJECT_VIDEO.md">Demo Video</a>
</p>

<img src="docs/screenshots/commander-console-mid-mission.png" alt="FloodEscape BD commander console during a flood simulation" width="96%">

<em>Commander console during the Rural Riverine Village simulation.</em>

</div>

---

## Overview

FloodEscape BD is a **C++14 terminal-based flood evacuation simulator**. It represents a flood-affected community as a **32 × 16 grid and weighted graph** containing roads, houses, schools, hospitals, shelters and rivers. As the simulated water level rises, the program updates road accessibility, location risk, shelter availability and evacuation priorities.

The project brings several Data Structures and Algorithms together in one scenario-driven application: it assesses risk, identifies connected or isolated areas, calculates routes to available shelters, prioritizes urgent cases and coordinates rescue operations.

> **Academic simulation only:** The scenarios and maps are generated for demonstration. The project does not use live weather, hydrological or elevation data and must not be used for real-world emergency decisions.

## My contribution

### Avishek Datta — Risk, Route & Evacuation Planning

My assigned area in the team project focused on deciding **which locations need help first and how people can reach suitable shelters**. My main responsibilities were:

- Calculating location risk from water depth, population, vulnerability and route cost using the configurable risk expression.
- Finding low-cost evacuation routes to available shelters using **Dijkstra's algorithm**.
- Prioritizing high-risk locations and evacuation needs with a **Max Heap**.
- Supporting shelter lookup / best-fit selection with a **Binary Search Tree (BST)**.
- Ranking locations by risk using **Insertion Sort, Quick Sort and Merge Sort** (with Bubble and Selection Sort available for comparison).

The submitted presentation identifies these as my primary responsibility and lists Dijkstra, Max Heap, BST and Sorting as the main DSA topics for my part.

## Key features

- **Four flood scenarios:** Rural Riverine Village, Haor Region, Coastal Area and Urban Flooding.
- **Dynamic flood progression:** water levels rise, random events occur, roads can become blocked and shelters can become full or unavailable.
- **Risk assessment and evacuation priority:** locations are assessed and ranked as conditions change.
- **Route planning:** BFS and Dijkstra provide different route perspectives; DFS explores connectivity and isolated regions.
- **Shelter and rescue management:** shelter capacity, evacuation tasks, boats and convoy arrivals are modelled.
- **What-if controls and history:** experiment with simulation parameters, undo changes and navigate recent snapshots.
- **Exportable results:** HTML report, SVG map, CSV datasets, JSON summary and text report.

## Screenshots

The screenshots below are taken from the project's submitted presentation and show actual program output.

<table>
  <tr>
    <td width="50%" align="center">
      <img src="docs/screenshots/title-screen.png" alt="FloodEscape BD title screen and scenario selection" width="100%">
      <br><strong>Scenario selection</strong><br><sub>Choose one of four flood missions.</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/screenshots/commander-console-mid-mission.png" alt="Commander console during a mission" width="100%">
      <br><strong>Live commander console</strong><br><sub>Flood map, risk priority queue, shelters, events and algorithm counters.</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/screenshots/flood-map-and-event-log.png" alt="Flood map and event log near the end of the simulation" width="100%">
      <br><strong>Flood progression</strong><br><sub>Flooded areas, blocked roads and event history.</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/screenshots/current-situation-panel.png" alt="Current situation and rescue resource panel" width="100%">
      <br><strong>Situation and resources</strong><br><sub>Population, emergency status, road conditions and rescue resources.</sub>
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="docs/screenshots/operation-plan.png" alt="Topological operation plan output" width="100%">
      <br><strong>Operation planning</strong><br><sub>Rescue and evacuation tasks ordered by dependency.</sub>
    </td>
    <td width="50%" align="center">
      <img src="docs/screenshots/mission-summary.png" alt="Mission completion report in the terminal" width="100%">
      <br><strong>Mission result</strong><br><sub>Final grade, saved population and exported report files.</sub>
    </td>
  </tr>
</table>

### Generated flood map

The repository also includes the SVG map exported by the simulator:

<p align="center">
  <img src="sample_output/flood_map.svg" alt="Generated flood map for the Rural Riverine Village scenario" width="92%">
</p>

## Data structures and algorithms

| Structure / algorithm | How it is used in FloodEscape BD |
|---|---|
| Dynamic Array | Stores map cells and graph-related data. |
| Stack | DFS backtracking, expression conversion/evaluation and undo operations. |
| Queue | BFS traversal, evacuation task processing and topological sorting. |
| Singly Linked List | Represents evacuation routes. |
| Circular Linked List | Manages rescue boats in round-robin order. |
| Doubly Linked List | Stores simulation snapshots for rewind/forward navigation. |
| Binary Heap (Min / Max) | Supports Dijkstra, emergency priority, convoy arrivals and leaderboard operations. |
| Binary Search Tree | Supports location lookup and best-fit shelter-capacity search. |
| Binary Indexed Tree (Fenwick Tree) | Supports population prefix and range queries. |
| BFS / DFS | Graph traversal, route exploration and connectivity analysis. |
| Dijkstra's Algorithm | Calculates minimum-cost routes to available shelters. |
| Topological Sort (Kahn's Algorithm) | Orders operations according to their dependencies. |
| Bubble, Selection, Insertion, Quick and Merge Sort | Sorts locations by risk and enables algorithm comparisons. |

### Simulation workflow

```mermaid
flowchart TD
    A[Choose a flood scenario] --> B[Advance the simulation]
    B --> C[Update water, roads and events]
    C --> D[Rebuild graph costs and shelter status]
    D --> E[Calculate location risk]
    E --> F[Find routes with BFS / Dijkstra]
    F --> G[Prioritize locations with Max Heap]
    G --> H[Plan evacuation and rescue operations]
    H --> I[Update population and resources]
    I --> J[Save snapshot and generate reports]
    J --> B
```

## Example simulation result

One saved **Rural Riverine Village** sample run in `sample_output/summary.json` finished with the following result:

| Measure | Sample result |
|---|---:|
| Mission completion | Tick 88 |
| Water level at completion | 4.02 m |
| Total population | 574 |
| People in shelters | 433 |
| Safe on high ground | 141 |
| Still in danger | 0 |
| Score | **941 / 1000 (Grade A)** |

These are results from the included sample run, not fixed results for every simulation.

## Build and run

### Requirements

- A C++ compiler with **C++14** support (GCC / MinGW-w64 recommended).
- Code::Blocks can open the included `FloodEscapeBD.cbp` project on Windows.
- No third-party C++ libraries are required by the project source.

### Option 1 — Code::Blocks (Windows)

1. Install Code::Blocks with a GCC / MinGW compiler.
2. Open `FloodEscapeBD.cbp`.
3. Select **Build → Build and Run** (usually `F9`).
4. Choose a flood scenario from the mission menu.

### Option 2 — Compile from the terminal

Run the following command from the project root (the folder containing `main.cpp`).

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

Run the program from the project root so its generated output is written to the expected location.

## Useful commands

| Command | Purpose |
|---|---|
| `help` | Show available commands. |
| `home` / `menu` | Return to the home screen / open scenario selection. |
| `step 10` | Advance the simulation by ten ticks. |
| `start` | Run the simulation automatically. |
| `back` / `fwd` | Move through saved simulation history. |
| `undo` | Undo the latest what-if parameter change. |
| `scen 1-4` | Select a scenario. |
| `sandbag auto` | Request a suggested sandbag placement. |
| `viz` | Open visualization options. |
| `compare` / `sorts` | Compare route or sorting algorithms. |
| `ops` | View the emergency operation plan. |
| `find CODE` / `fit N` / `range R1 R2` | Use lookup and population range-query tools. |
| `export` | Generate report files. |
| `scores` | View the leaderboard. |

Use `help` inside the application for complete command syntax.

## Project structure

```text
FloodEscapeBD/
├── main.cpp
├── algorithms.cpp / algorithms.h
├── data_structures.h
├── world.cpp / world.h
├── simulation.cpp / simulation.h
├── report.cpp / report.h
├── dashboard_html.h
├── FloodEscapeBD.cbp
├── sample_output/
│   ├── flood_map.svg
│   ├── flood_report.html
│   ├── summary.json
│   ├── report.txt
│   └── *.csv
└── docs/
    ├── screenshots/
    ├── FloodEscapeBD_Project_Report.docx
    ├── FloodEscapeBD_Presentation.pptx
    └── PROJECT_VIDEO.md
```

## Sample outputs and documentation

- [Interactive HTML mission report](sample_output/flood_report.html) — open it locally in a browser after downloading the repository. GitHub does not execute the HTML report as a live website.
- [SVG flood map](sample_output/flood_map.svg)
- [JSON mission summary](sample_output/summary.json)
- [Text mission report](sample_output/report.txt)
- [Project report (DOCX)](docs/FloodEscapeBD_Project_Report.docx)
- [Presentation (PPTX)](docs/FloodEscapeBD_Presentation.pptx)
- [Demonstration video link](docs/PROJECT_VIDEO.md)

The program creates a `flood_output/` folder when reports are exported. Runtime-generated files and local leaderboard data are excluded by `.gitignore`; the committed `sample_output/` folder preserves an example run.

## Team acknowledgement

FloodEscape BD was completed as a three-member team project. I would like to acknowledge my teammates and their assigned areas:

- **Najmul Hasan Naim** — Flood World &amp; Graph Management (Graph, BFS, DFS and Queue).
- **Thowai Hla Gya Marma** — Rescue &amp; Operation Management (Linked Lists, Min Heap, Topological Sort and Stack).

My own assigned area, **Risk, Route &amp; Evacuation Planning**, is described above. These roles follow the responsibility breakdown in our submitted presentation.

## Limitations

- The map is a generated 32 × 16 grid rather than a real elevation model.
- Flood progression is simplified and uses configurable rise, rain and drainage effects.
- People are represented in groups; individual movement and road traffic are not modelled.
- Simulation rewind is limited to the most recent 80 snapshots.
- The main interface is console-based; the exported HTML report provides the graphical view.
- The project contains four predefined scenarios and a fixed set of operation dependencies.

## Academic context

Developed as a collaborative Data Structures and Algorithms Laboratory project at the **Department of Computer Science and Engineering, Khulna University of Engineering &amp; Technology (KUET)**.

