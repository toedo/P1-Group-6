# Snow Plow and Road Salter Routing Algorithm
This project is by P1-Group-6 from Dat-26 at Aalborg University.
The purpose of this project is to make an algorithm that can optimize the path taken by a snow plow and road salting vehicle in Aalborg Municipality, to optimze resource use.

## Description
The primary algorithm powering the program is an implementation of a directed Dijkstras algorithm, which finds the shortest route to every other node/vertex from a source node, usually until an end condition is reached.
This algorithms has been implemented as... 

(TODO: Write)

## Quickstart Guide
This project is developed in the C programming language, where everything from the data-handling, the algorithms as well as the visualiazation is handled using C.

### Dependencies
The data used relies on a collection of OpenStreetMap (OSM) data along with data from Aalborg Municipality provided to our project group by our supervisor, as the data fetching was outside the project scope.
Furthermore our project also relies on functionality from Raylib for some minor data processing as well as eventual visualizations of the graphs / paths.
Raylib is implemented as a git submodule. The Raylib source code can be found at their github page:
- https://github.com/raysan5/raylib

### Installing
To download and run the project, simply clone the reposity to your local machine, for example by using GitHub Desktop or manual git commands:
```git clone https://github.com/toedo/P1-Group-6```
And then compile and run the project with your method of choice. Our project group primarily did this using Clion, which is free to download here:
- https://www.jetbrains.com/clion/download/

Occasionally git / GitHub Desktop can struggle with downloading Submodules properly (In this case Raylib). Here, manual intervention, such as using the following commands, is usually enough:

```git submodule add https://github.com/raysan5/raylib```

```git submodule update --init --recursive```

