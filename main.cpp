#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
#include <map>
#include <utility>
#include <algorithm>

class BPETokenizer {
private:
    std::map<std::pair<int, int>, int> merges;
    int vocab_size;

    // Helper functions (Private)
    std::vector<int> stringToByte(const std::string &text);
    std::map<std::pair<int, int>, int> getStats(const std::vector<int> &ids);
    std::pair<int, int> find_max(const std::map<std::pair<int, int>, int> &stats);
    std::vector<int> merge(const std::vector<int> &ids, std::pair<int, int> pair, int idx);
    std::vector<std::pair<int, int>> sorted_merges;
    std::string decode_token(int id);
    std::map<int, std::pair<int, int>> vocab;

public:
    BPETokenizer();
    void train(const std::string &text, int num_merges);
    std::vector<int> encode(const std::string &text);
    std::string decode(const std::vector<int> &ids);
    void saveModel(const std::string& filename);
    void loadModel(const std::string& filename);
};

std::string readFile(const std::string &filename)
{
    std::ifstream inputFile(filename);

    if (!inputFile.is_open())
        std::cerr << "Error opening the file.\n";
    // std::string file_contents(begin_it, end_it);
    std::string file_content(
        (std::istreambuf_iterator<char>(inputFile)), // begin iterator, attaches to and starts reading char from inputFile stream
        std::istreambuf_iterator<char>()             // default constructed iterator act as end-of-stream iterator.
    );

    return file_content;
}

// Constructor
BPETokenizer::BPETokenizer() {
    vocab_size = 256;
}

// Train Logic
void BPETokenizer::train(const std::string &text, int num_merges) {
    std::vector<int> tokens = stringToByte(text);

    for (int i = 0; i < num_merges; ++i) {
        std::map<std::pair<int, int>, int> stats = getStats(tokens);
        
        if (stats.empty()) break;

        std::pair<int, int> best_pair = find_max(stats);
        
        merges[best_pair] = vocab_size;
        sorted_merges.push_back(best_pair);

        vocab[vocab_size] = best_pair;

        std::cout << "Step " << i + 1 << ": Merging ("
                  << best_pair.first << ", " << best_pair.second
                  << ") -> " << vocab_size << "\n";

        tokens = merge(tokens, best_pair, vocab_size);
        vocab_size++;
    }
}


std::vector<int> BPETokenizer::stringToByte(const std::string &text) {
    std::vector<int> bytes;
    bytes.reserve(text.size());
    for (unsigned char c : text)
        bytes.push_back(c);
    return bytes;
}

std::map<std::pair<int, int>, int> BPETokenizer::getStats(const std::vector<int> &ids) {
    std::map<std::pair<int, int>, int> stats;
    int n = ids.size();
    for (int i = 0; i < n - 1; i++)
        stats[{ids[i], ids[i + 1]}]++;
    return stats;
}

std::pair<int, int> BPETokenizer::find_max(const std::map<std::pair<int, int>, int> &stats) {
    auto best_pair_it = std::max_element(stats.begin(), stats.end(),
        [](const auto &a, const auto &b) {
            return a.second < b.second;
        });
    return best_pair_it->first;
}

std::vector<int> BPETokenizer::merge(const std::vector<int> &ids, std::pair<int, int> pair, int idx) {
    std::vector<int> newMerge;
    newMerge.reserve(ids.size());
    int i = 0;
    while (i < ids.size()) {
        if (i >= ids.size() - 1) {
            newMerge.push_back(ids[i]);
            i++;
            continue;
        }
        if (ids[i] == pair.first && ids[i + 1] == pair.second) {
            newMerge.push_back(idx);
            i += 2;
        } else {
            newMerge.push_back(ids[i]);
            i++;
        }
    }
    return newMerge;
}

std::vector<int> BPETokenizer::encode(const std::string& text) {
    std::vector<int> tokens = stringToByte(text);
    for(int i=0;i<sorted_merges.size();i++)
    {
        std::pair<int, int> pair_to_merge = sorted_merges[i];
        int new_id = 256 + i;

        tokens = merge(tokens, pair_to_merge, new_id);
    }

    return tokens;
}

std::string BPETokenizer::decode_token(int id) {
    // Base Case: If ID is a raw byte (0-255), return it as a character
    if (id < 256) {
        return std::string(1, (char)id);
    }
    
    // Recursive Step: Look up what pair made this ID
    if (vocab.find(id) != vocab.end()) {
        std::pair<int, int> pair = vocab[id];
        // Recursively decode the left and right children
        return decode_token(pair.first) + decode_token(pair.second);
    }
    
    return "";
}

std::string BPETokenizer::decode(const std::vector<int> &ids) {
    std::string decoded_text = "";
    for (int id : ids) {
        decoded_text += decode_token(id);
    }
    return decoded_text;
}

void BPETokenizer::saveModel(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error saving model to " << filename << "\n";
        return;
    }

    // Format: "LeftID RightID" on each line
    for (const auto& pair : sorted_merges) {
        file << pair.first << " " << pair.second << "\n";
    }
    
    file.close();
    std::cout << "Model saved to " << filename << "\n";
}

void BPETokenizer::loadModel(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error loading model from " << filename << "\n";
        return;
    }

    // Clear current state
    merges.clear();
    sorted_merges.clear();
    vocab.clear();
    vocab_size = 256; // Reset to base

    int left, right;
    // Read pair by pair from the file
    while (file >> left >> right) {
        std::pair<int, int> pair = {left, right};

        // Reconstruct the state
        sorted_merges.push_back(pair);
        merges[pair] = vocab_size;
        vocab[vocab_size] = pair;
        
        vocab_size++;
    }

    file.close();
    std::cout << "Model loaded. Vocab size: " << vocab_size << "\n";
}

int main() {
    std::string fileName = "corpus.txt";
    std::string content = readFile(fileName);

    // --- Scenario 1: Training and Saving ---
    {
        std::cout << "--- 1. Training & Saving ---\n";
        BPETokenizer trainer;
        trainer.train(content, 50);
        trainer.saveModel("bpe_model.txt");
    } // 'trainer' dies here (scope ends)

    // --- Scenario 2: Loading and Using (No Training!) ---
    {
        std::cout << "\n--- 2. Loading & Using ---\n";
        BPETokenizer loader;
        loader.loadModel("bpe_model.txt"); // Load the rules

        std::string test_text = "hello world";
        std::vector<int> encoded = loader.encode(test_text);
        
        std::cout << "Encoded IDs: ";
        for(int id : encoded) std::cout << id << " ";
        std::cout << "\n";

        std::string decoded = loader.decode(encoded);
        std::cout << "Decoded: " << decoded << "\n";
        
        if (test_text == decoded) std::cout << "SUCCESS: Persistence works!\n";
    }

    return 0;
}