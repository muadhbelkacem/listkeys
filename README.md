# listkeys

A lightweight C utility to explore and list keys in a JSON file.

## Features
- **Interactive Mode**: Browse JSON nodes and their keys through a CLI menu.
- **Non-interactive Mode**: Quickly fetch keys for a specific path.
- **Colorized Output**: ANSI color support for enhanced readability.
- **Efficient**: Uses the [jsmn](https://github.com/zserge/jsmn) parser for fast, low-memory footprint parsing.

## Building

To build the project, ensure you have `gcc` and `make` installed, then run:

```bash
make
```

The executable will be generated at `build/listkeys`.

## Usage

### Interactive Mode
Run the tool with just the JSON file path to enter interactive mode:

```bash
./build/listkeys examples/app.json
```

### Non-interactive Mode
To list keys for a specific JSON path:

```bash
./build/listkeys examples/app.json root.nest.users[0]
```

### Path Syntax
- `root`: The top-level object.
- `root.key`: A key within the root object.
- `root.array[0]`: The first element of an array.

## Installation

To install the binary to `/usr/local/bin`:

```bash
sudo make install
```

To uninstall:

```bash
sudo make uninstall
```
#