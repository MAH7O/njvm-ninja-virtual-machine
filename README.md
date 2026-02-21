## Ninja Virtual Machine (NJVM)

Implementation of the **Ninja Virtual Machine** for the university course *Konzepte systemnaher Programmierung*.  
The VM executes Ninja bytecode, uses a configurable stack and heap, and integrates a custom **big integer library** with a copying garbage collector.

### Features

- **Stack‑based virtual machine**: executes Ninja instruction set (arithmetic, control flow, global/local variables, function calls).
- **Big integer support**: all arithmetic is done via the provided `bigint` library (Knuth‑style multiple‑precision integers).
- **Heap with copying garbage collector**: object model with primitive and reference types, semi‑space copying GC.
- **Configurable resources**: stack size and heap size can be chosen at runtime via command‑line flags.

### Project Layout

- `src/njvm.c` – main VM implementation, instruction dispatch, stack/heap management, garbage collector, integration with `bigint`.
- `bigint/` – external multiple‑precision integer library (provided by the course), with its own `README` and `Makefile`s.
- `mknjvm` – build script that compiles `njvm` and links it against the `bigint` library.

### Prerequisites

- **C compiler**: `gcc` (C99 compatible).
- **Make**: for building the `bigint` library.
- A POSIX‑like shell to run `mknjvm` (e.g. Linux, macOS, or WSL / Git Bash on Windows).

### Building

Run the build script once (it builds the `bigint` library if needed, then compiles NJVM):

```bash
./mknjvm
```

The executable `njvm` is created in the same directory as `mknjvm`.

### Usage

Build (once or after code changes), then run with a Ninja bytecode file:

```bash
./mknjvm
./njvm <binary.bin>
```

`<binary.bin>` is the path to your compiled Ninja bytecode (e.g. `program.njbf`).

Optional flags (sizes in KB):

- `--stack <kbytes>` – VM stack size
- `--heap <kbytes>` – VM heap size

```bash
./njvm --stack 128 --heap 16384 <binary.bin>
```

On start and exit the VM prints `Ninja Virtual Machine started` and `Ninja Virtual Machine stopped`.

### Implementation Notes

- **Object representation**: all heap objects are represented via `ObjRef` with a size field and payload; the most‑significant bit of `size` marks primitive vs. composite objects.
- **Garbage collector**: semi‑space copying collector with two halves of the heap; live objects reachable from
  - the operand stack,
  - the static data area (`sda`),
  - the VM return value (`rv`),
  - and the `bigint` processor registers (`bip`)
  are relocated into the target half.
- **Bigint integration**: the functions `newPrimObject` and `getPrimObjectDataPointer` are provided to the `bigint` library so that big integers are allocated inside the VM heap and participate in garbage collection.
