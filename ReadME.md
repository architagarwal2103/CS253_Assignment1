# Word Frequency Analyzer

A C++ command-line tool for efficiently processing large text files and querying word frequency data. Built with buffered file I/O, versioned index management, and an object-oriented query system.

**Author:** Archit Agarwal (240171)

---

## Overview

The analyzer reads text files in fixed-size chunks (avoiding full file loads into memory), builds per-file word frequency indexes, and supports three query types: single word lookup, top-K frequency ranking, and cross-version difference comparison.

---

## Building

```bash
g++ -O2 -std=c++17 -o analyzer analyzer.cpp
```

---

## Usage

```bash
./analyzer [options]
```

### Flags

| Flag | Description |
|------|-------------|
| `--file <path>` | Input file (single-file queries) |
| `--version <label>` | Version label for `--file` |
| `--file1 <path>` | First input file (diff queries) |
| `--version1 <label>` | Version label for `--file1` |
| `--file2 <path>` | Second input file (diff queries) |
| `--version2 <label>` | Version label for `--file2` |
| `--query <type>` | Query type: `word`, `top`, or `diff` |
| `--word <word>` | Word to look up |
| `--top <k>` | Number of top results (used with `top` query) |
| `--buffer <kb>` | Buffer size in KB — default `512`, range `256–1024` |

---

## Query Types

### `word` — Count occurrences of a specific word

Lookup is case-insensitive — `DEVOPs`, `DEVOPS`, and `devops` all return the same count.

```bash
./analyzer --file test_logs.txt --version v1 --buffer 256 --query word --word error
```

```
Version: v1
Word error count 605079
Buffer 256 KB
Execution time 1.3381 s
```

```bash
./analyzer --file test_logs.txt --version v1 --buffer 256 --query word --word DEVOPs
```

```
Version: v1
Word devops count 1209558
Buffer 256 KB
Execution time 1.32716 s
```

---

### `top` — Get the K most frequent words

```bash
./analyzer --file test_logs.txt --version v1 --buffer 256 --query top --top 10
```

```
Version: v1
devops 1209558
debug 605150
error 605079
info 604266
warning 604149
orderservice 484437
paymentservice 484078
authservice 483842
searchservice 483162
userservice 483125
Buffer 256 KB
Execution time 1.3356 s
```

---

### `diff` — Compare word frequency across two file versions

Difference is reported as `count(v2) − count(v1)`. A negative value means the word appears less in v2.

```bash
./analyzer --file1 test_logs.txt --version1 v1 --file2 verbose_logs.txt --version2 v2 --buffer 256 --query diff --word error
```

```
Version1: v1
Version2: v2
Difference -495377
Buffer 256 KB
Execution time 2.93487 s
```

```bash
./analyzer --file1 test_logs.txt --version1 v1 --file2 verbose_logs.txt --version2 v2 --buffer 256 --query diff --word request
```

```
Version1: v1
Version2: v2
Difference -247648
Buffer 256 KB
Execution time 2.92132 s
```

---

## Architecture

The program is organized into six classes, each with a single responsibility:

| Class | Role |
|-------|------|
| `Tokenizer` | Lowercases and strips non-alphanumeric characters from words |
| `WordIndex` | Stores word→count map; supports `addWord`, `getCount`, `topK` |
| `BufferedFileReader` | Reads the file in fixed-size chunks; handles partial words across chunk boundaries using a `leftover` string |
| `VersionManager` | Maps version labels to their `WordIndex` instances |
| `QueryProcessor` | Abstract base class for runtime polymorphism across query types |
| `WordQuery` / `TopKQuery` / `DiffQuery` | Concrete query implementations |

### File Processing

Large files are processed without being fully loaded into memory:

1. A buffer of `bufferKB × 1024` bytes is allocated
2. Each chunk is read with `ifstream::read()`
3. Any partial word at the end of a chunk is held in `leftover` and prepended to the next chunk
4. Words are extracted character-by-character, cleaned via `Tokenizer`, and added to `WordIndex`

### Word Normalization

Words are normalized before indexing and querying — `Hello`, `HELLO!`, and `hello` are all counted as `hello`. Only alphanumeric characters are retained.

---

## Performance

Execution time is measured using `std::chrono::high_resolution_clock` and printed with every query. The `--buffer` flag can be tuned to trade memory for I/O efficiency — larger buffers reduce the number of `read()` calls on large files.

Buffer size must be between **256 KB and 1024 KB** (inclusive); values outside this range will produce an error.

---

## Error Handling

All errors are caught and printed to stdout:

| Cause | Message |
|-------|---------|
| File cannot be opened | `Error: File open failed` |
| Unknown `--query` value | `Error: Unknown query` |
| Version label not found | `Error: Version not found` |
| Buffer out of range | `Error: Invalid buffer size` |