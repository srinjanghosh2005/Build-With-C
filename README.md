# Build With C

A curiosity-driven collection of C projects, each built from scratch to see how
far raw C can go. Everything is implemented directly against the C standard
library and the operating system's sockets/assembly, with no third-party
dependencies.

## Projects

### Bitmap (`Bitmap/`)
A compact bitmap (bitset) implementation.
- `mkbmp(bits)` allocates and zeroes a bitmap.
- `setbit(bmp, bitno, val)` / `getbit(bmp, bitno)` set and read individual bits
  by byte index and bit position.
- `zero(dst, size)` is a hand-written memset.

### Huffman Trees (`Huffman Trees/`)
The beginnings of a Huffman coding data structure built around a tagged union
(`union u_tree`) that can hold either a `leaf` (a byte and its frequency) or a
`node` (a frequency plus left/right children and an `up` parent pointer).
- `mkleaf(c)` / `mknode(left, right)` construct nodes.
- `conn(parent, isleft, child)` links a child and sets its parent pointer.
- `show(tree)` pretty-prints a node or leaf and its relationships.

### Memory Allocator (`Memory Allocator/`)
A from-scratch heap allocator (`alloc`/`destroy`/`show`) that manages its own
memory instead of relying on `malloc`.
- A static 1 GiB heap (`HEAP_SIZE`) carved into blocks.
- Each block has a `header` encoding its size and an "allocated" bit in a single
  `uint32_t`.
- `alloc` does first-fit search, splits large free blocks, and `destroy`
  zero-fills and coalesces adjacent free blocks.
- `show()` dumps the current block map.
- `heap.asm` / `hip64bitasm.asm` are NASM x86 (32- and 64-bit) variants that
  define a heap memory region in a `.heap` section.

### Ping (`Ping/`)
A raw-socket ICMP `ping` implementation.
- Builds ICMP echo requests and full IPv4 packets by hand, with Internet
  checksum computation.
- Sends 5 echoes and reports a success rate.
- Cross-platform: Winsock on Windows, POSIX sockets elsewhere.
- Requires a raw socket, i.e. elevated privileges (Administrator on Windows,
  `root`/`CAP_NET_RAW` on Unix-like systems).

### TCP Server (`TCP Server/`)
A small reusable TCP server library with a per-connection callback.
- `tcpserver(port, callback)` creates, binds, and listens on a port and returns a
  `server` handle with `ok()`, `err()`, and `listen()` methods.
- Each accepted `connection` exposes `send`/`recv` wrappers over the socket.
- Handles connections in a child process on POSIX (`fork`) and serially on
  Windows.
- The bundled `main` listens on port `8585` with a simple greeting handler.
- Cross-platform, linking Winsock (`-lws2_32`) on Windows.

### Crypto Currency (`Crypto Currency/`)
A multi-file project ("jonascoin") exploring the arithmetic and networking
foundation for a cryptocurrency.
- `include/project.h` holds shared types, including a very wide
  `_BitInt(4192)` type and `word` arithmetic type plus common macros.
- `crypto.c` implements basic arithmetic helpers (`add_`, `sub_`, `mul_`,
  `div_`, `sqr_`, `exp_`).
- `network.c` is currently a placeholder for the networking layer.
- `jonascoin.c` is the entry point.

## Building

Each project has its own `Makefile`. Enter a project directory and run `make`:

```sh
cd "Memory Allocator" && make
cd "TCP Server" && make
cd "Ping" && make
cd "Huffman Trees" && make
cd "Crypto Currency" && make
cd "Bitmap" && make
```

Use `make clean` to remove build artifacts.

### Requirements
- A C compiler (GCC/Clang; the workspace is configured for MSYS2 UCRT64 GCC).
- C23/C11 support depending on the project (`-std=c23` in several Makefiles).
- On Windows, Winsock (`-lws2_32`) is linked automatically for the networking
  projects.
- Raw-socket privileges for `Ping`.
