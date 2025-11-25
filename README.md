# Build & Installation

Clone this repository to local using `git clone`, then run `make`, This will produce the executable tool.

## Generate Solver Code

```
./CFGCompilation <GRAMMAR> [OPTIONS]
```


The <GRAMMAR> file name should end with '.cfg', and each production rule should be written in a line with the following format:

```
<A>   [B]   [C]
```

where A denotes the symbol on the left-hand side of a production rule and B, C denotes the symbols on the right-hand side of the production rule.

**Note**: B and C are optional, and the symbols should be separated by a tab character `\t`. Any variable symbol (symbols that can have a variable index) should end with '_i'. You can use a key word 'Target' to highlight the target symbol (a.k.a. the start symbol) of the grammar. 

After execution, the code file will be created. Compile it using a C++20 compiler.
`g++ -std=c++20 -o generated generated.cpp -O3 -pthread`

## Run the Generated Solver

```
./generated <GRAPH> [OPTIONS]
```

`<GRAPH>` file name should end with '.dig', and each edge should be written in a line with the following format:

```
<EDGE_SOURCE>    <EDGE_DESTINATION>    <EDGE_LABEL>    [INDEX]
```

**Note**: the items in each line should also be separated by a tab character `\t`. For example,  an edge $1 \xrightarrow{X_3} 2$ is denoted by 

```
1    2    X_i    3
```
