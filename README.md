# BPE Tokenizer

A simple Byte Pair Encoding (BPE) tokenizer implemented in C++.

## Build

```bash
g++ main.cpp -o bpe
```

## Usage

```bash
./bpe
```

The program reads from `corpus.txt`, trains on it (50 merges), saves the model to `bpe_model.txt`, then loads the model to demonstrate encoding/decoding.

## Files

- `main.cpp` - Implementation
- `corpus.txt` - Training data
- `shake.txt` - Sample text (Shakespeare)
- `bpe_model.txt` - Saved model (generated)
- `bpe` - Compiled binary (generated)