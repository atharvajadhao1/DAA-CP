// main.cpp
// --------
// Plagiarism Detection using String Algorithms (DAA Mini Project)
//
// Pure command-line tool -- no GUI. Run it, enter two file names, pick an
// algorithm, and it prints matching phrases, similarity %, characters
// compared, and execution time.
//
// Build:  g++ -std=c++17 -O2 -o plagiarism_detector main.cpp utils.cpp kmp.cpp rabin_karp.cpp lcs.cpp
// Run:    ./plagiarism_detector

#include <iostream>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>

#include "utils.h"
#include "kmp.h"
#include "rabin_karp.h"
#include "lcs.h"

// Trim leading/trailing whitespace so accidental spaces (common when
// typing or pasting into the console) don't cause "file not found" errors.
static std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

struct Document {
    std::string text1, text2;
    std::vector<std::string> sentences1, sentences2;
    std::vector<std::string> words1, words2;
    int64_t totalChars;
};

static void printReport(const std::string &algoName,
                         const std::vector<std::string> &matchedItems,
                         double similarity,
                         int64_t charsCompared,
                         double elapsedSeconds,
                         const std::string &extra = "") {
    std::cout << "\n----------------------------------------\n";
    std::cout << "Algorithm: " << algoName << "\n";
    std::cout << "----------------------------------------\n";
    std::cout << "Matching phrases: " << matchedItems.size() << "\n";
    printf("Similarity: %.1f%%\n", similarity);
    std::cout << "Characters compared: " << charsCompared << "\n";
    if (!extra.empty()) {
        std::cout << extra << "\n";
    }
    std::cout << "Execution Time: " << formatMs(elapsedSeconds) << "\n";
    std::cout << "----------------------------------------\n";

    if (!matchedItems.empty()) {
        size_t showCount = std::min<size_t>(5, matchedItems.size());
        std::cout << "\nSample matched phrases (showing up to 5 of "
                  << matchedItems.size() << "):\n";
        for (size_t i = 0; i < showCount; i++) {
            std::string snippet = matchedItems[i];
            if (snippet.size() > 80) {
                snippet = snippet.substr(0, 77) + "...";
            }
            std::cout << "  " << (i + 1) << ". " << snippet << "\n";
        }
    }
    std::cout << std::endl;
}

static void runKMP(const Document &doc) {
    auto start = std::chrono::high_resolution_clock::now();
    auto result = kmpFindMatchingSentences(doc.sentences1, doc.text2);
    std::vector<std::string> matched = result.first;
    int64_t charsCompared = result.second;
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();

    double similarity = doc.sentences1.empty()
        ? 0.0
        : (static_cast<double>(matched.size()) / doc.sentences1.size() * 100.0);

    printReport("KMP", matched, similarity, charsCompared, elapsed);
}

static void runRabinKarp(const Document &doc) {
    auto start = std::chrono::high_resolution_clock::now();
    auto result = rabinKarpFindMatchingSentences(doc.sentences1, doc.text2);
    std::vector<std::string> matched = result.first;
    int64_t charsCompared = result.second;
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();

    double similarity = doc.sentences1.empty()
        ? 0.0
        : (static_cast<double>(matched.size()) / doc.sentences1.size() * 100.0);

    printReport("Rabin-Karp", matched, similarity, charsCompared, elapsed);
}

static void runLCS(const Document &doc) {
    auto start = std::chrono::high_resolution_clock::now();
    LcsResult result = lcsSimilarity(doc.words1, doc.words2);
    int lcsLength = std::get<0>(result);
    std::vector<std::string> phrases = std::get<1>(result);
    double similarity = std::get<2>(result);
    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();

    std::string extra = "LCS Length (words): " + std::to_string(lcsLength);
    printReport("LCS (Dynamic Programming)", phrases, similarity, doc.totalChars, elapsed, extra);
}

static Document loadDocuments(const std::string &file1, const std::string &file2) {
    Document doc;
    std::string raw1 = readFile(file1);
    std::string raw2 = readFile(file2);

    doc.text1 = cleanText(raw1);
    doc.text2 = cleanText(raw2);

    doc.sentences1 = splitSentences(raw1);
    doc.sentences2 = splitSentences(raw2);

    doc.words1 = splitWords(raw1);
    doc.words2 = splitWords(raw2);

    doc.totalChars = static_cast<int64_t>(doc.text1.size()) + static_cast<int64_t>(doc.text2.size());

    return doc;
}

static void compareAll(const Document &doc) {
    std::cout << "\n========== RUNNING ALL ALGORITHMS FOR COMPARISON ==========\n";
    runKMP(doc);
    runRabinKarp(doc);
    runLCS(doc);
}

int main() {
    std::cout << "==================================================\n";
    std::cout << " PLAGIARISM DETECTION USING STRING ALGORITHMS\n";
    std::cout << " (DAA Mini Project - C++)\n";
    std::cout << "==================================================\n";

    std::string file1, file2;
    std::cout << "Enter file 1 (e.g. assignment1.txt): ";
    std::getline(std::cin, file1);
    file1 = trim(file1);
    std::cout << "Enter file 2 (e.g. assignment2.txt): ";
    std::getline(std::cin, file2);
    file2 = trim(file2);

    Document doc;
    try {
        doc = loadDocuments(file1, file2);
    } catch (const std::exception &e) {
        std::cerr << "\nError: " << e.what() << std::endl;
        return 1;
    }

    if (doc.sentences1.empty()) {
        std::cerr << "\nDocument 1 has no detectable sentences. Check the file content.\n";
        return 1;
    }

    std::cout << "\nChoose algorithm:\n";
    std::cout << "1. KMP\n";
    std::cout << "2. Rabin-Karp\n";
    std::cout << "3. LCS (Dynamic Programming)\n";
    std::cout << "4. Compare all three\n";
    std::cout << "Enter choice (1-4): ";

    std::string choice;
    std::getline(std::cin, choice);
    choice = trim(choice);

    if (choice == "1") {
        runKMP(doc);
    } else if (choice == "2") {
        runRabinKarp(doc);
    } else if (choice == "3") {
        runLCS(doc);
    } else if (choice == "4") {
        compareAll(doc);
    } else {
        std::cerr << "Invalid choice. Please run the program again and enter 1-4.\n";
        return 1;
    }

    return 0;
}
