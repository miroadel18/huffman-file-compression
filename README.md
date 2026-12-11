# Huffman File Compression

*A command-line tool in C++ that compresses and decompresses any file with Huffman coding, built from scratch: my own frequency table, priority queue and Huffman tree, with no libraries beyond the C standard library.*

```
$ ./huffman -c image.bmp image.bmp.ece2103
Progress: 100.0% | ETA: 0.0 sec
Compression is completed

$ ./huffman -d image.bmp.ece2103 restored.bmp
Progress: 100.0% | ETA: 0.0 sec
Decompression completed
```

A 75 MB bitmap image shrinks to **22.6 MB (30% of its size)** in under a second,
and comes back **byte-for-byte identical**.

A data structures course project.

---

## Results

Measured on an Apple M-series Mac, default 8 KB buffer. Every file was decompressed
again and compared with the original: all identical. Also tested: 300 small random text files,
an empty file, a one-byte file, a file of one repeated letter, and random binary data.

| File | Original | Compressed | Size after | Compress | Decompress |
|---|---:|---:|---:|---:|---:|
| Bitmap image (`.bmp`) | 75.0 MB | 22.6 MB | **30.2%** | 0.6 s | 0.6 s |
| English word list (`.txt`) | 2.49 MB | 1.36 MB | **54.6%** | < 0.1 s | < 0.1 s |
| This project's source code (`.cpp`) | 20.2 KB | 12.6 KB | **62.6%** | < 0.1 s | < 0.1 s |
| A PNG picture (already compressed) | 304 KB | 304 KB | 100.0% | < 0.1 s | < 0.1 s |

Huffman coding wins most when some bytes are far more common than others: an image
with large areas of the same colour, or text where `e` and spaces appear all the time.
Files that are already compressed (PNG, JPG, ZIP, MP3) have no such patterns left to exploit,
so they stay the same size.

---

## How it works

Huffman coding gives **short bit codes to common bytes and longer codes to rare ones**.
Instead of every byte taking 8 bits, a byte that appears constantly might take 2 or 3.

**Compressing** (`-c`)

1. **Count**: read the file in chunks and count how often each of the 256 possible byte values appears (`FrequencyTable`).
2. **Build the tree**: put one leaf per byte in a priority queue sorted by frequency, then repeatedly take out the two rarest nodes and join them under a new parent, until one node is left: the root of the Huffman tree (`PriorityQueue`, `HuffmanNode`, `buildHuffmantree`).
3. **Make the codes**: walk the tree from the root. Going left adds a `0` and going right a `1`, so every leaf gets its own code, and no code is the start of another (`binarycodes`).
4. **Write**: save the frequency table at the start of the output file (256 × 4 bytes = 1 KB), then each input byte as its code, packed bit by bit into bytes (`compression`).

**Decompressing** (`-d`)

1. Read the frequency table back and rebuild **exactly the same tree**.
2. Read the file one bit at a time: `0` steps left, `1` steps right. On reaching a leaf, write out its byte and jump back to the root (`decompression`).

Both directions show a **live progress percentage and an estimated time remaining**.

---

## Build and run

The whole program is one file, `Huffman file compression/Main.cpp`, with no dependencies.

**macOS / Linux**

```bash
clang++ -std=c++17 -O2 -o huffman "Huffman file compression/Main.cpp"
```

(or `g++` instead of `clang++`)

**Windows**: open `Huffman file compression.sln` in Visual Studio and build. The program then runs from the command line.

**Usage**

| Option | What it does | Example |
|---|---|---|
| `-c <input> <output>` | compress a file | `./huffman -c notes.txt notes.txt.ece2103` |
| `-d <input> <output>` | decompress it again | `./huffman -d notes.txt.ece2103 restored.txt` |
| `-b <size>` | read and write in chunks of this many bytes (default 8192) | `./huffman -b 65536 -c big.bmp big.bmp.ece2103` |

The output name is up to you. `.ece2103` is just the extension used in the course.

---

## Code structure

| Part | What it does |
|---|---|
| `class FrequencyTable` | counts each byte in the file, reading in buffered chunks, with progress and ETA |
| `class HuffmanNode` | a node of the tree: a leaf holds a byte and its count; an inner node joins two children |
| `class PriorityQueue` | my own sorted linked list: insert in order, pop the smallest |
| `buildHuffmantree()` | joins the two rarest nodes again and again until one tree is left |
| `binarycodes()` | recursive walk of the tree that builds each byte's code |
| `compression()` | writes the frequency table, then the packed bits |
| `readbits()` / `decompression()` | read the bits back one at a time and walk the tree to decode |
| `main()` | reads the `-c`, `-d` and `-b` options |

Concepts used: classes and constructors/destructors, dynamic memory (`new` / `delete`)
with cleanup to avoid leaks, linked lists, binary trees, recursion, a priority queue,
bit manipulation, buffered binary file I/O, and command-line arguments.

---

## Known limitations

- Every compressed file carries a 1 KB frequency table, so **very small files get bigger**, and files that are already compressed (PNG, JPG, ZIP) don't get any smaller.
- The output name is not added automatically: you choose it, extension included.

