# CREST

A light-weight CFL-reachability compilation and analysis tool running on Ubuntu (version 20.04 or later). 

## Setup

### Build CREST

Clone this repository to local using `git clone`, then enter the directory of CREST and use `./setup.sh` to build CREST.

### Setup Running Environment

Type `source ./crest` to the terminal under the directory of CREST.



## Usage

```
cflr <GRAMMAR> <GRAPH> [OPTIONS] 
```


The <GRAMMAR> file name should end with '.cfg', and each production rule should be written in a line with the following format:

```
<A>   [B]   [C]
```

where A denotes the symbol on the left-hand side of a production rule and B, C denotes the symbols on the right-hand side of the production rule.

**Note**: B and C are optional, and the symbols should be separated by a tab character `\t`. Any variable symbol (symbols that can have a variable index) should end with '_i'. You can use a key word 'Target' to highlight the target symbol (a.k.a. the start symbol) of the grammar. 


`<GRAPH>` file name should end with '.dig', and each edge should be written in a line with the following format:

```
<EDGE_SOURCE>    <EDGE_DESTINATION>    <EDGE_LABEL>    [INDEX]
```

**Note**: the items in each line should also be separated by a tab character `\t`. For example,  an edge $1 \xrightarrow{X_3} 2$ is denoted by 

```
1    2    X_i    3
```

Type `cflr -help` for more help information about the options.


```
cflr -c <GRAMMAR> [OPTIONS]
```

`cflr -c <GRAMMAR>` will invoke the built-in grammar compiler to generate a specialized analyzer source file (by default `cflranalyzer.cpp`) from the given grammar, and then compile it to an executable `cflranalyzer`. The `<GRAMMAR>` file name should end with `.cfg`.


## Test Suit

`./test` collects some test cases, with two grammars for alias analysis analysis and value-flow analysis, `aa.cfg` and `vf.cfg`, and some test graphs, `*-aa.dig` and `*-vf.dig`.


## Project Structure

```
./
|--src                  # source files
|  |--include           # header files
|  |  |--CFLGrammar     # CFL-reachability grammar
|  |  |--CFLGraph       # CFL-reachability graph
|  |  |--CFLRSolver     # CFL-reachability solver
|  |  |--Util           # Utility methods
|  |  `--CFGCompiler    # Grammar compiler interfaces
|  |--lib               # library files
|  |  |--Util           # Utilities implementation
|  |  |--CFLGrammar     # Grammar implementation
|  |  |--CFLGraph       # Graph implementation
|  |  |--CFLRSolver     # Solver implementation
|  |  `--CFGCompiler    # Grammar compiler implementation
|  `--bin               # sources of executables (e.g., cflr, cflra template)
|--test                 # test suite
|--setup.sh             # installation script
`--README.md            # readme
```



