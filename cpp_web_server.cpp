#define _USE_MATH_DEFINES
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <set>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <ctime>
#include <regex>
#include <cmath>
#include <numeric>
#include <queue>
#include <stack>
#include <bitset>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <atomic>
#include <future>
#include <chrono>
#include <random>
#include <complex>
#include <limits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <tuple>
#define _USE_MATH_DEFINES
#include <cmath>
#include <iomanip>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <direct.h>
#pragma comment(lib, "ws2_32.lib")
#define mkdir(path, mode) _mkdir(path)
#define SOCKET_TYPE SOCKET
#define CLOSE_SOCKET closesocket
#else
#include <dirent.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#define SOCKET_TYPE int
#define CLOSE_SOCKET close
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#endif

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#else
#define POPEN popen
#define PCLOSE pclose
#endif

using namespace std;
using namespace std::chrono;

class BloomFilter
{
    static const int BLOOM_SIZE = 1 << 20; // 1M bits
    vector<uint64_t> bits;
    int numHashes;

    uint64_t hash_fn(const string &key, int seed) const
    {
        uint64_t h = seed * 2654435761ULL;
        for (char c : key)
        {
            h ^= (uint64_t)c;
            h *= 1099511628211ULL;
            h ^= h >> 33;
        }
        return h % BLOOM_SIZE;
    }

public:
    BloomFilter(int k = 7) : numHashes(k), bits(BLOOM_SIZE / 64 + 1, 0) {}

    void clear() { fill(bits.begin(), bits.end(), 0); }

    void insert(const string &key)
    {
        for (int i = 0; i < numHashes; i++)
        {
            uint64_t pos = hash_fn(key, i + 1);
            bits[pos / 64] |= (1ULL << (pos % 64));
        }
    }

    bool mightExist(const string &key) const
    {
        for (int i = 0; i < numHashes; i++)
        {
            uint64_t pos = hash_fn(key, i + 1);
            if (!(bits[pos / 64] & (1ULL << (pos % 64))))
                return false;
        }
        return true;
    }

    double falsePositiveRate(int n) const
    {
        double k = numHashes, m = BLOOM_SIZE;
        return pow(1.0 - exp(-k * n / m), k);
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 2: TRIE (Prefix Tree)  (Algorithm #3)
//  O(L) insert/search where L = word length. Used for autocomplete.
// ═══════════════════════════════════════════════════════════════
struct TrieNode
{
    unordered_map<char, TrieNode *> children;
    bool isEnd = false;
    int frequency = 0;
    string word; // stored at leaf for fast retrieval

    ~TrieNode()
    {
        for (auto &p : children)
            delete p.second;
    }
};

class Trie
{
    TrieNode *root;

public:
    Trie() : root(new TrieNode()) {}
    ~Trie() { delete root; }
    void clear()
    {
        delete root;
        root = new TrieNode();
    }

    void insert(const string &word, int freq = 1)
    {
        TrieNode *cur = root;
        for (char c : word)
        {
            if (!cur->children.count(c))
                cur->children[c] = new TrieNode();
            cur = cur->children[c];
        }
        cur->isEnd = true;
        cur->word = word;
        cur->frequency += freq;
    }

    // DFS to collect all words with given prefix
    void dfsCollect(TrieNode *node, vector<pair<string, int>> &results)
    {
        if (!node)
            return;
        if (node->isEnd)
            results.push_back({node->word, node->frequency});
        for (auto &entry : node->children)
            dfsCollect(entry.second, results);
    }

    vector<pair<string, int>> suggest(const string &prefix, int limit = 8)
    {
        TrieNode *cur = root;
        for (char c : prefix)
        {
            if (!cur->children.count(c))
                return {};
            cur = cur->children[c];
        }
        vector<pair<string, int>> results;
        dfsCollect(cur, results);
        sort(results.begin(), results.end(),
             [](auto &a, auto &b)
             { return a.second > b.second; });
        if ((int)results.size() > limit)
            results.resize(limit);
        return results;
    }

    bool search(const string &word)
    {
        TrieNode *cur = root;
        for (char c : word)
        {
            if (!cur->children.count(c))
                return false;
            cur = cur->children[c];
        }
        return cur->isEnd;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 3: RADIX TREE / COMPRESSED TRIE  (Algorithm #4)
//  Memory-efficient: collapses chains of single-child nodes.
// ═══════════════════════════════════════════════════════════════
struct RadixNode
{
    unordered_map<char, pair<string, RadixNode *>> children; // edge label + child
    bool isEnd = false;
    int frequency = 0;

    ~RadixNode()
    {
        for (auto &p : children)
            delete p.second.second;
    }
};

class RadixTree
{
    RadixNode *root;

    int commonPrefixLen(const string &a, const string &b)
    {
        int len = min(a.size(), b.size()), i = 0;
        while (i < len && a[i] == b[i])
            i++;
        return i;
    }

public:
    RadixTree() : root(new RadixNode()) {}
    ~RadixTree() { delete root; }
    void clear()
    {
        delete root;
        root = new RadixNode();
    }

    void insert(const string &word, int freq = 1)
    {
        RadixNode *cur = root;
        string remaining = word;
        while (!remaining.empty())
        {
            char first = remaining[0];
            if (!cur->children.count(first))
            {
                cur->children[first] = {remaining, new RadixNode()};
                cur->children[first].second->isEnd = true;
                cur->children[first].second->frequency = freq;
                return;
            }
            pair<string, RadixNode *> &edge = cur->children[first];
            string &edgeLabel = edge.first;
            RadixNode *child = edge.second;
            int cp = commonPrefixLen(remaining, edgeLabel);
            if (cp == (int)edgeLabel.size())
            {
                remaining = remaining.substr(cp);
                cur = child;
            }
            else
            {
                // Split
                string shared = edgeLabel.substr(0, cp);
                string oldSuffix = edgeLabel.substr(cp);
                string newSuffix = remaining.substr(cp);

                RadixNode *splitNode = new RadixNode();
                splitNode->children[oldSuffix[0]] = {oldSuffix, child};

                if (!newSuffix.empty())
                {
                    RadixNode *newLeaf = new RadixNode();
                    newLeaf->isEnd = true;
                    newLeaf->frequency = freq;
                    splitNode->children[newSuffix[0]] = {newSuffix, newLeaf};
                }
                else
                {
                    splitNode->isEnd = true;
                    splitNode->frequency = freq;
                }
                edgeLabel = shared;
                cur->children[first].second = splitNode;
                return;
            }
        }
        cur->isEnd = true;
        cur->frequency += freq;
    }

    bool startsWith(const string &prefix)
    {
        RadixNode *cur = root;
        string rem = prefix;
        while (!rem.empty())
        {
            char first = rem[0];
            if (!cur->children.count(first))
                return false;
            pair<string, RadixNode *> &edge = cur->children[first];
            string &edgeLabel = edge.first;
            RadixNode *child = edge.second;
            int cp = commonPrefixLen(rem, edgeLabel);
            if (cp == (int)rem.size())
                return true;
            if (cp < (int)edgeLabel.size())
                return false;
            rem = rem.substr(cp);
            cur = child;
        }
        return true;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 4: LRU CACHE  (Algorithm #8)
//  Hash Map + Doubly Linked List = O(1) get/put
// ═══════════════════════════════════════════════════════════════
template <typename K, typename V>
class LRUCache
{
    struct Node
    {
        K key;
        V val;
        Node *prev, *next;
        Node(K k, V v) : key(k), val(v), prev(nullptr), next(nullptr) {}
    };

    int capacity;
    unordered_map<K, Node *> cache;
    Node *head, *tail;

    void remove(Node *node)
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }
    void insertFront(Node *node)
    {
        node->next = head->next;
        node->prev = head;
        head->next->prev = node;
        head->next = node;
    }

public:
    LRUCache(int cap) : capacity(cap)
    {
        head = new Node(K{}, V{});
        tail = new Node(K{}, V{});
        head->next = tail;
        tail->prev = head;
    }
    ~LRUCache()
    {
        Node *cur = head;
        while (cur)
        {
            Node *nx = cur->next;
            delete cur;
            cur = nx;
        }
    }

    bool get(const K &key, V &out)
    {
        if (!cache.count(key))
            return false;
        Node *node = cache[key];
        remove(node);
        insertFront(node);
        out = node->val;
        return true;
    }

    void put(const K &key, const V &val)
    {
        if (cache.count(key))
        {
            cache[key]->val = val;
            remove(cache[key]);
            insertFront(cache[key]);
        }
        else
        {
            if ((int)cache.size() >= capacity)
            {
                Node *lru = tail->prev;
                remove(lru);
                cache.erase(lru->key);
                delete lru;
            }
            Node *node = new Node(key, val);
            cache[key] = node;
            insertFront(node);
        }
    }

    bool exists(const K &key)
    {
        return cache.count(key) > 0;
    }

    int size()
    {
        return cache.size();
    }

    void clear()
    {
        Node *cur = head->next;
        while (cur != tail)
        {
            Node *next = cur->next;
            delete cur;
            cur = next;
        }
        head->next = tail;
        tail->prev = head;
        cache.clear();
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 5: B+ TREE  (Algorithm #10)
//  Disk-friendly balanced tree for scalable index storage.
//  Order-4 B+ Tree (3 keys, 4 children max per node)
// ═══════════════════════════════════════════════════════════════
const int BPLUS_ORDER = 4;

struct BPlusNode
{
    bool isLeaf;
    vector<string> keys;
    vector<BPlusNode *> children;
    vector<vector<int>> docIds; // leaf: posting list per key
    BPlusNode *next;            // leaf chain

    BPlusNode(bool leaf = false) : isLeaf(leaf), next(nullptr) {}
};

class BPlusTree
{
    BPlusNode *root;
    int order;

    BPlusNode *findLeaf(const string &key)
    {
        BPlusNode *cur = root;
        while (!cur->isLeaf)
        {
            int i = 0;
            while (i < (int)cur->keys.size() && key >= cur->keys[i])
                i++;
            cur = cur->children[i];
        }
        return cur;
    }

    void insertIntoLeaf(BPlusNode *leaf, const string &key, int docId)
    {
        int pos = lower_bound(leaf->keys.begin(), leaf->keys.end(), key) - leaf->keys.begin();
        if (pos < (int)leaf->keys.size() && leaf->keys[pos] == key)
        {
            if (find(leaf->docIds[pos].begin(), leaf->docIds[pos].end(), docId) == leaf->docIds[pos].end())
                leaf->docIds[pos].push_back(docId);
        }
        else
        {
            leaf->keys.insert(leaf->keys.begin() + pos, key);
            leaf->docIds.insert(leaf->docIds.begin() + pos, {docId});
        }
    }

    void splitAndInsert(BPlusNode *leaf, const string &key, int docId)
    {
        insertIntoLeaf(leaf, key, docId);
        if ((int)leaf->keys.size() < order)
            return;
        // Simple split — production B+ tree would propagate up; here truncate for demo
        int mid = order / 2;
        BPlusNode *newLeaf = new BPlusNode(true);
        newLeaf->keys = vector<string>(leaf->keys.begin() + mid, leaf->keys.end());
        newLeaf->docIds = vector<vector<int>>(leaf->docIds.begin() + mid, leaf->docIds.end());
        leaf->keys.resize(mid);
        leaf->docIds.resize(mid);
        newLeaf->next = leaf->next;
        leaf->next = newLeaf;
    }

public:
    BPlusTree(int ord = BPLUS_ORDER) : order(ord)
    {
        root = new BPlusNode(true);
    }

    void clear()
    {
        BPlusNode *current = root;
        while (current)
        {
            BPlusNode *next = current->next;
            delete current;
            current = next;
        }
        root = new BPlusNode(true);
    }

    void insert(const string &key, int docId)
    {
        BPlusNode *leaf = findLeaf(key);
        splitAndInsert(leaf, key, docId);
    }

    vector<int> search(const string &key)
    {
        BPlusNode *leaf = findLeaf(key);
        int pos = lower_bound(leaf->keys.begin(), leaf->keys.end(), key) - leaf->keys.begin();
        if (pos < (int)leaf->keys.size() && leaf->keys[pos] == key)
            return leaf->docIds[pos];
        return {};
    }

    // Range scan using leaf chain
    vector<pair<string, vector<int>>> rangeQuery(const string &from, const string &to)
    {
        BPlusNode *leaf = findLeaf(from);
        vector<pair<string, vector<int>>> result;
        while (leaf)
        {
            for (int i = 0; i < (int)leaf->keys.size(); i++)
            {
                if (leaf->keys[i] >= from && leaf->keys[i] <= to)
                    result.push_back({leaf->keys[i], leaf->docIds[i]});
                else if (leaf->keys[i] > to)
                    return result;
            }
            leaf = leaf->next;
        }
        return result;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 6: FENWICK TREE (Binary Indexed Tree)  (Algorithm #11)
//  Range frequency queries in O(log n)
// ═══════════════════════════════════════════════════════════════
class FenwickTree
{
    vector<int> tree;
    int n;

public:
    FenwickTree(int sz) : n(sz), tree(sz + 1, 0) {}

    void update(int i, int delta = 1)
    {
        for (++i; i <= n; i += i & (-i))
            tree[i] += delta;
    }

    int query(int i)
    { // prefix sum [0..i]
        int sum = 0;
        for (++i; i > 0; i -= i & (-i))
            sum += tree[i];
        return sum;
    }

    int rangeQuery(int l, int r)
    { // [l..r]
        return l == 0 ? query(r) : query(r) - query(l - 1);
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 7: DELTA / VARIABLE-BYTE ENCODING  (Algorithm #16)
//  Compresses sorted posting lists significantly.
// ═══════════════════════════════════════════════════════════════
class VByteEncoding
{
public:
    static vector<uint8_t> encode(const vector<int> &ids)
    {
        vector<uint8_t> encoded;
        int prev = 0;
        for (int id : ids)
        {
            int delta = id - prev;
            prev = id;
            while (delta >= 128)
            {
                encoded.push_back((delta & 0x7F) | 0x80);
                delta >>= 7;
            }
            encoded.push_back(delta & 0x7F);
        }
        return encoded;
    }

    static vector<int> decode(const vector<uint8_t> &data)
    {
        vector<int> ids;
        int prev = 0, val = 0, shift = 0;
        for (uint8_t b : data)
        {
            val |= (b & 0x7F) << shift;
            if (!(b & 0x80))
            {
                prev += val;
                ids.push_back(prev);
                val = 0;
                shift = 0;
            }
            else
                shift += 7;
        }
        return ids;
    }

    static double compressionRatio(const vector<int> &ids)
    {
        auto enc = encode(ids);
        double original = ids.size() * 4.0;
        double compressed = enc.size();
        return compressed > 0 ? original / compressed : 1.0;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 8: QUANTUM-INSPIRED ALGORITHMS  (Algorithms #17, #18, #19)
//
//  8a. Grover's Algorithm Simulation — O(√N) unstructured search
//      Uses quantum amplitude amplification on a simulated register.
//
//  8b. Quantum Probability Ranking — documents ranked using quantum
//      interference of TF-IDF and cosine similarity amplitudes.
//
//  8c. Quantum Walk on Graphs — PageRank via quantum evolution on
//      the document link graph (coined discrete-time quantum walk).
// ═══════════════════════════════════════════════════════════════

// Complex number amplitudes for quantum states
using Amplitude = complex<double>;
using QuantumState = vector<Amplitude>;

class QuantumSearchEngine
{
public:
    // --- Grover's Algorithm Simulation ---
    // Searches N items for target using √N oracle calls.
    // Returns the index of the most likely match + iteration trace.
    struct GroverResult
    {
        int foundIndex;
        double probability;
        int iterations;
        vector<double> amplitudeHistory;
        string explanation;
    };

    static GroverResult groverSearch(const vector<double> &scores, int targetIdx = -1)
    {
        int N = scores.size();
        if (N == 0)
            return {-1, 0, 0, {}, "Empty dataset"};

        // Find the oracle target: highest score document
        if (targetIdx < 0)
        {
            targetIdx = max_element(scores.begin(), scores.end()) - scores.begin();
        }

        // Initialize uniform superposition |s⟩ = (1/√N) Σ|i⟩
        QuantumState state(N, Amplitude(1.0 / sqrt(N), 0));

        int optIter = max(1, (int)(M_PI / 4.0 * sqrt((double)N)));
        vector<double> ampHist;

        for (int iter = 0; iter < optIter; iter++)
        {
            // Oracle: flip phase of target state
            state[targetIdx] *= Amplitude(-1, 0);

            // Diffusion operator: 2|s⟩⟨s| - I
            Amplitude mean = Amplitude(0);
            for (auto &a : state)
                mean += a;
            mean /= Amplitude(N);

            for (auto &a : state)
                a = Amplitude(2) * mean - a;

            double prob = norm(state[targetIdx]);
            ampHist.push_back(prob);
        }

        double foundProb = norm(state[targetIdx]);

        // Reorder by quantum amplitude
        vector<pair<int, double>> ranked;
        for (int i = 0; i < N; i++)
            ranked.push_back({i, norm(state[i])});
        sort(ranked.begin(), ranked.end(), [](auto &a, auto &b)
             { return a.second > b.second; });

        ostringstream expl;
        expl << "Grover ran " << optIter << " iterations on " << N
             << " docs. Target amplified from " << fixed << setprecision(4)
             << (1.0 / N) << " to " << foundProb
             << " (speedup: O(√" << N << ")=" << optIter << " vs O(" << N << "))";

        return {targetIdx, foundProb, optIter, ampHist, expl.str()};
    }

    // --- Quantum Probability Ranking ---
    // Documents are represented as quantum vectors in Hilbert space.
    // Ranking via quantum interference between query and document amplitudes.
    struct QuantumRankResult
    {
        vector<pair<int, double>> rankedDocs; // {docId, quantum_score}
        string explanation;
    };

    static QuantumRankResult quantumRank(
        const vector<double> &tfidfScores,
        const vector<double> &cosineScores,
        const vector<double> &bm25Scores)
    {
        int N = tfidfScores.size();
        vector<pair<int, double>> results;

        // Normalize each score vector to unit sphere (quantum state normalization)
        auto normalize = [](vector<double> v) -> vector<double>
        {
            double norm = sqrt(inner_product(v.begin(), v.end(), v.begin(), 0.0));
            if (norm > 0)
                for (auto &x : v)
                    x /= norm;
            return v;
        };

        auto nTF = normalize(tfidfScores);
        auto nCos = normalize(cosineScores);
        auto nBM = normalize(bm25Scores);

        for (int i = 0; i < N; i++)
        {
            // Quantum superposition: |doc⟩ = α|tfidf⟩ + β|cosine⟩ + γ|bm25⟩
            // Phase angles derived from document position (quantum interference)
            double phi = 2.0 * M_PI * i / max(N, 1);
            Amplitude aTF(nTF[i] * cos(0), nTF[i] * sin(0));
            Amplitude aCos(nCos[i] * cos(phi / 3), nCos[i] * sin(phi / 3));
            Amplitude aBM(nBM[i] * cos(2 * phi / 3), nBM[i] * sin(2 * phi / 3));

            // Interference: combine amplitudes
            Amplitude combined = aTF + aCos + aBM;
            double quantumScore = norm(combined); // |amplitude|²

            results.push_back({i, quantumScore});
        }

        sort(results.begin(), results.end(), [](auto &a, auto &b)
             { return a.second > b.second; });

        return {results, "Quantum vector space model with interference of TF-IDF, Cosine, BM25 amplitudes"};
    }

    // --- Quantum Walk on Graphs (for PageRank enhancement) ---
    // Discrete-time quantum walk on the document graph.
    // Returns quantum stationary distribution as enhanced PageRank.
    struct QuantumWalkResult
    {
        vector<double> quantumPageRank;
        string explanation;
    };

    static QuantumWalkResult quantumWalk(
        const vector<vector<double>> &adjMatrix, int steps = 5)
    {
        int N = adjMatrix.size();
        if (N == 0)
            return {{}, "Empty graph"};

        // Initialize: uniform superposition over all nodes
        vector<double> state(N, 1.0 / N);

        // Grover coin + shift operator (simplified coined quantum walk)
        for (int step = 0; step < steps; step++)
        {
            vector<double> newState(N, 0);
            for (int i = 0; i < N; i++)
            {
                double degree = 0;
                for (int j = 0; j < N; j++)
                    degree += adjMatrix[i][j];
                if (degree == 0)
                {
                    newState[i] += state[i];
                    continue;
                }

                // Grover diffusion coin: 2|d⟩⟨d| - I
                for (int j = 0; j < N; j++)
                {
                    if (adjMatrix[i][j] > 0)
                    {
                        double w = adjMatrix[i][j] / degree;
                        newState[j] += (2.0 * w - (i == j ? 1 : 0)) * state[i];
                    }
                }
            }
            // Normalize
            double total = 0;
            for (auto x : newState)
                total += x * x;
            total = sqrt(total);
            if (total > 0)
                for (auto &x : newState)
                    x /= total;
            state = newState;
        }

        // Convert amplitudes² to probabilities
        double sum = 0;
        for (auto &x : state)
        {
            x = x * x;
            sum += x;
        }
        if (sum > 0)
            for (auto &x : state)
                x /= sum;

        return {state, "Quantum walk on document graph (" + to_string(steps) + " steps, Grover coin)"};
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 9: POST-QUANTUM CRYPTOGRAPHIC HASH (CRYSTALS-inspired)
//  Lattice-based polynomial hashing for zero-knowledge query proofs.
//  This is a simulation/demonstration — not NIST-certified for production.
// ═══════════════════════════════════════════════════════════════
class PostQuantumCrypto
{
    static const int Q = 3329; // CRYSTALS-Kyber modulus
    static const int N_POLY = 256;

    static int modQ(long long x)
    {
        return ((x % Q) + Q) % Q;
    }

    // NTT-style polynomial multiplication mod Q (simplified)
    static vector<int> polyMul(const vector<int> &a, const vector<int> &b)
    {
        int n = a.size();
        vector<int> result(n, 0);
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                result[(i + j) % n] = modQ(result[(i + j) % n] + (long long)a[i] * b[j]);
        return result;
    }

public:
    // Lattice-based hash of a query string → deterministic polynomial ring element
    static string hashQuery(const string &query)
    {
        vector<int> poly(16, 0);
        for (int i = 0; i < (int)query.size(); i++)
        {
            int coeff = (int)query[i];
            poly[i % 16] = modQ(poly[i % 16] + coeff * (i + 1) * 31337);
        }

        // Fold through polynomial multiplication
        vector<int> key = {1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 377, 610, 987, 1597};
        auto product = polyMul(poly, key);

        ostringstream oss;
        oss << hex;
        for (int i = 0; i < 8; i++)
            oss << setw(4) << setfill('0') << (product[i] & 0xFFFF);
        return oss.str();
    }

    // Zero-Knowledge Proof: prove you searched for a term without revealing it
    // Returns a commitment hash + proof token (ZKP simulation)
    static pair<string, string> zkpCommit(const string &query, const string &nonce)
    {
        string commitment = hashQuery(query + nonce);
        // Proof: hash of commitment + secret blinding factor
        string blindingFactor = hashQuery(nonce + query + "BLIND");
        string proof = hashQuery(commitment + blindingFactor);
        return {commitment, proof};
    }

    static bool zkpVerify(const string &commitment, const string &proof, const string &query, const string &nonce)
    {
        pair<string, string> expected = zkpCommit(query, nonce);
        return commitment == expected.first && proof == expected.second;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 10: GRAPH + PAGERANK  (Algorithms #12, #13)
// ═══════════════════════════════════════════════════════════════
class DisjointSetUnion
{
    vector<int> parent;
    vector<int> rank;

public:
    explicit DisjointSetUnion(int n) : parent(n), rank(n, 0) { iota(parent.begin(), parent.end(), 0); }
    int find(int x) { return parent[x] == x ? x : parent[x] = find(parent[x]); }
    bool unite(int a, int b)
    {
        a = find(a);
        b = find(b);
        if (a == b)
            return false;
        if (rank[a] < rank[b])
            swap(a, b);
        parent[b] = a;
        if (rank[a] == rank[b])
            rank[a]++;
        return true;
    }
};

class DocumentGraph
{
    int numDocs;
    vector<vector<pair<int, double>>> adjacencyList;
    vector<double> pageRankScores;

public:
    struct Edge
    {
        int from;
        int to;
        double weight;
    };

    DocumentGraph(int n) : numDocs(n), adjacencyList(n) {}

    // Build graph: docs sharing keywords get edges
    void buildFromSharedTerms(const vector<unordered_set<string>> &docTerms)
    {
        unordered_map<uint64_t, int> sharedCounts;
        unordered_map<string, vector<int>> termDocuments;
        for (int docId = 0; docId < numDocs; docId++)
        {
            for (const auto &term : docTerms[docId])
                termDocuments[term].push_back(docId);
        }
        for (const auto &entry : termDocuments)
        {
            const vector<int> &ids = entry.second;
            for (size_t i = 0; i < ids.size(); i++)
            {
                for (size_t j = i + 1; j < ids.size(); j++)
                {
                    uint64_t key = (uint64_t)(uint32_t)ids[i] << 32 | (uint32_t)ids[j];
                    sharedCounts[key]++;
                }
            }
        }
        for (const auto &entry : sharedCounts)
            if (entry.second > 2)
            {
                int from = (int)(entry.first >> 32);
                int to = (int)(entry.first & 0xFFFFFFFFu);
                double weight = log(1 + entry.second);
                adjacencyList[from].push_back({to, weight});
                adjacencyList[to].push_back({from, weight});
            }
    }

    // Classic PageRank: iterative power method
    void computePageRank(double damping = 0.85, int maxIter = 50)
    {
        if (numDocs == 0)
        {
            pageRankScores.clear();
            return;
        }
        pageRankScores.assign(numDocs, 1.0 / numDocs);
        vector<double> newRank(numDocs);
        vector<double> outWeights(numDocs, 0.0);
        for (int i = 0; i < numDocs; i++)
            for (const auto &edge : adjacencyList[i])
                outWeights[i] += edge.second;

        for (int iter = 0; iter < maxIter; iter++)
        {
            fill(newRank.begin(), newRank.end(), (1.0 - damping) / numDocs);
            for (int from = 0; from < numDocs; from++)
            {
                if (outWeights[from] <= 0)
                    continue;
                for (const auto &edge : adjacencyList[from])
                    newRank[edge.first] += damping * pageRankScores[from] * edge.second / outWeights[from];
            }
            double diff = 0;
            for (int i = 0; i < numDocs; i++)
            {
                diff += fabs(newRank[i] - pageRankScores[i]);
            }
            pageRankScores = newRank;
            if (diff < 1e-6)
                break;
        }
    }

    vector<double> personalizedPageRank(const vector<double> &seed, double damping = 0.85,
                                        int maxIter = 50) const
    {
        if (numDocs == 0)
            return {};
        vector<double> teleport(numDocs, 0.0);
        double seedSum = accumulate(seed.begin(), seed.end(), 0.0);
        if (seedSum > 0)
            for (int i = 0; i < numDocs; i++)
                teleport[i] = seed[i] / seedSum;
        else
            for (int i = 0; i < numDocs; i++)
                teleport[i] = 1.0 / numDocs;

        vector<double> rank = teleport, next(numDocs, 0.0), outWeights(numDocs, 0.0);
        for (int i = 0; i < numDocs; i++)
            for (const auto &edge : adjacencyList[i])
                outWeights[i] += edge.second;
        for (int iter = 0; iter < maxIter; iter++)
        {
            for (int i = 0; i < numDocs; i++)
                next[i] = (1.0 - damping) * teleport[i];
            for (int from = 0; from < numDocs; from++)
            {
                if (outWeights[from] <= 0)
                    continue;
                for (const auto &edge : adjacencyList[from])
                    next[edge.first] += damping * rank[from] * edge.second / outWeights[from];
            }
            double diff = 0;
            for (int i = 0; i < numDocs; i++)
                diff += fabs(next[i] - rank[i]);
            rank = next;
            if (diff < 1e-6)
                break;
        }
        return rank;
    }

    double getPageRank(int docId) const
    {
        if (docId < 0 || docId >= numDocs)
            return 0;
        return pageRankScores[docId];
    }

    double edgeWeight(int from, int to) const
    {
        if (from < 0 || from >= numDocs || to < 0 || to >= numDocs)
            return 0.0;
        for (const auto &edge : adjacencyList[from])
            if (edge.first == to)
                return edge.second;
        return 0.0;
    }

    vector<Edge> minimumSpanningForest() const
    {
        vector<Edge> edges;
        for (int from = 0; from < numDocs; from++)
            for (const auto &edge : adjacencyList[from])
                if (from < edge.first)
                    edges.push_back({from, edge.first, edge.second});
        sort(edges.begin(), edges.end(), [](const Edge &a, const Edge &b)
             { return 1.0 / (a.weight + 0.01) < 1.0 / (b.weight + 0.01); });

        DisjointSetUnion dsu(numDocs);
        vector<Edge> forest;
        for (const auto &edge : edges)
        {
            if (dsu.unite(edge.from, edge.to))
                forest.push_back(edge);
        }
        return forest;
    }

    pair<vector<int>, double> shortestPath(int source, int target) const
    {
        if (source < 0 || source >= numDocs || target < 0 || target >= numDocs)
            return {{}, numeric_limits<double>::infinity()};
        const double infinity = numeric_limits<double>::infinity();
        vector<double> distance(numDocs, infinity);
        vector<int> previous(numDocs, -1);
        priority_queue<pair<double, int>, vector<pair<double, int>>, greater<pair<double, int>>> queue;
        distance[source] = 0;
        queue.push({0, source});
        while (!queue.empty())
        {
            auto current = queue.top();
            queue.pop();
            double cost = current.first;
            int node = current.second;
            if (cost != distance[node])
                continue;
            if (node == target)
                break;
            for (const auto &edge : adjacencyList[node])
            {
                double candidate = cost + 1.0 / (edge.second + 0.01);
                if (candidate < distance[edge.first])
                {
                    distance[edge.first] = candidate;
                    previous[edge.first] = node;
                    queue.push({candidate, edge.first});
                }
            }
        }
        if (!isfinite(distance[target]))
            return {{}, infinity};
        vector<int> path;
        for (int at = target; at != -1; at = previous[at])
            path.push_back(at);
        reverse(path.begin(), path.end());
        return {path, distance[target]};
    }

    const vector<vector<pair<int, double>>> &getAdjacencyList() const { return adjacencyList; }
    int size() const { return numDocs; }
};

class HuffmanCoding
{
public:
    struct EncodedContent
    {
        vector<uint8_t> bytes;
        size_t bitCount = 0;
    };

private:
    struct Node
    {
        uint64_t frequency;
        int symbol;
        Node *left;
        Node *right;
        Node(uint64_t f, int s, Node *l = nullptr, Node *r = nullptr)
            : frequency(f), symbol(s), left(l), right(r) {}
    };
    struct NodeCompare
    {
        bool operator()(const Node *a, const Node *b) const { return a->frequency > b->frequency; }
    };
    Node *root = nullptr;
    unordered_map<unsigned char, string> codes;

    void release(Node *node)
    {
        if (!node)
            return;
        release(node->left);
        release(node->right);
        delete node;
    }
    void buildCodes(Node *node, const string &prefix)
    {
        if (!node)
            return;
        if (node->symbol >= 0)
        {
            codes[(unsigned char)node->symbol] = prefix.empty() ? "0" : prefix;
            return;
        }
        buildCodes(node->left, prefix + "0");
        buildCodes(node->right, prefix + "1");
    }

public:
    ~HuffmanCoding() { release(root); }

    void build(const vector<string> &documents)
    {
        release(root);
        root = nullptr;
        codes.clear();
        uint64_t frequency[256] = {};
        for (const auto &document : documents)
            for (unsigned char c : document)
                frequency[c]++;
        priority_queue<Node *, vector<Node *>, NodeCompare> queue;
        for (int i = 0; i < 256; i++)
            if (frequency[i])
                queue.push(new Node(frequency[i], i));
        if (queue.empty())
            return;
        while (queue.size() > 1)
        {
            Node *left = queue.top();
            queue.pop();
            Node *right = queue.top();
            queue.pop();
            queue.push(new Node(left->frequency + right->frequency, -1, left, right));
        }
        root = queue.top();
        buildCodes(root, "");
    }

    EncodedContent encode(const string &text) const
    {
        EncodedContent encoded;
        uint8_t current = 0;
        int used = 0;
        for (unsigned char c : text)
        {
            auto found = codes.find(c);
            if (found == codes.end())
                continue;
            for (char bit : found->second)
            {
                current = (uint8_t)((current << 1) | (bit == '1'));
                encoded.bitCount++;
                if (++used == 8)
                {
                    encoded.bytes.push_back(current);
                    current = 0;
                    used = 0;
                }
            }
        }
        if (used)
        {
            current <<= (8 - used);
            encoded.bytes.push_back(current);
        }
        return encoded;
    }

    string decode(const EncodedContent &encoded) const
    {
        string decoded;
        if (!root || encoded.bitCount == 0)
            return decoded;
        if (root->symbol >= 0)
        {
            decoded.assign(encoded.bitCount, (char)root->symbol);
            return decoded;
        }
        Node *current = root;
        for (size_t i = 0; i < encoded.bitCount; i++)
        {
            bool bit = (encoded.bytes[i / 8] >> (7 - (i % 8))) & 1;
            current = bit ? current->right : current->left;
            if (current->symbol >= 0)
            {
                decoded.push_back((char)current->symbol);
                current = root;
            }
        }
        return decoded;
    }
};

class OptimalBST
{
    vector<string> keys;
    vector<vector<int>> roots;
    double expectedCost = 0;

public:
    void build(vector<pair<string, double>> frequencies)
    {
        keys.clear();
        roots.clear();
        expectedCost = 0;
        sort(frequencies.begin(), frequencies.end(), [](const auto &a, const auto &b)
             { return a.second > b.second; });
        if (frequencies.size() > 50)
            frequencies.resize(50);
        sort(frequencies.begin(), frequencies.end(), [](const auto &a, const auto &b)
             { return a.first < b.first; });
        for (const auto &entry : frequencies)
            keys.push_back(entry.first);

        int n = (int)keys.size();
        if (!n)
            return;
        vector<double> probability(n + 1, 0.0), prefix(n + 1, 0.0);
        double total = 0;
        for (const auto &entry : frequencies)
            total += entry.second;
        for (int i = 1; i <= n; i++)
        {
            probability[i] = total > 0 ? frequencies[i - 1].second / total : 1.0 / n;
            prefix[i] = prefix[i - 1] + probability[i];
        }

        vector<vector<double>> cost(n + 2, vector<double>(n + 1, 0.0));
        roots.assign(n + 2, vector<int>(n + 1, 0));
        for (int length = 1; length <= n; length++)
        {
            for (int left = 1; left + length - 1 <= n; left++)
            {
                int right = left + length - 1;
                cost[left][right] = numeric_limits<double>::infinity();
                double weight = prefix[right] - prefix[left - 1];
                for (int root = left; root <= right; root++)
                {
                    double candidate = cost[left][root - 1] + cost[root + 1][right] + weight;
                    if (candidate < cost[left][right])
                    {
                        cost[left][right] = candidate;
                        roots[left][right] = root;
                    }
                }
            }
        }
        expectedCost = cost[1][n];
    }

    bool contains(const string &key) const
    {
        int left = 1, right = (int)keys.size();
        while (left <= right)
        {
            int root = roots[left][right];
            if (root == 0)
                return false;
            if (keys[root - 1] == key)
                return true;
            if (key < keys[root - 1])
                right = root - 1;
            else
                left = root + 1;
        }
        return false;
    }

    double getExpectedCost() const { return expectedCost; }
    size_t size() const { return keys.size(); }
};

class MaxFlow
{
public:
    struct Result
    {
        double value;
        vector<int> sourceSide;
    };

    static Result edmondsKarp(const vector<vector<double>> &capacity, int source, int sink)
    {
        int n = (int)capacity.size();
        vector<vector<double>> residual = capacity;
        vector<vector<int>> neighbors(n);
        for (int from = 0; from < n; from++)
            for (int to = 0; to < n; to++)
                if (from < to && (capacity[from][to] > 0 || capacity[to][from] > 0))
                {
                    neighbors[from].push_back(to);
                    neighbors[to].push_back(from);
                }
        double flow = 0;
        while (source >= 0 && sink >= 0 && source < n && sink < n && source != sink)
        {
            vector<int> parent(n, -1);
            queue<int> pending;
            parent[source] = source;
            pending.push(source);
            while (!pending.empty() && parent[sink] == -1)
            {
                int from = pending.front();
                pending.pop();
                for (int to : neighbors[from])
                    if (parent[to] == -1 && residual[from][to] > 1e-12)
                    {
                        parent[to] = from;
                        pending.push(to);
                    }
            }
            if (parent[sink] == -1)
                break;
            double augment = numeric_limits<double>::infinity();
            for (int at = sink; at != source; at = parent[at])
                augment = min(augment, residual[parent[at]][at]);
            for (int at = sink; at != source; at = parent[at])
            {
                residual[parent[at]][at] -= augment;
                residual[at][parent[at]] += augment;
            }
            flow += augment;
        }
        vector<int> sourceSide;
        vector<bool> seen(n, false);
        if (source >= 0 && source < n)
        {
            queue<int> pending;
            pending.push(source);
            seen[source] = true;
            while (!pending.empty())
            {
                int from = pending.front();
                pending.pop();
                sourceSide.push_back(from);
                for (int to : neighbors[from])
                    if (!seen[to] && residual[from][to] > 1e-12)
                    {
                        seen[to] = true;
                        pending.push(to);
                    }
            }
        }
        return {flow, sourceSide};
    }

    static vector<int> approximateVertexCover(const vector<vector<double>> &capacity)
    {
        int n = (int)capacity.size();
        vector<pair<int, int>> edges;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                if (capacity[i][j] > 0)
                    edges.push_back({i, j});
        vector<bool> selected(n, false);
        vector<int> cover;
        for (const auto &edge : edges)
        {
            int a = edge.first, b = edge.second;
            if (selected[a] || selected[b])
                continue;
            cover.push_back(a);
            cover.push_back(b);
            selected[a] = true;
            selected[b] = true;
        }
        return cover;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 10b: BIPARTITE MATCHING / EXACT VERTEX COVER
// ═══════════════════════════════════════════════════════════════
class HopcroftKarp
{
public:
    struct Result
    {
        int matching = 0;
        vector<int> termToDoc;
        vector<int> docToTerm;
        vector<int> unmatchedTerms;
    };

    // Kuhn-style DFS layered by Hopcroft-Karp BFS: O(E * sqrt(V)).
    static Result solve(int leftCount, int rightCount, const vector<vector<int>> &adj)
    {
        Result result;
        result.termToDoc.assign(leftCount, -1);
        result.docToTerm.assign(rightCount, -1);
        vector<int> pairU(leftCount, -1), pairV(rightCount, -1), dist(leftCount);

        auto bfs = [&]() -> bool
        {
            queue<int> q;
            bool found = false;
            for (int u = 0; u < leftCount; u++)
            {
                if (pairU[u] == -1)
                {
                    dist[u] = 0;
                    q.push(u);
                }
                else
                    dist[u] = -1;
            }
            while (!q.empty())
            {
                int u = q.front();
                q.pop();
                for (int v : adj[u])
                {
                    int next = pairV[v];
                    if (next == -1)
                        found = true;
                    else if (dist[next] == -1)
                    {
                        dist[next] = dist[u] + 1;
                        q.push(next);
                    }
                }
            }
            return found;
        };

        function<bool(int)> dfs = [&](int u) -> bool
        {
            for (int v : adj[u])
            {
                int next = pairV[v];
                if (next == -1 || (dist[next] == dist[u] + 1 && dfs(next)))
                {
                    pairU[u] = v;
                    pairV[v] = u;
                    return true;
                }
            }
            dist[u] = -1;
            return false;
        };

        while (bfs())
            for (int u = 0; u < leftCount; u++)
                if (pairU[u] == -1)
                    dfs(u);

        result.termToDoc = pairU;
        result.docToTerm = pairV;
        for (int u = 0; u < leftCount; u++)
        {
            if (pairU[u] == -1)
                result.unmatchedTerms.push_back(u);
            else
                result.matching++;
        }
        return result;
    }
};

class ExactVertexCover
{
public:
    struct Result
    {
        bool solved = false;
        vector<int> cover;
        long long nodes = 0;
        int initialSize = 0;
    };

    // Branch-and-bound vertex cover for small graphs (n <= 32).
    // initialCover supplies a valid upper bound; the search proves or improves it.
    static Result solve(const vector<uint32_t> &adjMask, const vector<int> &initialCover,
                        long long maxNodes = 200000)
    {
        Result out;
        int n = (int)adjMask.size();
        out.initialSize = (int)initialCover.size();
        if (n == 0)
        {
            out.solved = true;
            return out;
        }
        uint32_t full = (n == 32) ? UINT32_MAX : ((1u << n) - 1u);
        bool hasEdge = false;
        for (uint32_t mask : adjMask)
            if (mask)
            {
                hasEdge = true;
                break;
            }
        if (!hasEdge)
        {
            out.solved = true;
            return out;
        }

        uint32_t bestMask = 0;
        int best = n + 1;
        if (!initialCover.empty())
        {
            best = (int)initialCover.size();
            for (int v : initialCover)
                if (v >= 0 && v < n)
                    bestMask |= (1u << v);
        }
        else
        {
            best = n;
            bestMask = full;
        }

        long long nodes = 0;
        bool aborted = false;

        auto matchingLowerBound = [&](uint32_t unchosen) -> int
        {
            int matches = 0;
            uint32_t used = 0;
            for (int i = 0; i < n; i++)
            {
                if (!((unchosen >> i) & 1u) || ((used >> i) & 1u))
                    continue;
                uint32_t candidates = adjMask[i] & unchosen & ~used & ~(1u << i);
                if (!candidates)
                    continue;
                int j = __builtin_ctz(candidates);
                used |= (1u << i) | (1u << j);
                matches++;
            }
            return matches;
        };

        function<void(uint32_t, int)> search = [&](uint32_t chosen, int depth)
        {
            if (aborted)
                return;
            if (++nodes > maxNodes)
            {
                aborted = true;
                return;
            }
            if (depth >= best)
                return;
            uint32_t unchosen = full & ~chosen;
            int eu = -1, ev = -1;
            for (int i = 0; i < n && eu == -1; i++)
            {
                if (!((unchosen >> i) & 1u))
                    continue;
                for (int j = i + 1; j < n; j++)
                {
                    if (((unchosen >> j) & 1u) && ((adjMask[i] >> j) & 1u))
                    {
                        eu = i;
                        ev = j;
                        break;
                    }
                }
            }
            if (eu == -1)
            {
                if (depth < best)
                {
                    best = depth;
                    bestMask = chosen;
                }
                return;
            }
            int bound = matchingLowerBound(unchosen);
            if (depth + bound >= best)
                return;
            search(chosen | (1u << eu), depth + 1);
            if (!aborted)
                search(chosen | (1u << ev), depth + 1);
        };

        search(0, 0);
        out.nodes = nodes;
        out.solved = !aborted;
        for (int i = 0; i < n; i++)
            if ((bestMask >> i) & 1u)
                out.cover.push_back(i);
        if (out.cover.empty() && best == n)
            for (int i = 0; i < n; i++)
                out.cover.push_back(i);
        return out;
    }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 10c: MINHASH + LSH NEAR-DUPLICATE DETECTION
// ═══════════════════════════════════════════════════════════════
class MinHashLSH
{
    static const int NUM_HASHES = 64;
    static const int BANDS = 16;
    static const int ROWS = NUM_HASHES / BANDS;
    static const size_t SHINGLE_SIZE = 5;

    static uint64_t splitmix64(uint64_t x)
    {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    static uint64_t hashString(const string &s)
    {
        uint64_t h = 1469598103934665603ULL;
        for (unsigned char c : s)
        {
            h ^= c;
            h *= 1099511628211ULL;
        }
        return h;
    }

    vector<uint64_t> seeds;
    vector<vector<uint64_t>> signatures;
    vector<unordered_set<uint64_t>> docShingles;
    unordered_set<uint64_t> candidatePairs;
    int docs = 0;

    uint64_t hashShingle(const vector<string> &tokens, size_t start, size_t width) const
    {
        uint64_t h = 1469598103934665603ULL;
        for (size_t i = 0; i < width; i++)
        {
            uint64_t tokenHash = hashString(tokens[start + i]);
            h ^= tokenHash + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
            h *= 1099511628211ULL;
        }
        return h;
    }

    double jaccard(int a, int b) const
    {
        const auto &A = docShingles[a];
        const auto &B = docShingles[b];
        if (A.empty() && B.empty())
            return 1.0;
        if (A.empty() || B.empty())
            return 0.0;
        size_t intersection = 0;
        const auto &small = A.size() <= B.size() ? A : B;
        const auto &large = A.size() <= B.size() ? B : A;
        for (uint64_t h : small)
            if (large.count(h))
                intersection++;
        size_t uni = A.size() + B.size() - intersection;
        return uni ? (double)intersection / uni : 0.0;
    }

public:
    struct NearPair
    {
        int a;
        int b;
        double similarity;
    };

    MinHashLSH()
    {
        seeds.reserve(NUM_HASHES);
        for (int i = 0; i < NUM_HASHES; i++)
            seeds.push_back(splitmix64(0x6a09e667f3bcc909ULL ^ (uint64_t)i));
    }

    void build(const vector<vector<string>> &docTokens)
    {
        docs = (int)docTokens.size();
        signatures.assign(docs, vector<uint64_t>(NUM_HASHES, UINT64_MAX));
        docShingles.assign(docs, {});
        candidatePairs.clear();

        for (int d = 0; d < docs; d++)
        {
            const auto &tokens = docTokens[d];
            if (tokens.empty())
                continue;
            size_t width = tokens.size() >= SHINGLE_SIZE ? SHINGLE_SIZE : 1;
            unordered_set<uint64_t> shingles;
            for (size_t start = 0; start + width <= tokens.size(); start++)
                shingles.insert(hashShingle(tokens, start, width));
            docShingles[d] = move(shingles);
            for (uint64_t h : docShingles[d])
                for (int i = 0; i < NUM_HASHES; i++)
                    signatures[d][i] = min(signatures[d][i], splitmix64(h ^ seeds[i]));
        }

        unordered_map<uint64_t, vector<int>> buckets;
        buckets.reserve(docs * BANDS);
        for (int d = 0; d < docs; d++)
        {
            if (docShingles[d].empty())
                continue;
            for (int band = 0; band < BANDS; band++)
            {
                uint64_t key = 0x9e3779b97f4a7c15ULL * (uint64_t)(band + 1);
                for (int row = 0; row < ROWS; row++)
                    key ^= splitmix64(signatures[d][band * ROWS + row] + row * 0xbf58476d1ce4e5b9ULL);
                buckets[key].push_back(d);
            }
        }
        for (const auto &entry : buckets)
        {
            const auto &ids = entry.second;
            for (size_t i = 0; i < ids.size(); i++)
                for (size_t j = i + 1; j < ids.size(); j++)
                {
                    int a = min(ids[i], ids[j]), b = max(ids[i], ids[j]);
                    candidatePairs.insert((uint64_t)a * (uint64_t)docs + (uint64_t)b);
                }
        }
    }

    vector<NearPair> nearDuplicates(double threshold = 0.70, int limit = 20) const
    {
        vector<NearPair> pairs;
        for (uint64_t key : candidatePairs)
        {
            int a = (int)(key / (uint64_t)max(docs, 1));
            int b = (int)(key % (uint64_t)max(docs, 1));
            if (a < 0 || b < 0 || a >= docs || b >= docs || a == b)
                continue;
            double sim = jaccard(a, b);
            if (sim >= threshold)
                pairs.push_back({a, b, sim});
        }
        sort(pairs.begin(), pairs.end(), [](const NearPair &x, const NearPair &y)
             { return x.similarity > y.similarity; });
        if ((int)pairs.size() > limit)
            pairs.resize(limit);
        return pairs;
    }

    double similarity(int a, int b) const
    {
        if (a < 0 || b < 0 || a >= docs || b >= docs)
            return 0.0;
        return jaccard(a, b);
    }

    int documentCount() const { return docs; }
    int candidatePairCount() const { return (int)candidatePairs.size(); }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 10d: GENERALIZED SUFFIX ARRAY SEARCH
// ═══════════════════════════════════════════════════════════════
class SuffixArrayIndex
{
    string text;
    vector<int> sa;
    vector<int> docStart;
    vector<int> docEnd;
    vector<int> posDoc;
    bool built = false;

    bool suffixLess(int pos, const string &pattern) const
    {
        for (size_t i = 0; i < pattern.size(); i++)
        {
            char sc = (pos + (int)i < (int)text.size()) ? text[pos + i] : '\0';
            if (sc != pattern[i])
                return sc < pattern[i];
        }
        return false;
    }

    bool startsWith(int pos, const string &pattern) const
    {
        int d = posDoc[pos];
        if (d < 0 || pos + (int)pattern.size() > docEnd[d])
            return false;
        for (size_t i = 0; i < pattern.size(); i++)
            if (text[pos + i] != pattern[i])
                return false;
        return true;
    }

public:
    struct Occurrence
    {
        int docId;
        int offset;
    };

    void buildFromDocuments(const vector<string> &docs)
    {
        text.clear();
        sa.clear();
        docStart.clear();
        docEnd.clear();
        posDoc.clear();
        built = false;
        int offset = 0;
        for (const auto &doc : docs)
        {
            docStart.push_back(offset);
            docEnd.push_back(offset + (int)doc.size());
            text += doc;
            text += '\x1F';
            offset += (int)doc.size() + 1;
        }
        int n = (int)text.size();
        posDoc.assign(n, -1);
        for (int d = 0; d < (int)docs.size(); d++)
            for (int p = docStart[d]; p < docEnd[d]; p++)
                posDoc[p] = d;

        sa.resize(n);
        iota(sa.begin(), sa.end(), 0);
        vector<int> rank(n), tmp(n);
        sort(sa.begin(), sa.end(), [&](int a, int b) { return text[a] < text[b]; });
        for (int i = 0; i < n; i++)
            rank[sa[i]] = (i == 0 || text[sa[i]] != text[sa[i - 1]]) ? i : rank[sa[i - 1]];
        for (int k = 1; k < n && rank[sa[n - 1]] != n - 1; k <<= 1)
        {
            sort(sa.begin(), sa.end(), [&](int a, int b)
                 {
                     if (rank[a] != rank[b])
                         return rank[a] < rank[b];
                     int ra = a + k < n ? rank[a + k] : -1;
                     int rb = b + k < n ? rank[b + k] : -1;
                     return ra < rb;
                 });
            tmp[sa[0]] = 0;
            for (int i = 1; i < n; i++)
            {
                int a = sa[i - 1], b = sa[i];
                int a2 = a + k < n ? rank[a + k] : -1;
                int b2 = b + k < n ? rank[b + k] : -1;
                tmp[b] = tmp[a] + ((rank[a] != rank[b]) || (a2 != b2));
            }
            rank = tmp;
        }
        built = true;
    }

    vector<Occurrence> search(const string &pattern, int limit = 20) const
    {
        vector<Occurrence> out;
        if (!built || pattern.empty() || sa.empty())
            return out;
        int lo = 0, hi = (int)sa.size();
        while (lo < hi)
        {
            int mid = lo + (hi - lo) / 2;
            if (suffixLess(sa[mid], pattern))
                lo = mid + 1;
            else
                hi = mid;
        }
        for (int i = lo; i < (int)sa.size() && (int)out.size() < limit; i++)
        {
            int pos = sa[i];
            if (!startsWith(pos, pattern))
                break;
            int d = posDoc[pos];
            out.push_back({d, pos - docStart[d]});
        }
        return out;
    }

    bool isBuilt() const { return built; }
    int textLength() const { return (int)text.size(); }
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 11: USER STRUCT
// ═══════════════════════════════════════════════════════════════
struct User
{
    string firstName, lastName, email, password;
    vector<string> searchHistory;
};

// ═══════════════════════════════════════════════════════════════
//  SECTION 12: MAIN SEARCH ENGINE
//  Integrates all algorithms into a unified search pipeline.
// ═══════════════════════════════════════════════════════════════
class QuantumMiniSearchEngine
{
private:
    struct QueryMetrics
    {
        double quickselectMicros = 0;
        double fullSortMicros = 0;
        long long inversionCount = 0;
        vector<int> bm25Ranking;
        vector<int> tfidfRanking;
        vector<int> topDocIds;
        vector<double> lcsScores;
        vector<int> clusterA;
        vector<int> clusterB;
        vector<int> vertexCover;
        vector<int> exactVertexCover;
        int vertexCoverExactSize = 0;
        int vertexCoverApproxSize = 0;
        double vertexCoverApproxRatio = 0.0;
        double minCut = 0;
    };

    // Document storage
    vector<string> fileNames;   // list of document paths
    vector<string> docContents; // raw text per doc
    vector<vector<string>> docTokens;
    vector<unordered_map<string, vector<int>>> docTermPositions;
    vector<HuffmanCoding::EncodedContent> compressedDocs;
    HuffmanCoding huffman;
    uint64_t rawCorpusBytes = 0;
    uint64_t compressedCorpusBytes = 0;
    int numDocs = 0;
    long long indexBuildMicros = 0;
    long long suffixBuildMicros = 0;

    // ── Algorithm Structures ──
    // 1. Inverted Index (HashMap-based)
    unordered_map<string, vector<pair<int, int>>> invertedIndex; // term → [(docId, freq)]

    // 2. Term Frequency tables
    vector<unordered_map<string, int>> termFreq; // tf[docId][term]
    unordered_map<string, int> docFreq;          // df[term] = # docs containing it
    vector<int> docLengths;                      // total tokens per doc

    // 3 & 4. Trie + Radix Tree for autocomplete
    Trie autoTrie;
    RadixTree radixTree;

    // 5,6,7. Scoring vectors (built during index)
    vector<double> pageRankVec;

    // 8. LRU Cache
    LRUCache<string, string> queryCache{256};

    // 9. Bloom Filter
    BloomFilter bloomFilter;

    // 10. B+ Tree for disk-friendly index
    BPlusTree bplusTree;

    // 11. Fenwick tree per doc (built on demand)
    // (We store position lists and use Fenwick for range queries)
    unordered_map<string, vector<int>> termPositions; // flattened for demo

    // 12,13. Graph + PageRank
    unique_ptr<DocumentGraph> docGraph;
    OptimalBST termObst;
    unordered_map<string, QueryMetrics> queryMetrics;

    // 15. Shards: partition docs into buckets
    static const int NUM_SHARDS = 4;
    vector<vector<int>> shards; // shard → list of docIds

    // 16. Compressed posting lists
    unordered_map<string, vector<uint8_t>> compressedPostings;

    // 17-19. Advanced retrieval indexes
    unique_ptr<MinHashLSH> minHashIndex;
    unique_ptr<SuffixArrayIndex> suffixIndex;
    bool minHashDirty = true;
    bool suffixIndexDirty = true;

    // User management
    vector<User> users;
    string currentUserEmail;
    const string USERS_FILE = "data/users.json";
    const string SEARCH_HISTORY_FILE = "data/search_history.json";

    // BM25 parameters
    const double BM25_K1 = 1.5;
    const double BM25_B = 0.75;
    double avgDocLength = 0;

    // ── Utilities ──
    string toLowerCase(const string &s)
    {
        string r = s;
        transform(r.begin(), r.end(), r.begin(), ::tolower);
        return r;
    }

    vector<string> tokenize(const string &text)
    {
        vector<string> tokens;
        string visibleText;
        visibleText.reserve(text.size());
        bool insideTag = false;
        for (char c : text)
        {
            if (c == '<')
            {
                insideTag = true;
                if (!visibleText.empty() && !isspace((unsigned char)visibleText.back()))
                    visibleText.push_back(' ');
            }
            else if (c == '>')
                insideTag = false;
            else if (!insideTag)
                visibleText.push_back(c);
        }
        istringstream iss(visibleText);
        string word;
        while (iss >> word)
        {
            word.erase(remove_if(word.begin(), word.end(), ::ispunct), word.end());
            word = toLowerCase(word);
            if (!word.empty() && word.size() > 1)
                tokens.push_back(word);
        }
        return tokens;
    }

    void compressCorpus()
    {
        vector<string> documents;
        documents.reserve(numDocs);
        rawCorpusBytes = 0;
        for (int i = 0; i < numDocs; i++)
        {
            string content = i < (int)docContents.size() ? docContents[i] : string();
            if (content.empty() && i < (int)compressedDocs.size())
                content = huffman.decode(compressedDocs[i]);
            rawCorpusBytes += content.size();
            documents.push_back(move(content));
        }
        huffman.build(documents);
        compressedDocs.clear();
        compressedDocs.reserve(documents.size());
        compressedCorpusBytes = 0;
        for (const auto &content : documents)
        {
            auto encoded = huffman.encode(content);
            compressedCorpusBytes += encoded.bytes.size();
            compressedDocs.push_back(move(encoded));
        }
        docContents.assign(numDocs, string());
    }

    string getDocumentContent(int docId) const
    {
        if (docId < 0 || docId >= (int)compressedDocs.size())
            return "";
        return huffman.decode(compressedDocs[docId]);
    }

    static int lcsLength(const string &a, const string &b)
    {
        vector<int> previous(b.size() + 1, 0), current(b.size() + 1, 0);
        for (char ca : a)
        {
            for (size_t j = 1; j <= b.size(); j++)
                current[j] = ca == b[j - 1] ? previous[j - 1] + 1 : max(previous[j], current[j - 1]);
            swap(previous, current);
            fill(current.begin(), current.end(), 0);
        }
        return previous[b.size()];
    }

    static long long mergeCountInversions(vector<int> &values, vector<int> &scratch, int left, int right)
    {
        if (right - left <= 1)
            return 0;
        int middle = left + (right - left) / 2;
        long long inversions = mergeCountInversions(values, scratch, left, middle) +
                               mergeCountInversions(values, scratch, middle, right);
        int i = left, j = middle, out = left;
        while (i < middle && j < right)
        {
            if (values[i] <= values[j])
                scratch[out++] = values[i++];
            else
            {
                scratch[out++] = values[j++];
                inversions += middle - i;
            }
        }
        while (i < middle)
            scratch[out++] = values[i++];
        while (j < right)
            scratch[out++] = values[j++];
        for (int at = left; at < right; at++)
            values[at] = scratch[at];
        return inversions;
    }

    static long long countInversions(vector<int> values)
    {
        vector<int> scratch(values.size());
        return mergeCountInversions(values, scratch, 0, (int)values.size());
    }

    template <typename T, typename Compare>
    static void randomizedQuickselect(vector<T> &values, size_t count, Compare better)
    {
        if (count == 0 || count >= values.size())
            return;
        static mt19937 generator((unsigned int)chrono::steady_clock::now().time_since_epoch().count());
        size_t left = 0, right = values.size() - 1, target = count - 1;
        while (left < right)
        {
            uniform_int_distribution<size_t> choose(left, right);
            size_t pivotIndex = choose(generator);
            T pivot = values[pivotIndex];
            swap(values[pivotIndex], values[right]);
            size_t boundary = left;
            for (size_t i = left; i < right; i++)
                if (better(values[i], pivot))
                    swap(values[boundary++], values[i]);
            swap(values[boundary], values[right]);
            if (boundary == target)
                return;
            if (boundary < target)
                left = boundary + 1;
            else
                right = boundary == 0 ? 0 : boundary - 1;
        }
    }

    static unordered_map<string, vector<int>> buildPositionMap(const vector<string> &tokens)
    {
        unordered_map<string, vector<int>> positions;
        positions.reserve(tokens.size());
        for (int i = 0; i < (int)tokens.size(); i++)
            positions[tokens[i]].push_back(i);
        return positions;
    }

    int phraseFrequency(int docId, const vector<string> &phrase) const
    {
        if (docId < 0 || docId >= (int)docTermPositions.size() || phrase.empty())
            return 0;
        auto first = docTermPositions[docId].find(phrase[0]);
        if (first == docTermPositions[docId].end())
            return 0;
        int count = 0;
        for (int pos : first->second)
        {
            bool matches = true;
            for (size_t i = 1; i < phrase.size(); i++)
            {
                auto it = docTermPositions[docId].find(phrase[i]);
                if (it == docTermPositions[docId].end() ||
                    !binary_search(it->second.begin(), it->second.end(), pos + (int)i))
                {
                    matches = false;
                    break;
                }
            }
            if (matches)
                count++;
        }
        return count;
    }

    int nearFrequency(int docId, const vector<string> &terms, int maxDistance) const
    {
        if (docId < 0 || docId >= (int)docTermPositions.size() || terms.size() < 2 || maxDistance < 1)
            return 0;
        auto first = docTermPositions[docId].find(terms[0]);
        if (first == docTermPositions[docId].end())
            return 0;
        int count = 0;
        for (int pos : first->second)
        {
            bool matches = true;
            for (size_t i = 1; i < terms.size(); i++)
            {
                auto it = docTermPositions[docId].find(terms[i]);
                if (it == docTermPositions[docId].end())
                {
                    matches = false;
                    break;
                }
                auto nearest = lower_bound(it->second.begin(), it->second.end(), pos);
                if (nearest == it->second.end() || *nearest > pos + maxDistance)
                {
                    matches = false;
                    break;
                }
            }
            if (matches)
                count++;
        }
        return count;
    }

    void rebuildAuxiliaryIndexes()
    {
        if (numDocs <= 0)
        {
            minHashIndex.reset();
            suffixIndex.reset();
            minHashDirty = true;
            suffixIndexDirty = true;
            return;
        }
        minHashIndex = make_unique<MinHashLSH>();
        minHashIndex->build(docTokens);
        minHashDirty = false;
        suffixIndexDirty = true;
    }

    void ensureMinHashIndex()
    {
        if (!minHashDirty && minHashIndex)
            return;
        rebuildAuxiliaryIndexes();
    }

    void ensureSuffixIndex()
    {
        if (!suffixIndexDirty && suffixIndex)
            return;
        if (numDocs <= 0)
        {
            suffixIndex.reset();
            suffixIndexDirty = true;
            return;
        }
        auto buildStart = steady_clock::now();
        vector<string> docs;
        docs.reserve(numDocs);
        for (int i = 0; i < numDocs; i++)
            docs.push_back(toLowerCase(getDocumentContent(i)));
        suffixIndex = make_unique<SuffixArrayIndex>();
        suffixIndex->buildFromDocuments(docs);
        suffixIndexDirty = false;
        suffixBuildMicros = duration_cast<microseconds>(steady_clock::now() - buildStart).count();
    }

    string snippetAround(int docId, int offset, int matchLength = 0, int maxLen = 220) const
    {
        if (docId < 0 || docId >= numDocs)
            return "";
        string content = getDocumentContent(docId);
        size_t start = offset > 80 ? (size_t)(offset - 80) : 0;
        size_t end = min(content.size(), (size_t)offset + max(0, matchLength) + 140);
        if (end <= start)
            end = min(content.size(), start + (size_t)maxLen);
        string snippet = content.substr(start, end - start);
        snippet.erase(remove(snippet.begin(), snippet.end(), '\n'), snippet.end());
        snippet.erase(remove(snippet.begin(), snippet.end(), '\r'), snippet.end());
        return (start > 0 ? "..." : "") + snippet + (end < content.size() ? "..." : "");
    }

    double termIdf(const string &term)
    {
        int df = docFreq.count(term) ? docFreq[term] : 1;
        return log((1.0 + numDocs) / (1.0 + df)) + 1.0;
    }

    vector<string> uniqueTokens(const vector<string> &tokens) const
    {
        vector<string> unique;
        unordered_set<string> seen;
        for (const auto &token : tokens)
            if (seen.insert(token).second)
                unique.push_back(token);
        return unique;
    }

    static string trim(const string &value)
    {
        size_t first = value.find_first_not_of(" \t\r\n");
        if (first == string::npos)
            return "";
        size_t last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    static string urlEncodeComponent(const string &value)
    {
        ostringstream out;
        out << uppercase << hex;
        for (unsigned char c : value)
        {
            if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
                out << c;
            else
            {
                out << '%';
                if (c < 16)
                    out << '0';
                out << (int)c;
            }
        }
        out << nouppercase << dec;
        return out.str();
    }

    static int hexValue(char c)
    {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    }

    static string urlDecodeComponent(const string &value)
    {
        string out;
        for (size_t i = 0; i < value.size(); i++)
        {
            if (value[i] == '%' && i + 2 < value.size())
            {
                int hi = hexValue(value[i + 1]), lo = hexValue(value[i + 2]);
                if (hi >= 0 && lo >= 0)
                {
                    out += (char)((hi << 4) | lo);
                    i += 2;
                    continue;
                }
            }
            out += (value[i] == '+') ? ' ' : value[i];
        }
        return out;
    }

    static string base64UrlDecode(string value)
    {
        for (char &c : value)
        {
            if (c == '-')
                c = '+';
            else if (c == '_')
                c = '/';
        }
        while (value.size() % 4)
            value += '=';
        static const string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        string out;
        int val = 0, bits = -8;
        for (unsigned char c : value)
        {
            if (c == '=')
                break;
            size_t pos = alphabet.find((char)c);
            if (pos == string::npos)
                continue;
            val = (val << 6) + (int)pos;
            bits += 6;
            if (bits >= 0)
            {
                out += (char)((val >> bits) & 0xFF);
                bits -= 8;
            }
        }
        return out;
    }

    static string stripHtmlTags(string html)
    {
        string out;
        out.reserve(html.size());
        bool inside = false;
        for (char c : html)
        {
            if (c == '<')
                inside = true;
            else if (c == '>')
                inside = false;
            else if (!inside)
                out += c;
        }
        size_t pos = 0;
        auto replaceAll = [&](const string &from, const string &to)
        {
            while ((pos = out.find(from)) != string::npos)
                out.replace(pos, from.size(), to);
        };
        replaceAll("&amp;", "&");
        replaceAll("&lt;", "<");
        replaceAll("&gt;", ">");
        replaceAll("&quot;", "\"");
        replaceAll("&#39;", "'");
        replaceAll("&apos;", "'");
        return out;
    }

    static string xmlInner(const string &xml, const string &tag)
    {
        size_t open = xml.find("<" + tag + ">");
        if (open == string::npos)
            open = xml.find("<" + tag + " ");
        if (open == string::npos)
            return "";
        size_t textStart = xml.find('>', open);
        if (textStart == string::npos)
            return "";
        size_t close = xml.find("</" + tag + ">", textStart);
        if (close == string::npos)
            return "";
        return xml.substr(textStart + 1, close - textStart - 1);
    }

    static vector<tuple<string, string, string>> parseBingRss(const string &rss)
    {
        vector<tuple<string, string, string>> items;
        size_t pos = 0;
        while ((int)items.size() < 20)
        {
            size_t itemStart = rss.find("<item>", pos);
            if (itemStart == string::npos)
                break;
            size_t itemEnd = rss.find("</item>", itemStart);
            if (itemEnd == string::npos)
                itemEnd = rss.size();
            string item = rss.substr(itemStart, itemEnd - itemStart);
            pos = itemEnd + 7;
            string title = trim(stripHtmlTags(xmlInner(item, "title")));
            string link = trim(xmlInner(item, "link"));
            string description = trim(stripHtmlTags(xmlInner(item, "description")));
            size_t amp;
            while ((amp = link.find("&amp;")) != string::npos)
                link.replace(amp, 5, "&");
            size_t redirectParam = link.find("u=a1");
            if (redirectParam != string::npos)
            {
                size_t encodedStart = redirectParam + 4;
                size_t encodedEnd = link.find('&', encodedStart);
                string encoded = link.substr(encodedStart, encodedEnd == string::npos ? string::npos : encodedEnd - encodedStart);
                string decoded = base64UrlDecode(encoded);
                if (decoded.rfind("http", 0) == 0)
                    link = decoded;
            }
            if (!title.empty() && link.rfind("http", 0) == 0)
                items.push_back({title, link, description});
        }
        return items;
    }

    static string fetchUrlWithCurl(const string &url)
    {
        string command = "curl -L --max-time 20 --compressed -s -A \"Mozilla/5.0\" \"" + url + "\"";
#ifdef _WIN32
        command = "curl.exe -L --max-time 20 --compressed -s -A \"Mozilla/5.0\" \"" + url + "\"";
#endif
        FILE *pipe = POPEN(command.c_str(), "rb");
        if (!pipe)
            return "";
        string output;
        char buffer[8192];
        size_t n;
        while ((n = fread(buffer, 1, sizeof(buffer), pipe)) > 0)
            output.append(buffer, n);
        PCLOSE(pipe);
        return output;
    }

    static string sanitizeWebQuery(string query)
    {
        for (char &c : query)
            if (c == '"' || c == '&' || c == '|' || c == '<' || c == '>' ||
                c == '^' || c == '%' || c == '\\' || (unsigned char)c < 32)
                c = ' ';
        return trim(query);
    }

    static string fetchBingSearch(const string &rawQuery, int limit, bool rss)
    {
        string query = sanitizeWebQuery(rawQuery);
        string command = "curl -L --max-time 20 --compressed -s -A \"Mozilla/5.0\" -G \"https://www.bing.com/search\" --data-urlencode \"q=" + query + "\"";
#ifdef _WIN32
        command = "curl.exe -L --max-time 20 --compressed -s -A \"Mozilla/5.0\" -G \"https://www.bing.com/search\" --data-urlencode \"q=" + query + "\"";
#endif
        if (rss)
            command += " --data-urlencode \"format=rss\"";
        command += " --data-urlencode \"count=" + to_string(limit) + "\"";
        for (int attempt = 0; attempt < 3; attempt++)
        {
            FILE *pipe = POPEN(command.c_str(), "rb");
            if (!pipe)
                return "";
            string output;
            char buffer[8192];
            size_t n;
            while ((n = fread(buffer, 1, sizeof(buffer), pipe)) > 0)
                output.append(buffer, n);
            PCLOSE(pipe);
            if (!output.empty())
                return output;
            if (attempt + 1 < 3)
                this_thread::sleep_for(chrono::milliseconds(300));
        }
        return "";
    }

public:
    string webSearchJSON(const string &rawQuery, int limit = 10)
    {
        limit = max(1, min(20, limit));
        string query = toLowerCase(rawQuery);
        ostringstream json;
        json << "{\"mode\":\"web\",\"engine\":\"bing-html\",\"query\":\""
             << escapeJsonString(rawQuery) << "\",\"results\":[";
        if (query.empty())
        {
            json << "],\"hasResults\":false,\"error\":\"Empty query\"}";
            return json.str();
        }
        string html = fetchBingSearch(rawQuery, limit, false);
        vector<tuple<string, string, string>> results;
        if (!html.empty())
        {
        size_t searchPos = 0;
        while ((int)results.size() < limit)
        {
            size_t marker = html.find("b_algo", searchPos);
            if (marker == string::npos)
                break;
            size_t liStart = html.rfind("<li", marker);
            size_t liEnd = html.find("</li>", marker);
            if (liEnd == string::npos)
                liEnd = html.size();
            size_t chunkStart = liStart == string::npos ? marker : liStart;
            string chunk = html.substr(chunkStart, liEnd - chunkStart);
            searchPos = liEnd;

            size_t h2 = chunk.find("<h2");
            if (h2 == string::npos)
                continue;
            size_t anchor = chunk.find("<a", h2);
            size_t hrefPos = anchor == string::npos ? string::npos : chunk.find("href=\"", anchor);
            if (hrefPos == string::npos)
                continue;
            size_t hrefStart = hrefPos + 6;
            size_t hrefEnd = chunk.find('"', hrefStart);
            if (hrefEnd == string::npos)
                continue;
            string href = chunk.substr(hrefStart, hrefEnd - hrefStart);
            size_t amp;
            while ((amp = href.find("&amp;")) != string::npos)
                href.replace(amp, 5, "&");
            size_t redirectParam = href.find("u=a1");
            if (redirectParam != string::npos)
            {
                size_t encodedStart = redirectParam + 4;
                size_t encodedEnd = href.find('&', encodedStart);
                string encoded = href.substr(encodedStart, encodedEnd == string::npos ? string::npos : encodedEnd - encodedStart);
                string decoded = base64UrlDecode(encoded);
                if (decoded.rfind("http", 0) == 0)
                    href = decoded;
            }
            size_t titleStart = chunk.find('>', hrefEnd);
            size_t titleEnd = titleStart == string::npos ? string::npos : chunk.find("</a>", titleStart);
            if (titleEnd == string::npos)
                continue;
            titleStart++;
            string title = trim(stripHtmlTags(chunk.substr(titleStart, titleEnd - titleStart)));

            string snippet;
            size_t pStart = chunk.find("<p", titleEnd);
            if (pStart != string::npos)
            {
                size_t textStart = chunk.find('>', pStart);
                size_t textEnd = textStart == string::npos ? string::npos : chunk.find("</p>", textStart);
                if (textEnd != string::npos)
                    snippet = trim(stripHtmlTags(chunk.substr(textStart + 1, textEnd - textStart - 1)));
            }
            if (title.empty() || href.rfind("http", 0) != 0)
                continue;
            results.push_back({title, href, snippet});
        }
        }

        if (results.empty())
        {
            string rss = fetchBingSearch(rawQuery, limit, true);
            if (!rss.empty())
            {
                auto rssResults = parseBingRss(rss);
                for (const auto &item : rssResults)
                {
                    if ((int)results.size() >= limit)
                        break;
                    results.push_back(item);
                }
            }
            if (results.empty() && html.empty())
            {
                json << "],\"hasResults\":false,\"error\":\"Web search unavailable\"}";
                return json.str();
            }
        }

        for (size_t i = 0; i < results.size(); i++)
        {
            if (i)
                json << ",";
            json << "{\"title\":\"" << escapeJsonString(get<0>(results[i]))
                 << "\",\"url\":\"" << escapeJsonString(get<1>(results[i]))
                 << "\",\"snippet\":\"" << escapeJsonString(get<2>(results[i]))
                 << "\",\"source\":\"web\"}";
        }
        json << "],\"hasResults\":" << (results.empty() ? "false" : "true") << "}";
        return json.str();
    }

private:
    string escapeJsonString(const string &s) const
    {
        ostringstream o;
        for (char c : s)
        {
            if (c == '"')
                o << "\\\"";
            else if (c == '\\')
                o << "\\\\";
            else if (c == '\n')
                o << "\\n";
            else if (c == '\r')
                o << "\\r";
            else if (c == '\t')
                o << "\\t";
            else if ((unsigned char)c < 0x20)
                o << ' ';
            else
                o << c;
        }
        return o.str();
    }

    void ensureDataDirectory()
    {
        mkdir("data", 0755);
        mkdir("uploads", 0755);
        mkdir("Docs", 0755);
    }

    // ── File Loading ──
    void loadFilesFromDocsFolder()
    {
        fileNames.clear();
        const char *directories[] = {"Docs", "uploads"};
        auto isSupported = [&](const string &filename)
        {
            string lowerName = toLowerCase(filename);
            size_t dot = lowerName.find_last_of('.');
            if (dot == string::npos)
                return false;
            string extension = lowerName.substr(dot);
            return extension == ".txt" || extension == ".md" ||
                   extension == ".html" || extension == ".htm";
        };
        for (const char *directory : directories)
        {
#ifdef _WIN32
            WIN32_FIND_DATAA fd;
            string pattern = string(directory) + "\\*.*";
            HANDLE hFind = FindFirstFileA(pattern.c_str(), &fd);
            if (hFind != INVALID_HANDLE_VALUE)
            {
                do
                {
                    string filename = fd.cFileName;
                    if (isSupported(filename))
                        fileNames.push_back(string(directory) + "/" + filename);
                } while (FindNextFileA(hFind, &fd));
                FindClose(hFind);
            }
#else
            DIR *dir = opendir(directory);
            if (dir)
            {
                struct dirent *entry;
                while ((entry = readdir(dir)) != nullptr)
                {
                    string filename = entry->d_name;
                    if (isSupported(filename))
                        fileNames.push_back(string(directory) + "/" + filename);
                }
                closedir(dir);
            }
#endif
        }
        cout << "📂 Loaded " << fileNames.size() << " files" << endl;
    }

    void rebuildGraph()
    {
        vector<unordered_set<string>> docTermSets(numDocs);
        for (int i = 0; i < numDocs; i++)
            for (const auto &entry : termFreq[i])
                docTermSets[i].insert(entry.first);
        docGraph = make_unique<DocumentGraph>(numDocs);
        docGraph->buildFromSharedTerms(docTermSets);
        docGraph->computePageRank();
        pageRankVec.resize(numDocs);
        for (int i = 0; i < numDocs; i++)
            pageRankVec[i] = docGraph->getPageRank(i);
    }

    // ── Algorithm #20: Sharded Index Building ──
    void buildIndexParallel()
    {
        auto buildStart = steady_clock::now();
        loadFilesFromDocsFolder();
        numDocs = fileNames.size();
        autoTrie.clear();
        radixTree.clear();
        bloomFilter.clear();
        bplusTree.clear();
        queryCache.clear();
        queryMetrics.clear();
        compressedDocs.clear();
        docContents.assign(numDocs, string());
        termFreq.assign(numDocs, unordered_map<string, int>());
        docLengths.assign(numDocs, 0);
        docTokens.assign(numDocs, vector<string>());
        docTermPositions.assign(numDocs, unordered_map<string, vector<int>>());
        compressedPostings.clear();
        invertedIndex.clear();
        docFreq.clear();
        termObst.build({});
        if (numDocs == 0)
        {
            docGraph.reset();
            pageRankVec.clear();
            huffman.build({});
            rawCorpusBytes = 0;
            compressedCorpusBytes = 0;
            rebuildAuxiliaryIndexes();
            indexBuildMicros = duration_cast<microseconds>(steady_clock::now() - buildStart).count();
            return;
        }

        shards.assign(NUM_SHARDS, vector<int>());
        for (int i = 0; i < numDocs; i++)
            shards[i % NUM_SHARDS].push_back(i);

        struct ShardBuildResult
        {
            vector<int> docIds;
            vector<string> contents;
            vector<int> lengths;
            vector<unordered_map<string, int>> tfMaps;
            vector<unordered_map<string, vector<int>>> positionMaps;
            vector<vector<string>> tokens;
            unordered_map<string, vector<pair<int, int>>> postings;
            unordered_map<string, int> df;
        };

        vector<future<ShardBuildResult>> futures;
        futures.reserve(NUM_SHARDS);
        for (int shard = 0; shard < NUM_SHARDS; shard++)
        {
            futures.push_back(async(launch::async, [this, shard]()
                                  {
                                      ShardBuildResult result;
                                      for (int docId : shards[shard])
                                      {
                                          ifstream file(fileNames[docId]);
                                          if (!file.is_open())
                                              continue;
                                          string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
                                          auto tokens = tokenize(content);
                                          unordered_map<string, int> localTF;
                                          unordered_map<string, vector<int>> positions;
                                          localTF.reserve(tokens.size() * 2);
                                          positions.reserve(tokens.size() * 2);
                                          for (int i = 0; i < (int)tokens.size(); i++)
                                          {
                                              localTF[tokens[i]]++;
                                              positions[tokens[i]].push_back(i);
                                          }
                                          for (const auto &entry : localTF)
                                          {
                                              result.postings[entry.first].push_back({docId, entry.second});
                                              result.df[entry.first]++;
                                          }
                                          result.docIds.push_back(docId);
                                          result.contents.push_back(content);
                                          result.lengths.push_back((int)tokens.size());
                                          result.tfMaps.push_back(move(localTF));
                                          result.positionMaps.push_back(move(positions));
                                          result.tokens.push_back(move(tokens));
                                      }
                                      return result;
                                  }));
        }

        for (auto &future : futures)
        {
            ShardBuildResult shardResult = future.get();
            for (size_t i = 0; i < shardResult.docIds.size(); i++)
            {
                int docId = shardResult.docIds[i];
                docContents[docId] = move(shardResult.contents[i]);
                docLengths[docId] = shardResult.lengths[i];
                termFreq[docId] = move(shardResult.tfMaps[i]);
                docTermPositions[docId] = move(shardResult.positionMaps[i]);
                docTokens[docId] = move(shardResult.tokens[i]);
            }
            for (auto &entry : shardResult.postings)
                invertedIndex[entry.first].insert(invertedIndex[entry.first].end(),
                                                  entry.second.begin(), entry.second.end());
            for (const auto &entry : shardResult.df)
                docFreq[entry.first] += entry.second;
        }

        for (auto &entry : invertedIndex)
            sort(entry.second.begin(), entry.second.end());

        double total = 0;
        for (int l : docLengths)
            total += l;
        avgDocLength = numDocs > 0 ? total / numDocs : 1.0;

        for (auto &entry : invertedIndex)
        {
            const string &term = entry.first;
            vector<pair<int, int>> &postings = entry.second;
            int totalFreq = 0;
            for (const auto &posting : postings)
                totalFreq += posting.second;
            autoTrie.insert(term, totalFreq);
            radixTree.insert(term, totalFreq);
            bloomFilter.insert(term);
        }

        for (auto &entry : invertedIndex)
            for (const auto &posting : entry.second)
                bplusTree.insert(entry.first, posting.first);

        for (auto &entry : invertedIndex)
        {
            vector<int> ids;
            for (const auto &posting : entry.second)
                ids.push_back(posting.first);
            sort(ids.begin(), ids.end());
            compressedPostings[entry.first] = VByteEncoding::encode(ids);
        }

        vector<pair<string, double>> termFrequencies;
        termFrequencies.reserve(invertedIndex.size());
        for (const auto &entry : invertedIndex)
        {
            double frequency = 0;
            for (const auto &posting : entry.second)
                frequency += posting.second;
            termFrequencies.push_back({entry.first, frequency});
        }
        termObst.build(move(termFrequencies));
        rebuildGraph();
        rebuildAuxiliaryIndexes();
        compressCorpus();
        indexBuildMicros = duration_cast<microseconds>(steady_clock::now() - buildStart).count();

        cout << "✅ Index built: " << numDocs << " docs, "
             << invertedIndex.size() << " unique terms, "
             << NUM_SHARDS << " parallel shards in "
             << (indexBuildMicros / 1000.0) << "ms" << endl;
    }

    // ── Algorithm #5: TF-IDF ──
    double tfidf(int docId, const string &term)
    {
        if (!termFreq[docId].count(term))
            return 0;
        double tf = (double)termFreq[docId][term] / max(docLengths[docId], 1);
        int df = docFreq.count(term) ? docFreq[term] : 1;
        double idf = log((1.0 + numDocs) / (1.0 + df)) + 1.0;
        return tf * idf;
    }

    // ── Algorithm #6: Cosine Similarity ──
    double cosineSimilarity(int docId, const vector<string> &queryTerms)
    {
        double dotProduct = 0, docNorm = 0, queryNorm = queryTerms.size();
        unordered_map<string, int> queryTF;
        for (const auto &t : queryTerms)
            queryTF[t]++;

        for (auto &entry : queryTF)
        {
            const string &term = entry.first;
            int qf = entry.second;
            double dScore = tfidf(docId, term);
            double qScore = (double)qf / queryTerms.size();
            dotProduct += dScore * qScore;
            docNorm += dScore * dScore;
        }
        docNorm = sqrt(docNorm);
        double qNorm = 0;
        for (auto &entry : queryTF)
        {
            int qf = entry.second;
            double qs = (double)qf / queryTerms.size();
            qNorm += qs * qs;
        }
        qNorm = sqrt(qNorm);
        return (docNorm > 0 && qNorm > 0) ? dotProduct / (docNorm * qNorm) : 0;
    }

    // ── Algorithm #7: BM25 ──
    double bm25Score(int docId, const vector<string> &queryTerms)
    {
        double score = 0;
        for (const auto &term : queryTerms)
        {
            if (!invertedIndex.count(term))
                continue;
            int tf = termFreq[docId].count(term) ? termFreq[docId][term] : 0;
            int df = docFreq.count(term) ? docFreq[term] : 1;
            double idf = log((numDocs - df + 0.5) / (df + 0.5) + 1.0);
            double dl = docLengths[docId];
            double numerator = tf * (BM25_K1 + 1);
            double denominator = tf + BM25_K1 * (1 - BM25_B + BM25_B * dl / max(avgDocLength, 1.0));
            score += idf * (numerator / denominator);
        }
        return score;
    }

    // ── Levenshtein + Spelling Correction ──
    int levenshtein(const string &a, const string &b)
    {
        int m = a.size(), n = b.size();
        vector<vector<int>> dp(m + 1, vector<int>(n + 1));
        for (int i = 0; i <= m; i++)
            dp[i][0] = i;
        for (int j = 0; j <= n; j++)
            dp[0][j] = j;
        for (int i = 1; i <= m; i++)
            for (int j = 1; j <= n; j++)
            {
                int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
                dp[i][j] = min({dp[i - 1][j] + 1, dp[i][j - 1] + 1, dp[i - 1][j - 1] + cost});
            }
        return dp[m][n];
    }

    string spellCorrect(const string &term)
    {
        // First, check if the term exists in the inverted index
        string lterm = toLowerCase(term);

        // If term exists in our vocabulary, don't suggest a correction
        if (invertedIndex.count(lterm) > 0)
        {
            return ""; // No correction needed - term is valid
        }

        // Only suggest corrections for terms that don't exist
        if (term.size() < 3)
            return "";
        string best;
        int bestDist = 3;

        for (const auto &entry : invertedIndex)
        {
            const string &word = entry.first;
            if (abs((int)word.size() - (int)lterm.size()) > 2)
                continue;
            if (word[0] != lterm[0])
                continue;
            int d = levenshtein(lterm, word);
            if (d > 0 && d < bestDist)
            {
                bestDist = d;
                best = word;
            }
        }
        return best;
    }

    // ── Temporal Decay Ranking (Unique Feature) ──
    // Newer docs get a small boost (simulated via file position as proxy for recency)
    double temporalDecayScore(int docId)
    {
        if (numDocs <= 1)
            return 1.0;
        // Docs loaded later = index higher = more "recent"
        double recency = (double)docId / (numDocs - 1);
        return 0.8 + 0.2 * recency; // range [0.8, 1.0]
    }

    // ── User persistence ──
    void loadUsers()
    {
        ifstream f(USERS_FILE);
        if (!f.is_open())
        {
            users.push_back({"Demo", "User", "demo@mini.com", "demo123", {}});
            saveUsers();
            return;
        }
        string j((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
        f.close();
        size_t pos = 0;
        while ((pos = j.find("{\"firstName\":", pos)) != string::npos)
        {
            User u;
            auto ext = [&](const string &key, size_t from) -> pair<string, size_t>
            {
                size_t s = j.find(key + "\":\"", from);
                if (s == string::npos)
                    return {"", from};
                s += key.size() + 3;
                size_t e = j.find("\"", s);
                return {j.substr(s, e - s), e};
            };
            pair<string, size_t> first = ext("firstName", pos);
            pair<string, size_t> last = ext("lastName", first.second);
            pair<string, size_t> email = ext("email", last.second);
            pair<string, size_t> password = ext("password", email.second);
            u.firstName = first.first;
            u.lastName = last.first;
            u.email = email.first;
            u.password = password.first;
            users.push_back(u);
            pos = password.second;
        }
    }

    void saveUsers()
    {
        ofstream f(USERS_FILE);
        if (!f.is_open())
            return;
        f << "[";
        for (size_t i = 0; i < users.size(); i++)
        {
            if (i)
                f << ",";
            f << "{\"firstName\":\"" << escapeJsonString(users[i].firstName)
              << "\",\"lastName\":\"" << escapeJsonString(users[i].lastName)
              << "\",\"email\":\"" << escapeJsonString(users[i].email)
              << "\",\"password\":\"" << escapeJsonString(users[i].password) << "\"}";
        }
        f << "]";
    }

    void loadSearchHistory()
    {
        ifstream f(SEARCH_HISTORY_FILE);
        if (!f.is_open())
            return;
        string j((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
        f.close();
        size_t pos = 0;
        while ((pos = j.find("{\"email\":", pos)) != string::npos)
        {
            size_t s = j.find(":\"", pos) + 2;
            size_t e = j.find("\"", s);
            string email = j.substr(s, e - s);
            for (auto &u : users)
            {
                if (u.email != email)
                    continue;
                size_t hs = j.find("history\":[", e);
                if (hs == string::npos)
                    break;
                hs += 10;
                size_t he = j.find("]", hs);
                string hist = j.substr(hs, he - hs);
                size_t qp = 0;
                while ((qp = hist.find("\"", qp)) != string::npos)
                {
                    size_t qs = qp + 1, qe = hist.find("\"", qs);
                    if (qe == string::npos)
                        break;
                    u.searchHistory.push_back(hist.substr(qs, qe - qs));
                    qp = qe + 1;
                }
                break;
            }
            pos = e;
        }
    }

    void saveSearchHistory()
    {
        ofstream f(SEARCH_HISTORY_FILE);
        if (!f.is_open())
            return;
        f << "[";
        bool first = true;
        for (const auto &u : users)
        {
            if (u.searchHistory.empty())
                continue;
            if (!first)
                f << ",";
            first = false;
            f << "{\"email\":\"" << escapeJsonString(u.email) << "\",\"history\":[";
            for (size_t i = 0; i < u.searchHistory.size(); i++)
            {
                if (i)
                    f << ",";
                f << "\"" << escapeJsonString(u.searchHistory[i]) << "\"";
            }
            f << "]}";
        }
        f << "]";
    }

    void addToHistory(const string &q)
    {
        if (currentUserEmail.empty() || q.empty())
            return;
        for (auto &u : users)
        {
            if (u.email != currentUserEmail)
                continue;
            u.searchHistory.erase(remove(u.searchHistory.begin(), u.searchHistory.end(), q), u.searchHistory.end());
            u.searchHistory.insert(u.searchHistory.begin(), q);
            if (u.searchHistory.size() > 20)
                u.searchHistory.pop_back();
            saveSearchHistory();
            break;
        }
    }

    string getFilenameDisplay(const string &path)
    {
        size_t s = path.find_last_of("/\\");
        string name = (s != string::npos) ? path.substr(s + 1) : path;
        size_t dot = name.find_last_of(".");
        return dot != string::npos ? name.substr(0, dot) : name;
    }

    string extractSnippet(int docId, const string &query, int maxLen = 200)
    {
        if (docId < 0 || docId >= numDocs)
            return "";
        string content = getDocumentContent(docId);
        string visible;
        visible.reserve(content.size());
        bool insideTag = false;
        for (char c : content)
        {
            if (c == '<')
            {
                insideTag = true;
                if (!visible.empty() && !isspace((unsigned char)visible.back()))
                    visible.push_back(' ');
            }
            else if (c == '>')
                insideTag = false;
            else if (!insideTag)
                visible.push_back(c);
        }
        auto tokens = tokenize(query);
        string lContent = toLowerCase(visible);
        for (const auto &tok : tokens)
        {
            size_t pos = lContent.find(tok);
            if (pos != string::npos)
            {
                size_t start = (pos > 80) ? pos - 80 : 0;
                size_t end = min(start + (size_t)maxLen, visible.size());
                string snippet = visible.substr(start, end - start);
                // Clean up
                snippet.erase(remove(snippet.begin(), snippet.end(), '\n'), snippet.end());
                snippet.erase(remove(snippet.begin(), snippet.end(), '\r'), snippet.end());
                return (start > 0 ? "..." : "") + snippet + (end < visible.size() ? "..." : "");
            }
        }
        return visible.substr(0, min(visible.size(), (size_t)maxLen)) + "...";
    }

public:
    QuantumMiniSearchEngine()
    {
        ensureDataDirectory();
        loadUsers();
        loadSearchHistory();
        cout << "🔬 Quantum-Enhanced Search Engine initializing..." << endl;
        buildIndexParallel();
        cout << "⚛️  Quantum modules ready (Grover + QWalk + ZKP)" << endl;
    }

    void refreshIndex()
    {
        cout << "🔄 Rebuilding index..." << endl;
        buildIndexParallel();
    }

    bool uploadDocument(const string &filename, const string &content, string &savedPath)
    {
        if (filename.empty() || content.empty() || content.size() > 1024 * 1024)
            return false;
        for (char c : filename)
            if (!(isalnum((unsigned char)c) || c == '_' || c == '-' || c == '.'))
                return false;
        string lowerName = toLowerCase(filename);
        size_t dot = lowerName.find_last_of('.');
        if (dot == string::npos)
            return false;
        string extension = lowerName.substr(dot);
        if (extension != ".txt" && extension != ".md" && extension != ".html" && extension != ".htm")
            return false;

        savedPath = "uploads/" + filename;
        ofstream file(savedPath, ios::binary);
        if (!file)
            return false;
        file.write(content.data(), (streamsize)content.size());
        file.close();
        if (!file)
            return false;

        int docId = numDocs++;
        fileNames.push_back(savedPath);
        docContents.push_back(content);
        termFreq.emplace_back();
        auto tokens = tokenize(content);
        auto positions = buildPositionMap(tokens);
        docLengths.push_back((int)tokens.size());
        for (const auto &token : tokens)
            termFreq[docId][token]++;
        docTermPositions.push_back(move(positions));
        docTokens.push_back(move(tokens));
        for (const auto &entry : termFreq[docId])
        {
            bool newTerm = invertedIndex.find(entry.first) == invertedIndex.end();
            invertedIndex[entry.first].push_back({docId, entry.second});
            docFreq[entry.first]++;
            autoTrie.insert(entry.first, entry.second);
            radixTree.insert(entry.first, entry.second);
            bloomFilter.insert(entry.first);
            bplusTree.insert(entry.first, docId);
            if (newTerm)
                compressedPostings[entry.first] = {};
        }
        for (const auto &entry : invertedIndex)
        {
            vector<int> ids;
            ids.reserve(entry.second.size());
            for (const auto &posting : entry.second)
                ids.push_back(posting.first);
            compressedPostings[entry.first] = VByteEncoding::encode(ids);
        }

        double totalLength = accumulate(docLengths.begin(), docLengths.end(), 0.0);
        avgDocLength = numDocs ? totalLength / numDocs : 0.0;
        vector<pair<string, double>> termFrequencies;
        for (const auto &entry : invertedIndex)
        {
            double frequency = 0;
            for (const auto &posting : entry.second)
                frequency += posting.second;
            termFrequencies.push_back({entry.first, frequency});
        }
        termObst.build(move(termFrequencies));
        rebuildGraph();
        compressCorpus();
        rebuildAuxiliaryIndexes();
        queryCache.clear();
        queryMetrics.clear();
        return true;
    }

    int resolveDocumentId(const string &name) const
    {
        if (name.empty())
            return -1;
        bool numeric = true;
        for (char c : name)
            if (!isdigit((unsigned char)c))
                numeric = false;
        if (numeric)
        {
            istringstream parser(name);
            int id = -1;
            char extra;
            if ((parser >> id) && !(parser >> extra) && id >= 0 && id < numDocs)
                return id;
        }
        string basename = name.substr(name.find_last_of("/\\") == string::npos
                                          ? 0
                                          : name.find_last_of("/\\") + 1);
        for (int i = 0; i < numDocs; i++)
            if (fileNames[i] == name || fileNames[i] == ("Docs/" + basename) ||
                fileNames[i] == ("uploads/" + basename))
                return i;
        return -1;
    }

    string semanticPathJSON(const string &fromName, const string &toName) const
    {
        int from = resolveDocumentId(fromName), to = resolveDocumentId(toName);
        if (from < 0 || to < 0 || !docGraph)
            return "{\"error\":\"Unknown document identifier\"}";
        auto route = docGraph->shortestPath(from, to);
        if (route.first.empty())
            return "{\"error\":\"No semantic path exists\"}";
        ostringstream json;
        json << "{\"cost\":" << fixed << setprecision(6) << route.second << ",\"path\":[";
        for (size_t i = 0; i < route.first.size(); i++)
        {
            if (i)
                json << ",";
            int id = route.first[i];
            json << "{\"docId\":" << id << ",\"filename\":\""
                 << escapeJsonString(fileNames[id]) << "\"}";
        }
        json << "]}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  MAIN SEARCH: Combines ALL ranking algorithms
    // ════════════════════════════════════════════════════════════
    string searchJSON(const string &rawQuery)
    {
        if (rawQuery.find('"') != string::npos)
            return phraseSearchJSON(rawQuery);
        auto startTime = high_resolution_clock::now();
        string query = toLowerCase(rawQuery);
        cout << "🔍 QUANTUM SEARCH: " << rawQuery << endl;

        // Check LRU cache first
        string cached;
        if (queryCache.get(query, cached))
        {
            cout << "⚡ Cache HIT: " << query << endl;
            return cached;
        }

        // Rebuild index if needed
        if (numDocs == 0)
            buildIndexParallel();
        if (numDocs == 0)
            return "{\"results\":[],\"correction\":\"\",\"hasResults\":false,\"quantum\":{}}";

        auto queryTokens = tokenize(query);
        if (queryTokens.empty())
            return "{\"results\":[],\"correction\":\"\",\"hasResults\":false,\"quantum\":{}}";

        // ========== STEP 1: Find EXACT matches (ALL terms must be present) ==========
        unordered_set<int> exactMatchDocs;
        unordered_map<int, int> termMatchCount;

        for (const auto &tok : queryTokens)
        {
            if (invertedIndex.count(tok))
            {
                for (const auto &posting : invertedIndex[tok])
                {
                    termMatchCount[posting.first]++;
                }
            }
        }

        // Only keep docs that contain ALL search terms
        int numQueryTerms = queryTokens.size();
        for (const auto &entry : termMatchCount)
        {
            int docId = entry.first;
            int count = entry.second;
            if (count >= numQueryTerms)
            {
                exactMatchDocs.insert(docId);
            }
        }

        // Also try B+ Tree search for exact matches
        if (exactMatchDocs.empty())
        {
            for (const auto &tok : queryTokens)
            {
                auto bpResults = bplusTree.search(tok);
                for (int id : bpResults)
                {
                    bool hasAllTerms = true;
                    for (const auto &term : queryTokens)
                    {
                        if (termFreq[id].count(term) == 0)
                        {
                            hasAllTerms = false;
                            break;
                        }
                    }
                    if (hasAllTerms)
                        exactMatchDocs.insert(id);
                }
            }
        }

        // ========== STEP 2: Check if we have exact matches ==========
        bool hasExactMatches = !exactMatchDocs.empty();
        string correction = "";

        // ONLY suggest correction if NO exact matches found AND single word query
        if (!hasExactMatches && queryTokens.size() == 1)
        {
            correction = spellCorrect(queryTokens[0]);
            cout << "📝 No exact matches. Spelling correction suggested: " << correction << endl;
        }

        // ========== STEP 3: If no exact matches, return correction prompt ==========
        if (!hasExactMatches)
        {
            queryMetrics[query] = QueryMetrics();
            ostringstream json;
            json << "{";
            json << "\"correction\":\"" << escapeJsonString(correction) << "\",";
            json << "\"originalQuery\":\"" << escapeJsonString(rawQuery) << "\",";
            json << "\"hasResults\":false,";
            json << "\"results\":[],";
            json << "\"searchTimeMs\":0,";
            json << "\"quantum\":{}";
            json << "}";

            string result = json.str();
            queryCache.put(query, result);
            addToHistory(rawQuery);
            cout << "✅ No exact matches. Returning correction prompt." << endl;
            return result;
        }

        // ========== STEP 4: Score each exact match candidate ==========
        vector<int> candList(exactMatchDocs.begin(), exactMatchDocs.end());
        int nc = candList.size();

        vector<double> tfidfVec(numDocs, 0), cosineVec(numDocs, 0), bm25Vec(numDocs, 0);
        for (int docId : exactMatchDocs)
        {
            tfidfVec[docId] = 0;
            for (const auto &tok : queryTokens)
                tfidfVec[docId] += tfidf(docId, tok);
            cosineVec[docId] = cosineSimilarity(docId, queryTokens);
            bm25Vec[docId] = bm25Score(docId, queryTokens);
        }

        // Quantum Probability Ranking
        auto qRank = QuantumSearchEngine::quantumRank(tfidfVec, cosineVec, bm25Vec);

        // Quantum Walk PageRank on subgraph
        vector<vector<double>> subAdj(nc, vector<double>(nc, 0));
        for (int i = 0; i < nc; i++)
            for (int j = 0; j < nc; j++)
                if (candList[i] < numDocs && candList[j] < numDocs)
                    subAdj[i][j] = docGraph->edgeWeight(candList[i], candList[j]);
        auto qWalk = QuantumSearchEngine::quantumWalk(subAdj, 5);

        // Build final scores
        struct DocScore
        {
            int docId;
            double finalScore, bm25, tfidf, cosine, quantum, pagerank, temporal;
            string filename;
        };

        vector<DocScore> results;
        for (int ci = 0; ci < nc; ci++)
        {
            int docId = candList[ci];
            double qpr = (ci < (int)qWalk.quantumPageRank.size()) ? qWalk.quantumPageRank[ci] : 0;
            double qScore = 0;
            for (const auto &ranked : qRank.rankedDocs)
                if (ranked.first == docId)
                {
                    qScore = ranked.second;
                    break;
                }

            double b25 = bm25Vec[docId];
            double tf = tfidfVec[docId];
            double cos = cosineVec[docId];
            double pr = pageRankVec[docId];
            double temp = temporalDecayScore(docId);

            double norm = max({b25, tf, cos, qScore, pr, 0.001});
            double final_score = (0.30 * b25 + 0.20 * tf + 0.15 * cos + 0.20 * qScore + 0.10 * qpr + 0.05 * temp) / max(norm, 0.001) * 100.0;

            if (final_score > 0.001)
                results.push_back({docId, final_score, b25, tf, cos, qScore, pr, temp, fileNames[docId]});
        }

        QueryMetrics metrics;
        auto betterScore = [](const DocScore &a, const DocScore &b)
        {
            if (a.finalScore == b.finalScore)
                return a.docId < b.docId;
            return a.finalScore > b.finalScore;
        };
        size_t resultLimit = min((size_t)20, results.size());
        auto measureRankingMicros = [&](bool useQuickselect)
        {
            auto benchmarkStart = steady_clock::now();
            size_t iterations = 0;
            volatile double benchmarkCheck = 0.0;
            do
            {
                vector<DocScore> copy = results;
                if (useQuickselect)
                {
                    randomizedQuickselect(copy, resultLimit, betterScore);
                    copy.resize(resultLimit);
                }
                sort(copy.begin(), copy.end(), betterScore);
                if (!copy.empty())
                    benchmarkCheck = copy.front().finalScore;
                iterations++;
            } while (iterations < 1000 &&
                     duration_cast<milliseconds>(steady_clock::now() - benchmarkStart).count() < 2);
            (void)benchmarkCheck;
            long long elapsedNanos = duration_cast<nanoseconds>(steady_clock::now() - benchmarkStart).count();
            return iterations ? elapsedNanos / (1000.0 * iterations) : 0.0;
        };
        metrics.fullSortMicros = measureRankingMicros(false);
        metrics.quickselectMicros = measureRankingMicros(true);

        randomizedQuickselect(results, resultLimit, betterScore);
        results.resize(resultLimit);
        sort(results.begin(), results.end(), betterScore);

        vector<int> bm25Order(candList), tfidfOrder(candList);
        sort(bm25Order.begin(), bm25Order.end(), [&](int a, int b)
             { return bm25Vec[a] == bm25Vec[b] ? a < b : bm25Vec[a] > bm25Vec[b]; });
        sort(tfidfOrder.begin(), tfidfOrder.end(), [&](int a, int b)
             { return tfidfVec[a] == tfidfVec[b] ? a < b : tfidfVec[a] > tfidfVec[b]; });
        unordered_map<int, int> tfidfPosition;
        for (size_t i = 0; i < tfidfOrder.size(); i++)
            tfidfPosition[tfidfOrder[i]] = (int)i;
        vector<int> rankSequence;
        rankSequence.reserve(bm25Order.size());
        for (int id : bm25Order)
        {
            metrics.bm25Ranking.push_back(id);
            rankSequence.push_back(tfidfPosition[id]);
        }
        metrics.tfidfRanking = tfidfOrder;
        metrics.inversionCount = countInversions(move(rankSequence));
        for (const auto &result : results)
            metrics.topDocIds.push_back(result.docId);

        vector<vector<double>> resultCapacity(results.size(), vector<double>(results.size(), 0.0));
        for (size_t i = 0; i < results.size(); i++)
            for (size_t j = i + 1; j < results.size(); j++)
            {
                double weight = docGraph ? docGraph->edgeWeight(results[i].docId, results[j].docId) : 0.0;
                resultCapacity[i][j] = weight;
                resultCapacity[j][i] = weight;
            }
        if (results.size() > 1)
        {
            auto cut = MaxFlow::edmondsKarp(resultCapacity, 0, (int)results.size() - 1);
            metrics.minCut = cut.value;
            vector<bool> inSourceSide(results.size(), false);
            for (int index : cut.sourceSide)
                inSourceSide[index] = true;
            for (size_t i = 0; i < results.size(); i++)
            {
                if (inSourceSide[i])
                    metrics.clusterA.push_back(results[i].docId);
                else
                    metrics.clusterB.push_back(results[i].docId);
            }
        }
        else if (!results.empty())
            metrics.clusterA.push_back(results[0].docId);
        vector<int> coverIndices = MaxFlow::approximateVertexCover(resultCapacity);
        for (int index : coverIndices)
            metrics.vertexCover.push_back(results[index].docId);
        if (results.size() <= 32)
        {
            vector<uint32_t> adjacencyMask(results.size(), 0);
            for (size_t i = 0; i < results.size(); i++)
                for (size_t j = i + 1; j < results.size(); j++)
                    if (resultCapacity[i][j] > 0)
                    {
                        adjacencyMask[i] |= (1u << j);
                        adjacencyMask[j] |= (1u << i);
                    }
            auto exactCover = ExactVertexCover::solve(adjacencyMask, coverIndices);
            metrics.vertexCoverExactSize = (int)exactCover.cover.size();
            metrics.vertexCoverApproxSize = (int)coverIndices.size();
            metrics.vertexCoverApproxRatio = metrics.vertexCoverApproxSize
                                                 ? (double)metrics.vertexCoverExactSize / metrics.vertexCoverApproxSize
                                                 : 0.0;
            for (int index : exactCover.cover)
                metrics.exactVertexCover.push_back(results[index].docId);
        }
        for (const auto &result : results)
        {
            string snippet = extractSnippet(result.docId, rawQuery);
            string lowerQuery = toLowerCase(rawQuery);
            string lowerSnippet = toLowerCase(snippet);
            int overlap = lcsLength(lowerQuery, lowerSnippet);
            size_t denominator = lowerQuery.size() + lowerSnippet.size();
            metrics.lcsScores.push_back(denominator ? (2.0 * overlap / denominator) : 0.0);
        }
        queryMetrics[query] = metrics;

        // Grover search to highlight best result
        vector<double> finalScores;
        for (auto &r : results)
            finalScores.push_back(r.finalScore);
        auto grover = QuantumSearchEngine::groverSearch(finalScores);

        // Post-Quantum ZKP commitment
        string nonce = to_string(time(nullptr));
        pair<string, string> proof = PostQuantumCrypto::zkpCommit(query, nonce);
        string zkCommit = proof.first, zkProof = proof.second;
        string pqHash = PostQuantumCrypto::hashQuery(query);

        // Build JSON response with results
        ostringstream json;
        json << "{";
        json << "\"correction\":\"\",";
        json << "\"originalQuery\":\"" << escapeJsonString(rawQuery) << "\",";
        json << "\"hasResults\":true,";
        json << "\"totalCandidates\":" << nc << ",";

        // Quantum metadata
        json << "\"quantum\":{";
        json << "\"groverIterations\":" << grover.iterations << ",";
        json << "\"groverProbability\":" << fixed << setprecision(6) << grover.probability << ",";
        json << "\"groverExplanation\":\"" << escapeJsonString(grover.explanation) << "\",";
        json << "\"zkpCommitment\":\"" << zkCommit.substr(0, 16) << "...\",";
        json << "\"pqHash\":\"" << pqHash.substr(0, 16) << "...\",";
        json << "\"walkSteps\":5,";
        json << "\"rankingMethod\":\"Quantum Interference (TF-IDF + Cosine + BM25 + PageRank + QuantumWalk)\"";
        json << "},";

        // Timing
        auto endTime = high_resolution_clock::now();
        double ms = duration_cast<microseconds>(endTime - startTime).count() / 1000.0;
        json << "\"searchTimeMs\":" << fixed << setprecision(2) << ms << ",";

        // Results
        json << "\"results\":[";
        for (size_t i = 0; i < results.size(); i++)
        {
            if (i)
                json << ",";
            auto &r = results[i];
            string snippet = extractSnippet(r.docId, rawQuery);
            json << "{";
            json << "\"filename\":\"" << escapeJsonString(r.filename) << "\",";
            json << "\"displayName\":\"" << escapeJsonString(getFilenameDisplay(r.filename)) << "\",";
            json << "\"occurrences\":" << (int)r.finalScore << ",";
            json << "\"snippet\":\"" << escapeJsonString(snippet) << "\",";
            json << "\"scores\":{";
            json << "\"final\":" << fixed << setprecision(4) << r.finalScore << ",";
            json << "\"bm25\":" << r.bm25 << ",";
            json << "\"tfidf\":" << r.tfidf << ",";
            json << "\"cosine\":" << r.cosine << ",";
            json << "\"quantum\":" << r.quantum << ",";
            json << "\"pagerank\":" << r.pagerank << ",";
            json << "\"lcs\":" << metrics.lcsScores[i];
            json << "},";
            json << "\"isGroverTop\":" << (i == 0 && grover.foundIndex >= 0 ? "true" : "false");
            json << "}";
        }
        json << "]}";

        string result = json.str();
        queryCache.put(query, result);
        addToHistory(rawQuery);

        cout << "✅ Search done in " << ms << "ms, " << results.size() << " results" << endl;
        return result;
    }

    // ════════════════════════════════════════════════════════════
    //  POSITIONAL / PHRASE / PROXIMITY SEARCH
    // ════════════════════════════════════════════════════════════
    vector<vector<string>> extractQuotedPhrases(const string &query, string &remaining)
    {
        vector<vector<string>> phrases;
        remaining.clear();
        size_t i = 0;
        while (i < query.size())
        {
            if (query[i] == '"')
            {
                size_t close = query.find('"', i + 1);
                if (close == string::npos)
                {
                    remaining += query.substr(i);
                    break;
                }
                auto phrase = tokenize(toLowerCase(query.substr(i + 1, close - i - 1)));
                if (!phrase.empty())
                    phrases.push_back(phrase);
                i = close + 1;
            }
            else
            {
                remaining += query[i];
                i++;
            }
        }
        return phrases;
    }

    string phraseSearchJSON(const string &rawQuery)
    {
        string cacheKey = toLowerCase(rawQuery);
        string cached;
        if (queryCache.get(cacheKey, cached))
            return cached;
        if (numDocs == 0)
            buildIndexParallel();

        vector<vector<string>> phrases;
        string remaining;
        phrases = extractQuotedPhrases(rawQuery, remaining);
        if (phrases.empty())
        {
            auto fallback = tokenize(toLowerCase(rawQuery));
            if (fallback.size() >= 2)
                phrases.push_back(fallback);
        }
        auto remainingTerms = uniqueTokens(tokenize(toLowerCase(remaining)));

        struct Candidate
        {
            int docId;
            int phraseScore;
            double relevance;
        };
        vector<Candidate> candidates;
        for (int docId = 0; docId < numDocs; docId++)
        {
            int phraseScore = 0;
            bool ok = true;
            for (const auto &phrase : phrases)
            {
                int freq = phraseFrequency(docId, phrase);
                if (freq == 0)
                {
                    ok = false;
                    break;
                }
                phraseScore += freq * (int)phrase.size() * 10;
            }
            if (!ok)
                continue;
            for (const auto &term : remainingTerms)
                if (termFreq[docId].count(term) == 0)
                {
                    ok = false;
                    break;
                }
            if (!ok)
                continue;
            double relevance = phraseScore;
            for (const auto &term : remainingTerms)
                relevance += tfidf(docId, term);
            relevance += bm25Score(docId, remainingTerms);
            candidates.push_back({docId, phraseScore, relevance});
        }
        sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b)
             {
                 if (a.phraseScore != b.phraseScore)
                     return a.phraseScore > b.phraseScore;
                 if (a.relevance != b.relevance)
                     return a.relevance > b.relevance;
                 return a.docId < b.docId;
             });
        if ((int)candidates.size() > 20)
            candidates.resize(20);

        ostringstream phraseArray;
        phraseArray << "[";
        for (size_t i = 0; i < phrases.size(); i++)
        {
            if (i)
                phraseArray << ",";
            phraseArray << "[";
            for (size_t j = 0; j < phrases[i].size(); j++)
            {
                if (j)
                    phraseArray << ",";
                phraseArray << "\"" << escapeJsonString(phrases[i][j]) << "\"";
            }
            phraseArray << "]";
        }
        phraseArray << "]";
        ostringstream remainingArray;
        remainingArray << "[";
        for (size_t i = 0; i < remainingTerms.size(); i++)
        {
            if (i)
                remainingArray << ",";
            remainingArray << "\"" << escapeJsonString(remainingTerms[i]) << "\"";
        }
        remainingArray << "]";

        ostringstream json;
        json << "{\"mode\":\"phrase\",\"originalQuery\":\"" << escapeJsonString(rawQuery)
             << "\",\"phrases\":" << phraseArray.str()
             << ",\"remainingTerms\":" << remainingArray.str()
             << ",\"hasResults\":" << (candidates.empty() ? "false" : "true")
             << ",\"correction\":\"\",\"searchTimeMs\":0,\"quantum\":{},\"results\":[";
        for (size_t i = 0; i < candidates.size(); i++)
        {
            if (i)
                json << ",";
            const auto &candidate = candidates[i];
            json << "{\"filename\":\"" << escapeJsonString(fileNames[candidate.docId])
                 << "\",\"displayName\":\"" << escapeJsonString(getFilenameDisplay(fileNames[candidate.docId]))
                 << "\",\"occurrences\":" << candidate.phraseScore
                 << ",\"snippet\":\"" << escapeJsonString(extractSnippet(candidate.docId, rawQuery))
                 << "\",\"scores\":{\"phrase\":" << fixed << setprecision(4) << candidate.phraseScore
                 << ",\"relevance\":" << candidate.relevance << "}}";
        }
        json << "]}";
        string result = json.str();
        queryCache.put(cacheKey, result);
        addToHistory(rawQuery);
        return result;
    }

    string nearSearchJSON(const string &rawQuery, int distance = 5, int limit = 20)
    {
        if (numDocs == 0)
            buildIndexParallel();
        auto terms = uniqueTokens(tokenize(toLowerCase(rawQuery)));
        ostringstream json;
        json << "{\"mode\":\"proximity\",\"distance\":" << distance
             << ",\"originalQuery\":\"" << escapeJsonString(rawQuery) << "\",\"results\":[";
        if (terms.size() < 2)
        {
            json << "],\"hasResults\":false,\"correction\":\"\",\"quantum\":{}}";
            return json.str();
        }
        struct Candidate
        {
            int docId;
            int nearScore;
            double relevance;
        };
        vector<Candidate> candidates;
        for (int docId = 0; docId < numDocs; docId++)
        {
            int nearScore = nearFrequency(docId, terms, distance);
            if (nearScore == 0)
                continue;
            double relevance = nearScore * 10.0 + bm25Score(docId, terms);
            candidates.push_back({docId, nearScore, relevance});
        }
        sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b)
             {
                 if (a.nearScore != b.nearScore)
                     return a.nearScore > b.nearScore;
                 return a.relevance > b.relevance;
             });
        if ((int)candidates.size() > limit)
            candidates.resize(limit);
        for (size_t i = 0; i < candidates.size(); i++)
        {
            if (i)
                json << ",";
            const auto &candidate = candidates[i];
            json << "{\"filename\":\"" << escapeJsonString(fileNames[candidate.docId])
                 << "\",\"displayName\":\"" << escapeJsonString(getFilenameDisplay(fileNames[candidate.docId]))
                 << "\",\"occurrences\":" << candidate.nearScore
                 << ",\"snippet\":\"" << escapeJsonString(extractSnippet(candidate.docId, rawQuery))
                 << "\",\"scores\":{\"near\":" << fixed << setprecision(4) << candidate.nearScore
                 << ",\"relevance\":" << candidate.relevance << "}}";
        }
        json << "],\"hasResults\":" << (candidates.empty() ? "false" : "true")
             << ",\"correction\":\"\",\"quantum\":{}}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  GREEDY MAXIMUM-COVERAGE DIVERSIFICATION
    // ════════════════════════════════════════════════════════════
    string diverseSearchJSON(const string &rawQuery, int limit = 10, bool useConcepts = true)
    {
        if (numDocs == 0)
            buildIndexParallel();
        auto queryTokens = uniqueTokens(tokenize(toLowerCase(rawQuery)));
        ostringstream json;
        json << "{\"mode\":\"diverse\",\"originalQuery\":\"" << escapeJsonString(rawQuery) << "\",\"results\":[";
        if (queryTokens.empty())
        {
            json << "],\"hasResults\":false,\"correction\":\"\",\"quantum\":{}}";
            return json.str();
        }

        unordered_set<int> candidateSet;
        for (const auto &term : queryTokens)
            if (invertedIndex.count(term))
                for (const auto &posting : invertedIndex[term])
                    candidateSet.insert(posting.first);
        vector<int> candidates(candidateSet.begin(), candidateSet.end());
        sort(candidates.begin(), candidates.end());
        if (candidates.empty())
        {
            json << "],\"hasResults\":false,\"correction\":\"\",\"quantum\":{}}";
            return json.str();
        }

        vector<string> universe = queryTokens;
        unordered_map<string, int> universeIndex;
        unordered_map<string, double> universeWeight;
        for (const auto &term : queryTokens)
        {
            universeIndex[term] = (int)universeIndex.size();
            universeWeight[term] = termIdf(term);
        }
        if (useConcepts)
        {
            for (const auto &term : queryTokens)
            {
                if (!invertedIndex.count(term))
                    continue;
                unordered_map<string, int> coTermFreq;
                for (const auto &posting : invertedIndex[term])
                    for (const auto &coEntry : termFreq[posting.first])
                        if (coEntry.first != term && coEntry.first.size() > 3)
                            coTermFreq[coEntry.first] += coEntry.second;
                vector<pair<string, int>> ranked(coTermFreq.begin(), coTermFreq.end());
                sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b)
                     { return a.second > b.second; });
                int added = 0;
                for (const auto &entry : ranked)
                {
                    if (added >= 3)
                        break;
                    if (universeIndex.count(entry.first))
                        continue;
                    universeIndex[entry.first] = (int)universe.size();
                    universe.push_back(entry.first);
                    universeWeight[entry.first] = 0.35 * termIdf(entry.first);
                    added++;
                }
            }
        }

        int U = (int)universe.size(), C = (int)candidates.size();
        vector<vector<char>> covered(C, vector<char>(U, 0));
        vector<double> relevance(C, 0.0), initialGain(C, 0.0);
        for (int c = 0; c < C; c++)
        {
            int docId = candidates[c];
            for (int u = 0; u < U; u++)
                if (termFreq[docId].count(universe[u]))
                    covered[c][u] = 1;
            relevance[c] = bm25Score(docId, queryTokens);
            for (int u = 0; u < U; u++)
                if (covered[c][u])
                    initialGain[c] += universeWeight[universe[u]];
        }

        vector<char> coveredGlobal(U, 0);
        double totalWeight = 0, coveredWeight = 0;
        for (const auto &entry : universeWeight)
            totalWeight += entry.second;
        priority_queue<pair<double, int>> pq;
        for (int c = 0; c < C; c++)
            if (initialGain[c] > 1e-12)
                pq.push({initialGain[c], c});

        vector<int> selected;
        vector<double> selectedGain;
        unordered_set<int> selectedSet;
        while ((int)selected.size() < limit && !pq.empty() && pq.top().first > 1e-12)
        {
            auto top = pq.top();
            pq.pop();
            int ci = top.second;
            double gain = 0;
            for (int u = 0; u < U; u++)
                if (covered[ci][u] && !coveredGlobal[u])
                    gain += universeWeight[universe[u]];
            if (gain <= 1e-12)
            {
                pq.push({0.0, ci});
                continue;
            }
            if (pq.empty() || gain >= pq.top().first - 1e-12)
            {
                selected.push_back(ci);
                selectedSet.insert(ci);
                selectedGain.push_back(gain);
                coveredWeight += gain;
                for (int u = 0; u < U; u++)
                    if (covered[ci][u])
                        coveredGlobal[u] = 1;
            }
            else
                pq.push({gain, ci});
        }

        if ((int)selected.size() < limit)
        {
            vector<int> remaining;
            for (int c = 0; c < C; c++)
                if (!selectedSet.count(c))
                    remaining.push_back(c);
            sort(remaining.begin(), remaining.end(), [&](int a, int b)
                 {
                     if (relevance[a] != relevance[b])
                         return relevance[a] > relevance[b];
                     return candidates[a] < candidates[b];
                 });
            for (int c : remaining)
            {
                if ((int)selected.size() >= limit)
                    break;
                selected.push_back(c);
                selectedSet.insert(c);
                selectedGain.push_back(0.0);
                for (int u = 0; u < U; u++)
                    if (covered[c][u])
                        coveredGlobal[u] = 1;
            }
        }

        vector<string> coveredTerms;
        for (int u = 0; u < U; u++)
            if (coveredGlobal[u])
                coveredTerms.push_back(universe[u]);
        double coverageRatio = totalWeight > 0 ? coveredWeight / totalWeight : 0.0;

        return diverseResultsJSON(rawQuery, queryTokens, candidates, selected, selectedGain,
                                  relevance, covered, universe, U, coveredTerms, coverageRatio,
                                  totalWeight, C, limit, useConcepts);
    }

    string diverseResultsJSON(const string &rawQuery, const vector<string> &queryTokens,
                              const vector<int> &candidates, const vector<int> &selected,
                              const vector<double> &selectedGain, const vector<double> &relevance,
                              const vector<vector<char>> &covered, const vector<string> &universe,
                              int U, const vector<string> &coveredTerms, double coverageRatio,
                              double totalWeight, int C, int limit, bool useConcepts)
    {
        ostringstream json;
        json << "{\"mode\":\"diverse\",\"originalQuery\":\"" << escapeJsonString(rawQuery) << "\",\"results\":[";
        for (size_t i = 0; i < selected.size(); i++)
        {
            if (i)
                json << ",";
            int ci = selected[i];
            int docId = candidates[ci];
            int coveredCount = 0;
            for (int u = 0; u < U; u++)
                if (covered[ci][u])
                    coveredCount++;
            double diversityScore = totalWeight > 0 ? selectedGain[i] / totalWeight : 0.0;
            json << "{\"filename\":\"" << escapeJsonString(fileNames[docId])
                 << "\",\"displayName\":\"" << escapeJsonString(getFilenameDisplay(fileNames[docId]))
                 << "\",\"occurrences\":" << (int)(relevance[ci] * 100)
                 << ",\"snippet\":\"" << escapeJsonString(extractSnippet(docId, rawQuery))
                 << "\",\"scores\":{\"diversity\":" << fixed << setprecision(4) << diversityScore
                 << ",\"bm25\":" << relevance[ci] << ",\"coverage\":" << coveredCount
                 << ",\"selection\":\"" << (selectedGain[i] > 0 ? "greedy-coverage" : "relevance-fill") << "\"}}";
        }
        json << "],\"hasResults\":" << (selected.empty() ? "false" : "true")
             << ",\"correction\":\"\",\"searchTimeMs\":0,\"quantum\":{},"
             << "\"diversity\":{\"algorithm\":\"lazy-greedy maximum coverage\",\"universeSize\":" << U
             << ",\"candidateDocs\":" << C << ",\"coveredTerms\":" << coveredTerms.size()
             << ",\"coverageScore\":" << fixed << setprecision(6) << coverageRatio
             << ",\"approximationGuarantee\":0.632,\"useConcepts\":" << (useConcepts ? "true" : "false")
             << ",\"coveredTermList\":[";
        for (size_t i = 0; i < coveredTerms.size(); i++)
        {
            if (i)
                json << ",";
            json << "\"" << escapeJsonString(coveredTerms[i]) << "\"";
        }
        json << "]}}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  BFS QUERY EXPANSION ON LOCAL TERM CO-OCCURRENCE GRAPH
    // ════════════════════════════════════════════════════════════
    string queryExpansionJSON(const string &rawQuery, int depth = 2, int limit = 10)
    {
        if (numDocs == 0)
            buildIndexParallel();
        auto queryTokens = uniqueTokens(tokenize(toLowerCase(rawQuery)));
        ostringstream json;
        json << "{\"query\":\"" << escapeJsonString(rawQuery) << "\",\"depth\":" << depth
             << ",\"expansions\":[";
        if (queryTokens.empty())
        {
            json << "],\"hasResults\":false}";
            return json.str();
        }

        unordered_map<string, unordered_map<string, double>> localGraph;
        unordered_set<string> querySet(queryTokens.begin(), queryTokens.end());
        for (const auto &term : queryTokens)
        {
            if (!invertedIndex.count(term))
                continue;
            unordered_map<string, int> coTermFreq;
            for (const auto &posting : invertedIndex[term])
                for (const auto &entry : termFreq[posting.first])
                    if (entry.first != term && entry.first.size() > 3)
                        coTermFreq[entry.first] += entry.second;
            vector<pair<string, int>> ranked(coTermFreq.begin(), coTermFreq.end());
            sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b)
                 { return a.second > b.second; });
            int added = 0;
            for (const auto &entry : ranked)
            {
                if (added >= 12)
                    break;
                double weight = (double)entry.second /
                                (double)(docFreq[term] + docFreq[entry.first] + 1);
                localGraph[term][entry.first] = weight;
                added++;
            }
        }

        unordered_map<string, double> scores;
        unordered_map<string, string> via;
        unordered_map<string, double> frontier;
        for (const auto &term : queryTokens)
            frontier[term] = 1.0;
        for (int level = 0; level < depth && !frontier.empty(); level++)
        {
            unordered_map<string, double> nextFrontier;
            for (const auto &entry : frontier)
            {
                const string &term = entry.first;
                double base = entry.second;
                auto neighbors = localGraph.find(term);
                if (neighbors == localGraph.end())
                    continue;
                for (const auto &neighbor : neighbors->second)
                {
                    if (querySet.count(neighbor.first))
                        continue;
                    double add = base * neighbor.second * pow(0.55, level + 1);
                    nextFrontier[neighbor.first] += add;
                    scores[neighbor.first] += add;
                    if (!via.count(neighbor.first) || add > scores[neighbor.first] * 0.25)
                        via[neighbor.first] = term;
                }
            }
            frontier = move(nextFrontier);
        }

        vector<pair<string, double>> ranked(scores.begin(), scores.end());
        sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b)
             { return a.second > b.second; });
        int emitted = 0;
        for (const auto &entry : ranked)
        {
            if (emitted >= limit)
                break;
            if (emitted)
                json << ",";
            json << "{\"term\":\"" << escapeJsonString(entry.first)
                 << "\",\"score\":" << fixed << setprecision(6) << entry.second
                 << ",\"via\":\"" << escapeJsonString(via[entry.first]) << "\"}";
            emitted++;
        }
        json << "],\"hasResults\":" << (emitted > 0 ? "true" : "false") << "}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  BIPARTITE MATCHING + MIN-CUT / KÖNIG VERTEX COVER
    // ════════════════════════════════════════════════════════════
    string matchingAnalysisJSON(const string &rawQuery)
    {
        if (numDocs == 0)
            buildIndexParallel();
        auto terms = uniqueTokens(tokenize(toLowerCase(rawQuery)));
        ostringstream json;
        json << "{\"query\":\"" << escapeJsonString(rawQuery) << "\",\"terms\":" << terms.size();
        if (terms.empty())
        {
            json << ",\"error\":\"Empty query\"}";
            return json.str();
        }

        unordered_set<int> candidateSet;
        for (const auto &term : terms)
            if (invertedIndex.count(term))
                for (const auto &posting : invertedIndex[term])
                    candidateSet.insert(posting.first);
        vector<int> docs(candidateSet.begin(), candidateSet.end());
        sort(docs.begin(), docs.end());
        int T = (int)terms.size(), C = (int)docs.size();
        unordered_map<int, int> docIndex;
        for (int i = 0; i < C; i++)
            docIndex[docs[i]] = i;
        vector<vector<int>> adjacency(T);
        for (int i = 0; i < T; i++)
            for (int j = 0; j < C; j++)
                if (termFreq[docs[j]].count(terms[i]))
                    adjacency[i].push_back(j);

        auto matching = HopcroftKarp::solve(T, C, adjacency);
        int nodeCount = 2 + T + C;
        int source = 0, sink = nodeCount - 1;
        vector<vector<double>> capacity(nodeCount, vector<double>(nodeCount, 0.0));
        for (int i = 0; i < T; i++)
        {
            capacity[source][1 + i] = 1.0;
            for (int docIdx : adjacency[i])
                capacity[1 + i][1 + T + docIdx] = 1.0;
        }
        for (int j = 0; j < C; j++)
            capacity[1 + T + j][sink] = 1.0;
        auto cut = MaxFlow::edmondsKarp(capacity, source, sink);

        vector<bool> inSource(nodeCount, false);
        for (int node : cut.sourceSide)
            if (node >= 0 && node < nodeCount)
                inSource[node] = true;
        vector<string> coverTerms, coverDocs, matches, unmatched;
        for (int i = 0; i < T; i++)
        {
            if (matching.termToDoc[i] == -1)
                unmatched.push_back(terms[i]);
            if (!inSource[1 + i])
                coverTerms.push_back(terms[i]);
            else if (matching.termToDoc[i] != -1)
                matches.push_back("\"" + escapeJsonString(terms[i]) + "→" +
                                  escapeJsonString(fileNames[docs[matching.termToDoc[i]]]) + "\"");
        }
        for (int j = 0; j < C; j++)
            if (inSource[1 + T + j])
                coverDocs.push_back(to_string(docs[j]));

        json << ",\"candidateDocs\":" << C << ",\"matchingSize\":" << matching.matching
             << ",\"maximumPossible\":" << min(T, C) << ",\"minCutCapacity\":" << fixed
             << setprecision(3) << cut.value << ",\"algorithms\":\"Hopcroft-Karp O(E√V) + Edmonds-Karp\","
             << "\"unmatchedTerms\":[";
        for (size_t i = 0; i < unmatched.size(); i++)
        {
            if (i)
                json << ",";
            json << "\"" << escapeJsonString(unmatched[i]) << "\"";
        }
        json << "],\"matches\":[";
        for (size_t i = 0; i < matches.size(); i++)
        {
            if (i)
                json << ",";
            json << matches[i];
        }
        json << "],\"konigVertexCover\":{\"terms\":[";
        for (size_t i = 0; i < coverTerms.size(); i++)
        {
            if (i)
                json << ",";
            json << "\"" << escapeJsonString(coverTerms[i]) << "\"";
        }
        json << "],\"docs\":[";
        for (size_t i = 0; i < coverDocs.size(); i++)
        {
            if (i)
                json << ",";
            json << coverDocs[i];
        }
        json << "],\"size\":" << (coverTerms.size() + coverDocs.size()) << "}}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  MINHASH + LSH NEAR-DUPLICATES / RELATED DOCS
    // ════════════════════════════════════════════════════════════
    string nearDuplicateJSON(double threshold, int limit)
    {
        ensureMinHashIndex();
        ostringstream json;
        json << "{\"threshold\":" << fixed << setprecision(3) << threshold << ",\"pairs\":[";
        if (minHashIndex)
        {
            auto pairs = minHashIndex->nearDuplicates(threshold, limit);
            for (size_t i = 0; i < pairs.size(); i++)
            {
                if (i)
                    json << ",";
                const auto &pair = pairs[i];
                json << "{\"a\":" << pair.a << ",\"b\":" << pair.b
                     << ",\"similarity\":" << fixed << setprecision(4) << pair.similarity
                     << ",\"filenameA\":\"" << escapeJsonString(fileNames[pair.a])
                     << "\",\"filenameB\":\"" << escapeJsonString(fileNames[pair.b]) << "\"}";
            }
        }
        json << "],\"stats\":{\"documents\":" << numDocs
             << ",\"candidatePairs\":" << (minHashIndex ? minHashIndex->candidatePairCount() : 0)
             << ",\"hashes\":64,\"bands\":16}}";
        return json.str();
    }

    string relatedDocsJSON(const string &docName, const string &query, int limit)
    {
        if (numDocs == 0)
            buildIndexParallel();
        vector<double> seed(numDocs, 0.0);
        bool docMode = false;
        int seedDoc = resolveDocumentId(docName);
        if (seedDoc >= 0)
        {
            seed[seedDoc] = 1.0;
            docMode = true;
        }
        else
        {
            auto tokens = uniqueTokens(tokenize(toLowerCase(query)));
            unordered_set<int> candidates;
            for (const auto &term : tokens)
                if (invertedIndex.count(term))
                    for (const auto &posting : invertedIndex[term])
                        candidates.insert(posting.first);
            for (int docId : candidates)
                seed[docId] = bm25Score(docId, tokens) + 0.01;
        }
        if (accumulate(seed.begin(), seed.end(), 0.0) <= 0)
            return "{\"related\":[],\"hasResults\":false}";
        if (docMode)
            ensureMinHashIndex();
        auto ranks = docGraph ? docGraph->personalizedPageRank(seed) : vector<double>(numDocs, 0.0);
        vector<int> order(numDocs);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int a, int b)
             {
                 if (ranks[a] != ranks[b])
                     return ranks[a] > ranks[b];
                 return a < b;
             });
        ostringstream json;
        json << "{\"mode\":\"" << (docMode ? "document" : "query") << "\",\"related\":[";
        int emitted = 0;
        for (int docId : order)
        {
            if (docMode && docId == seedDoc)
                continue;
            if (emitted >= limit)
                break;
            if (emitted)
                json << ",";
            json << "{\"docId\":" << docId << ",\"filename\":\"" << escapeJsonString(fileNames[docId])
                 << "\",\"displayName\":\"" << escapeJsonString(getFilenameDisplay(fileNames[docId]))
                 << "\",\"personalizedPageRank\":" << fixed << setprecision(8) << ranks[docId]
                 << ",\"globalPageRank\":" << pageRankVec[docId];
            if (docMode && minHashIndex)
                json << ",\"minHashSimilarity\":" << fixed << setprecision(4)
                     << minHashIndex->similarity(seedDoc, docId);
            json << "}";
            emitted++;
        }
        json << "],\"hasResults\":" << (emitted > 0 ? "true" : "false") << "}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  SUFFIX ARRAY SUBSTRING SEARCH
    // ════════════════════════════════════════════════════════════
    string suffixSearchJSON(const string &pattern, int limit)
    {
        ensureSuffixIndex();
        ostringstream json;
        json << "{\"mode\":\"suffix-array\",\"query\":\"" << escapeJsonString(pattern)
             << "\",\"results\":[";
        if (suffixIndex)
        {
            auto occurrences = suffixIndex->search(toLowerCase(pattern), limit);
            for (size_t i = 0; i < occurrences.size(); i++)
            {
                if (i)
                    json << ",";
                const auto &occ = occurrences[i];
                json << "{\"docId\":" << occ.docId
                     << ",\"filename\":\"" << escapeJsonString(fileNames[occ.docId])
                     << "\",\"offset\":" << occ.offset
                     << ",\"snippet\":\"" << escapeJsonString(snippetAround(occ.docId, occ.offset, (int)pattern.size()))
                     << "\"}";
            }
        }
        json << "],\"hasResults\":" << ((suffixIndex && !suffixIndex->search(toLowerCase(pattern), 1).empty()) ? "true" : "false")
             << ",\"stats\":{\"documents\":" << numDocs
             << ",\"textLength\":" << (suffixIndex ? suffixIndex->textLength() : 0) << "}}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  WEIGHTED INTERVAL SCHEDULING FOR SNIPPETS
    // ════════════════════════════════════════════════════════════
    string extractSnippetsJSON(const string &filename, const string &searchTerm, int maxChars)
    {
        int docId = resolveDocumentId(filename);
        ostringstream json;
        if (docId < 0)
        {
            json << "{\"error\":\"Unknown document\",\"passages\":[]}";
            return json.str();
        }
        string content = getDocumentContent(docId);
        auto queryTokens = uniqueTokens(tokenize(toLowerCase(searchTerm)));
        struct Sentence
        {
            int start;
            int end;
            double weight;
        };
        vector<Sentence> sentences;
        int start = 0;
        string lowerContent = toLowerCase(content);
        for (size_t i = 0; i < content.size(); i++)
        {
            if (content[i] != '.')
                continue;
            int end = (int)i + 1;
            string sentence = content.substr(start, end - start);
            string lowerSentence = lowerContent.substr(start, end - start);
            int occurrences = 0, distinct = 0;
            for (const auto &term : queryTokens)
            {
                size_t pos = 0;
                int count = 0;
                while ((pos = lowerSentence.find(term, pos)) != string::npos)
                {
                    count++;
                    pos += term.size();
                }
                if (count)
                    distinct++;
                occurrences += count;
            }
            double weight = occurrences * 10.0 + distinct * 5.0 - (end - start) * 0.01;
            if (weight > 0)
                sentences.push_back({start, end, weight});
            start = end;
        }
        if (start < (int)content.size())
        {
            string sentence = content.substr(start);
            string lowerSentence = lowerContent.substr(start);
            int occurrences = 0, distinct = 0;
            for (const auto &term : queryTokens)
            {
                size_t pos = 0;
                int count = 0;
                while ((pos = lowerSentence.find(term, pos)) != string::npos)
                {
                    count++;
                    pos += term.size();
                }
                if (count)
                    distinct++;
                occurrences += count;
            }
            double weight = occurrences * 10.0 + distinct * 5.0 - sentence.size() * 0.01;
            if (weight > 0)
                sentences.push_back({start, (int)content.size(), weight});
        }

        struct Passage
        {
            int start;
            int end;
            double weight;
            int sentences;
        };
        vector<Passage> passages;
        for (size_t i = 0; i < sentences.size(); i++)
        {
            double weight = 0;
            for (size_t len = 1; len <= 3 && i + len <= sentences.size(); len++)
            {
                weight += sentences[i + len - 1].weight * pow(0.92, len - 1);
                int pStart = sentences[i].start;
                int pEnd = sentences[i + len - 1].end;
                if (pEnd - pStart <= maxChars)
                    passages.push_back({pStart, pEnd, weight, (int)len});
            }
        }
        sort(passages.begin(), passages.end(), [](const Passage &a, const Passage &b)
             {
                 if (a.end != b.end)
                     return a.end < b.end;
                 return a.start < b.start;
             });
        int m = (int)passages.size();
        vector<int> previous(m, -1), dp(m, 0), take(m, 0);
        for (int i = 0; i < m; i++)
        {
            int lo = 0, hi = i - 1, best = -1;
            while (lo <= hi)
            {
                int mid = (lo + hi) / 2;
                if (passages[mid].end <= passages[i].start)
                {
                    best = mid;
                    lo = mid + 1;
                }
                else
                    hi = mid - 1;
            }
            previous[i] = best;
            int withPassage = passages[i].weight + (best >= 0 ? dp[best] : 0);
            int withoutPassage = i > 0 ? dp[i - 1] : 0;
            if (withPassage > withoutPassage)
            {
                dp[i] = withPassage;
                take[i] = 1;
            }
            else
            {
                dp[i] = withoutPassage;
                take[i] = 0;
            }
        }
        vector<Passage> selected;
        int totalChars = 0;
        for (int i = m - 1; i >= 0;)
        {
            if (take[i])
            {
                selected.push_back(passages[i]);
                totalChars += passages[i].end - passages[i].start;
                i = previous[i];
            }
            else
                i--;
        }
        reverse(selected.begin(), selected.end());
        while (!selected.empty() && totalChars > maxChars)
        {
            auto weakest = min_element(selected.begin(), selected.end(), [](const Passage &a, const Passage &b)
                                       { return a.weight < b.weight; });
            totalChars -= weakest->end - weakest->start;
            selected.erase(weakest);
        }

        json << "{\"filename\":\"" << escapeJsonString(filename)
             << "\",\"searchTerm\":\"" << escapeJsonString(searchTerm)
             << "\",\"algorithm\":\"weighted-interval-scheduling\",\"totalChars\":" << totalChars
             << ",\"passages\":[";
        for (size_t i = 0; i < selected.size(); i++)
        {
            if (i)
                json << ",";
            const auto &passage = selected[i];
            string text = content.substr(passage.start, passage.end - passage.start);
            text.erase(remove(text.begin(), text.end(), '\n'), text.end());
            text.erase(remove(text.begin(), text.end(), '\r'), text.end());
            json << "{\"start\":" << passage.start << ",\"end\":" << passage.end
                 << ",\"score\":" << fixed << setprecision(3) << passage.weight
                 << ",\"sentences\":" << passage.sentences
                 << ",\"text\":\"" << escapeJsonString(text) << "\"}";
        }
        json << "]}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  SUGGESTIONS: Trie-based autocomplete (Algorithms #3, #4)
    // ════════════════════════════════════════════════════════════
    string suggestJSON(const string &prefix)
    {
        string lp = toLowerCase(prefix);
        if (numDocs == 0)
            buildIndexParallel();

        auto trieResults = autoTrie.suggest(lp, 8);
        bool radixConfirm = radixTree.startsWith(lp);

        ostringstream json;
        json << "[";
        for (size_t i = 0; i < trieResults.size(); i++)
        {
            if (i)
                json << ",";
            json << "{\"text\":\"" << escapeJsonString(trieResults[i].first)
                 << "\",\"freq\":" << trieResults[i].second
                 << ",\"type\":\"trie\"}";
        }
        json << "]";

        cout << "💡 Suggestions for '" << prefix << "': " << trieResults.size()
             << " (radix confirms: " << (radixConfirm ? "yes" : "no") << ")" << endl;
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  QUANTUM ANALYSIS ENDPOINT (Unique Feature)
    // ════════════════════════════════════════════════════════════
    string quantumAnalysisJSON(const string &query)
    {
        string lq = toLowerCase(query);
        auto tokens = tokenize(lq);

        // ========== FIX: Only search for documents containing the query term ==========
        // Collect relevant documents (not all documents)
        unordered_set<int> relevantDocs;

        for (const auto &tok : tokens)
        {
            if (invertedIndex.count(tok))
            {
                for (const auto &posting : invertedIndex[tok])
                {
                    relevantDocs.insert(posting.first);
                }
            }
        }

        // If no relevant docs found, use all docs as fallback
        int docCount = relevantDocs.empty() ? numDocs : relevantDocs.size();
        vector<double> allScores(docCount, 0);

        if (!relevantDocs.empty())
        {
            // Score only relevant documents
            vector<int> docList(relevantDocs.begin(), relevantDocs.end());
            for (int i = 0; i < docCount; i++)
            {
                int docId = docList[i];
                allScores[i] = bm25Score(docId, tokens);
            }
        }
        else
        {
            // Fallback: score all documents
            for (int i = 0; i < numDocs; i++)
                allScores[i] = bm25Score(i, tokens);
        }

        // Grover simulation on the relevant document set
        auto grover = QuantumSearchEngine::groverSearch(allScores);

        // Update the explanation to reflect actual document count
        ostringstream fixedExplanation;
        fixedExplanation << "Grover ran " << grover.iterations << " iterations on "
                         << docCount << " docs (containing '" << query << "'). "
                         << "Target amplified from " << fixed << setprecision(4)
                         << (1.0 / max(docCount, 1)) << " to " << grover.probability
                         << " (speedup: O(√" << docCount << ")=" << grover.iterations
                         << " vs O(" << docCount << "))";
        grover.explanation = fixedExplanation.str();

        // ZKP proof for the query
        string nonce = to_string((long long)time(nullptr));
        pair<string, string> commitment = PostQuantumCrypto::zkpCommit(lq, nonce);
        string commit = commitment.first, proof = commitment.second;
        bool verified = PostQuantumCrypto::zkpVerify(commit, proof, lq, nonce);

        // Bloom filter false positive rate (constant per query)
        double fpRate = bloomFilter.falsePositiveRate(invertedIndex.size());

        // Compression stats
        int totalUncompressed = 0, totalCompressed = 0;
        for (const auto &entry : compressedPostings)
        {
            totalCompressed += entry.second.size();
            if (invertedIndex.count(entry.first))
                totalUncompressed += invertedIndex[entry.first].size() * 4;
        }

        ostringstream json;
        json << "{";
        json << "\"query\":\"" << escapeJsonString(query) << "\",";
        json << "\"relevantDocs\":" << docCount << ",";
        json << "\"grover\":{";
        json << "\"iterations\":" << grover.iterations << ",";
        json << "\"probability\":" << fixed << setprecision(6) << grover.probability << ",";
        json << "\"explanation\":\"" << escapeJsonString(grover.explanation) << "\",";
        json << "\"amplitudeHistory\":[";
        for (size_t i = 0; i < grover.amplitudeHistory.size(); i++)
        {
            if (i)
                json << ",";
            json << fixed << setprecision(6) << grover.amplitudeHistory[i];
        }
        json << "]},";
        json << "\"postQuantum\":{";
        json << "\"algorithm\":\"CRYSTALS-Kyber inspired lattice hash\",";
        json << "\"commitment\":\"" << commit << "\",";
        json << "\"proof\":\"" << proof.substr(0, 16) << "...\",";
        json << "\"verified\":" << (verified ? "true" : "false") << ",";
        json << "\"modulus\":" << 3329 << ",";
        json << "\"polynomialDegree\":16";
        json << "},";
        json << "\"bloomFilter\":{";
        json << "\"hashFunctions\":7,";
        json << "\"falsePositiveRate\":" << fpRate << ",";
        json << "\"vocabularySize\":" << (int)invertedIndex.size();
        json << "},";
        json << "\"compression\":{";
        json << "\"algorithm\":\"Variable-Byte Delta Encoding\",";
        json << "\"uncompressedBytes\":" << totalUncompressed << ",";
        json << "\"compressedBytes\":" << totalCompressed << ",";
        json << "\"ratio\":" << (totalCompressed > 0 ? (double)totalUncompressed / totalCompressed : 1.0) << ",";
        json << "\"huffmanRawBytes\":" << rawCorpusBytes << ",";
        json << "\"huffmanCompressedBytes\":" << compressedCorpusBytes << ",";
        json << "\"huffmanRatio\":" << (compressedCorpusBytes ? (double)rawCorpusBytes / compressedCorpusBytes : 1.0);
        json << "},";
        json << "\"index\":{";
        json << "\"documents\":" << numDocs << ",";
        json << "\"terms\":" << (int)invertedIndex.size() << ",";
        json << "\"shards\":" << NUM_SHARDS << ",";
        json << "\"avgDocLength\":" << fixed << setprecision(1) << avgDocLength << ",";
        json << "\"lruCacheSize\":" << queryCache.size();
        json << "}}";

        cout << "🔬 Quantum Analysis for '" << query << "': " << docCount << " relevant docs, "
             << grover.iterations << " iterations, " << (grover.probability * 100) << "% confidence" << endl;

        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  CONCEPT MAP: Cross-document topic clusters (Unique Feature)
    // ════════════════════════════════════════════════════════════
    string conceptMapJSON(const string &query)
    {
        auto tokens = tokenize(toLowerCase(query));
        unordered_map<string, vector<string>> conceptMap;

        // For each query token, find co-occurring terms across docs
        for (const auto &tok : tokens)
        {
            if (!invertedIndex.count(tok))
                continue;
            unordered_map<string, int> coTermFreq;
            for (const auto &posting : invertedIndex[tok])
            {
                for (const auto &coTermEntry : termFreq[posting.first])
                {
                    const string &coTerm = coTermEntry.first;
                    int coFreq = coTermEntry.second;
                    if (coTerm != tok && coTerm.size() > 3)
                        coTermFreq[coTerm] += coFreq;
                }
            }
            // Top 5 co-occurring terms
            vector<pair<string, int>> sorted(coTermFreq.begin(), coTermFreq.end());
            sort(sorted.begin(), sorted.end(), [](auto &a, auto &b)
                 { return a.second > b.second; });
            vector<string> top;
            for (int i = 0; i < min(5, (int)sorted.size()); i++)
                top.push_back(sorted[i].first);
            conceptMap[tok] = top;
        }

        ostringstream json;
        json << "{\"query\":\"" << escapeJsonString(query) << "\",\"concepts\":{";
        bool first = true;
        for (const auto &entry : conceptMap)
        {
            const string &term = entry.first;
            const vector<string> &related = entry.second;
            if (!first)
                json << ",";
            first = false;
            json << "\"" << escapeJsonString(term) << "\":[";
            for (size_t i = 0; i < related.size(); i++)
            {
                if (i)
                    json << ",";
                json << "\"" << escapeJsonString(related[i]) << "\"";
            }
            json << "]";
        }
        json << "},\"mst\":[";
        if (docGraph)
        {
            auto backbone = docGraph->minimumSpanningForest();
            for (size_t i = 0; i < backbone.size(); i++)
            {
                if (i)
                    json << ",";
                const auto &edge = backbone[i];
                json << "{\"from\":" << edge.from << ",\"to\":" << edge.to
                     << ",\"weight\":" << edge.weight << "}";
            }
        }
        json << "]}";
        return json.str();
    }

    string daaAnalyticsJSON(const string &query)
    {
        searchJSON(query);
        string normalized = toLowerCase(query);
        QueryMetrics metrics;
        auto found = queryMetrics.find(normalized);
        if (found != queryMetrics.end())
            metrics = found->second;

        vector<string> tokens = tokenize(query);
        string lookupTerm = tokens.empty() ? "" : tokens[0];
        auto intArray = [](const vector<int> &values)
        {
            ostringstream out;
            out << "[";
            for (size_t i = 0; i < values.size(); i++)
            {
                if (i)
                    out << ",";
                out << values[i];
            }
            out << "]";
            return out.str();
        };
        ostringstream json;
        json << "{\"query\":\"" << escapeJsonString(query) << "\",";
        json << "\"quickselectMicros\":" << fixed << setprecision(3) << metrics.quickselectMicros << ",";
        json << "\"fullSortMicros\":" << fixed << setprecision(3) << metrics.fullSortMicros << ",";
        json << "\"bm25TfidfInversions\":" << metrics.inversionCount << ",";
        json << "\"huffman\":{\"rawBytes\":" << rawCorpusBytes
             << ",\"compressedBytes\":" << compressedCorpusBytes
             << ",\"ratio\":" << (compressedCorpusBytes
                                         ? (double)rawCorpusBytes / compressedCorpusBytes
                                         : 1.0)
             << "},";
        json << "\"obst\":{\"keys\":" << termObst.size()
             << ",\"expectedSearchCost\":" << fixed << setprecision(4) << termObst.getExpectedCost()
             << ",\"lookupTerm\":\"" << escapeJsonString(lookupTerm)
             << "\",\"lookupFound\":" << (lookupTerm.empty() ? "false" : (termObst.contains(lookupTerm) ? "true" : "false"))
             << "},";
        json << "\"lcs\":[";
        for (size_t i = 0; i < metrics.topDocIds.size(); i++)
        {
            if (i)
                json << ",";
            int docId = metrics.topDocIds[i];
            json << "{\"docId\":" << docId << ",\"filename\":\""
                 << escapeJsonString(fileNames[docId]) << "\",\"similarity\":"
                 << (i < metrics.lcsScores.size() ? metrics.lcsScores[i] : 0.0) << "}";
        }
        json << "],\"mst\":[";
        if (docGraph)
        {
            auto backbone = docGraph->minimumSpanningForest();
            size_t limit = min((size_t)50, backbone.size());
            for (size_t i = 0; i < limit; i++)
            {
                if (i)
                    json << ",";
                json << "{\"from\":" << backbone[i].from << ",\"to\":" << backbone[i].to
                     << ",\"weight\":" << backbone[i].weight << "}";
            }
        }
        json << "],\"clusterSplit\":{\"minCut\":" << metrics.minCut
             << ",\"clusterA\":" << intArray(metrics.clusterA)
             << ",\"clusterB\":" << intArray(metrics.clusterB) << "},";
        json << "\"vertexCover\":" << intArray(metrics.vertexCover) << ",";
        json << "\"exactVertexCover\":" << intArray(metrics.exactVertexCover) << ",";
        json << "\"vertexCoverExactSize\":" << metrics.vertexCoverExactSize
             << ",\"vertexCoverApproxSize\":" << metrics.vertexCoverApproxSize
             << ",\"vertexCoverApproxRatio\":" << fixed << setprecision(4) << metrics.vertexCoverApproxRatio << ",";
        ensureMinHashIndex();
        bool suffixBuilt = suffixIndex && suffixIndex->isBuilt() && !suffixIndexDirty;
        json << "\"index\":{\"documents\":" << numDocs << ",\"shards\":" << NUM_SHARDS
             << ",\"buildMs\":" << fixed << setprecision(3) << (indexBuildMicros / 1000.0)
             << ",\"terms\":" << invertedIndex.size() << "},";
        json << "\"minhash\":{\"documents\":" << numDocs
             << ",\"candidatePairs\":" << (minHashIndex ? minHashIndex->candidatePairCount() : 0)
             << ",\"hashes\":64,\"bands\":16},";
        json << "\"suffix\":{\"built\":" << (suffixBuilt ? "true" : "false")
             << ",\"textLength\":" << (suffixBuilt ? suffixIndex->textLength() : 0)
             << ",\"buildMs\":" << fixed << setprecision(3) << (suffixBuildMicros / 1000.0) << "}}";
        return json.str();
    }

    // ════════════════════════════════════════════════════════════
    //  USER MANAGEMENT
    // ════════════════════════════════════════════════════════════
    bool loginUser(const string &email, const string &password)
    {
        for (auto &u : users)
        {
            if (u.email == email && u.password == password)
            {
                currentUserEmail = email;
                cout << "🔐 Login: " << email << endl;
                return true;
            }
        }
        return false;
    }

    bool registerUser(const string &fn, const string &ln, const string &email, const string &password)
    {
        for (const auto &u : users)
            if (u.email == email)
                return false;
        users.push_back({fn, ln, email, password, {}});
        saveUsers();
        return true;
    }

    void logoutUser() { currentUserEmail = ""; }
    bool isLoggedIn() const { return !currentUserEmail.empty(); }

    string getCurrentUserInfo()
    {
        if (currentUserEmail.empty())
            return "{\"loggedIn\":false}";
        for (const auto &u : users)
        {
            if (u.email != currentUserEmail)
                continue;
            ostringstream j;
            j << "{\"loggedIn\":true,\"firstName\":\"" << u.firstName
              << "\",\"lastName\":\"" << u.lastName
              << "\",\"email\":\"" << u.email << "\"}";
            return j.str();
        }
        return "{\"loggedIn\":false}";
    }

    string getSearchHistoryJSON()
    {
        if (currentUserEmail.empty())
            return "[]";
        for (const auto &u : users)
        {
            if (u.email != currentUserEmail)
                continue;
            ostringstream j;
            j << "[";
            for (size_t i = 0; i < u.searchHistory.size(); i++)
            {
                if (i)
                    j << ",";
                j << "{\"query\":\"" << escapeJsonString(u.searchHistory[i]) << "\"}";
            }
            j << "]";
            return j.str();
        }
        return "[]";
    }

    void clearSearchHistory()
    {
        for (auto &u : users)
            if (u.email == currentUserEmail)
            {
                u.searchHistory.clear();
                saveSearchHistory();
                return;
            }
    }

    string extractSentencesWithTerm(const string &filename, const string &searchTerm)
    {
        int docId = resolveDocumentId(filename);
        if (docId < 0)
            return "[]";
        string content = getDocumentContent(docId);

        string lTerm = toLowerCase(searchTerm);
        vector<pair<string, int>> found;
        stringstream ss(content);
        string sentence;
        while (getline(ss, sentence, '.'))
        {
            string lSent = toLowerCase(sentence);
            if (lSent.find(lTerm) != string::npos)
            {
                int cnt = 0;
                size_t p = 0;
                while ((p = lSent.find(lTerm, p)) != string::npos)
                {
                    cnt++;
                    p += lTerm.size();
                }
                found.push_back({sentence, cnt});
            }
        }
        sort(found.begin(), found.end(), [](auto &a, auto &b)
             { return a.second > b.second; });

        ostringstream j;
        j << "[";
        for (size_t i = 0; i < found.size(); i++)
        {
            if (i)
                j << ",";
            j << "{\"sentence\":\"" << escapeJsonString(found[i].first)
              << "\",\"occurrences\":" << found[i].second << "}";
        }
        j << "]";
        return j.str();
    }

    string escapeJson(const string &s) { return escapeJsonString(s); }
};

// ═══════════════════════════════════════════════════════════════
//  HTTP SERVER
// ═══════════════════════════════════════════════════════════════
class CppWebServer
{
    SOCKET_TYPE server_fd;
    QuantumMiniSearchEngine engine;

    string readFile(const string &path)
    {
        ifstream f(path, ios::binary);
        if (!f)
            return "";
        return string((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    }

    string contentType(const string &path)
    {
        if (path.find(".css") != string::npos)
            return "text/css";
        if (path.find(".js") != string::npos)
            return "application/javascript";
        if (path.find(".png") != string::npos)
            return "image/png";
        if (path.find(".jpg") != string::npos || path.find(".jpeg") != string::npos)
            return "image/jpeg";
        if (path.find(".html") != string::npos)
            return "text/html";
        if (path.find(".json") != string::npos)
            return "application/json";
        return "text/plain";
    }

    string buildResponse(int code, const string &status, const string &ct,
                         const string &body, bool cors = true)
    {
        ostringstream r;
        r << "HTTP/1.1 " << code << " " << status << "\r\n";
        r << "Content-Type: " << ct << "\r\n";
        if (cors)
            r << "Access-Control-Allow-Origin: *\r\n";
        r << "Content-Length: " << body.size() << "\r\n";
        r << "\r\n"
          << body;
        return r.str();
    }

    string extractJsonValue(const string &json, const string &key)
    {
        string search = "\"" + key + "\":\"";
        size_t s = json.find(search);
        if (s == string::npos)
            return "";
        s += search.size();
        size_t e = json.find("\"", s);
        return (e != string::npos) ? json.substr(s, e - s) : "";
    }

    string extractJsonStringValue(const string &json, const string &key)
    {
        string marker = "\"" + key + "\"";
        size_t pos = json.find(marker);
        if (pos == string::npos)
            return "";
        pos = json.find(':', pos + marker.size());
        if (pos == string::npos)
            return "";
        pos = json.find('"', pos + 1);
        if (pos == string::npos)
            return "";
        string value;
        for (size_t i = pos + 1; i < json.size(); i++)
        {
            char c = json[i];
            if (c == '"')
                return value;
            if (c != '\\')
            {
                value.push_back(c);
                continue;
            }
            if (++i >= json.size())
                return "";
            switch (json[i])
            {
            case '"':
            case '\\':
            case '/':
                value.push_back(json[i]);
                break;
            case 'b':
                value.push_back('\b');
                break;
            case 'f':
                value.push_back('\f');
                break;
            case 'n':
                value.push_back('\n');
                break;
            case 'r':
                value.push_back('\r');
                break;
            case 't':
                value.push_back('\t');
                break;
            case 'u':
            {
                if (i + 4 >= json.size())
                    return "";
                unsigned int codePoint = 0;
                for (int digit = 0; digit < 4; digit++)
                {
                    char hex = json[++i];
                    codePoint <<= 4;
                    if (hex >= '0' && hex <= '9')
                        codePoint |= hex - '0';
                    else if (hex >= 'a' && hex <= 'f')
                        codePoint |= hex - 'a' + 10;
                    else if (hex >= 'A' && hex <= 'F')
                        codePoint |= hex - 'A' + 10;
                    else
                        return "";
                }
                if (codePoint <= 0x7F)
                    value.push_back((char)codePoint);
                else if (codePoint <= 0x7FF)
                {
                    value.push_back((char)(0xC0 | (codePoint >> 6)));
                    value.push_back((char)(0x80 | (codePoint & 0x3F)));
                }
                else
                {
                    value.push_back((char)(0xE0 | (codePoint >> 12)));
                    value.push_back((char)(0x80 | ((codePoint >> 6) & 0x3F)));
                    value.push_back((char)(0x80 | (codePoint & 0x3F)));
                }
                break;
            }
            default:
                return "";
            }
        }
        return "";
    }

    string urlDecode(const string &s)
    {
        string result;
        for (size_t i = 0; i < s.size(); i++)
        {
            if (s[i] == '+')
                result += ' ';
            else if (s[i] == '%' && i + 2 < s.size())
            {
                int hex = stoi(s.substr(i + 1, 2), nullptr, 16);
                result += (char)hex;
                i += 2;
            }
            else
                result += s[i];
        }
        return result;
    }

    string queryParameter(const string &request, const string &key)
    {
        size_t lineEnd = request.find("\r\n");
        string firstLine = request.substr(0, lineEnd);
        size_t pathStart = firstLine.find(' ');
        size_t pathEnd = pathStart == string::npos ? string::npos : firstLine.find(' ', pathStart + 1);
        if (pathEnd == string::npos)
            return "";
        string target = firstLine.substr(pathStart + 1, pathEnd - pathStart - 1);
        size_t queryStart = target.find('?');
        if (queryStart == string::npos)
            return "";
        string query = target.substr(queryStart + 1);
        size_t start = 0;
        while (start <= query.size())
        {
            size_t end = query.find('&', start);
            if (end == string::npos)
                end = query.size();
            size_t equal = query.find('=', start);
            if (equal != string::npos && equal < end &&
                urlDecode(query.substr(start, equal - start)) == key)
                return urlDecode(query.substr(equal + 1, end - equal - 1));
            if (end == query.size())
                break;
            start = end + 1;
        }
        return "";
    }

    int queryIntParameter(const string &request, const string &key, int fallback,
                          int minimum, int maximum)
    {
        string value = queryParameter(request, key);
        if (value.empty())
            return fallback;
        try
        {
            int parsed = stoi(value);
            return max(minimum, min(maximum, parsed));
        }
        catch (...)
        {
            return fallback;
        }
    }

public:
    bool start(int port)
    {
#ifdef _WIN32
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
            return false;
#endif
        server_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (server_fd == INVALID_SOCKET)
            return false;

        int opt = 1;
#ifdef _WIN32
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt));
#else
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);
        if (bind(server_fd, (sockaddr *)&addr, sizeof(addr)) < 0)
            return false;
        if (listen(server_fd, 10) < 0)
            return false;
        cout << "\n🚀 QUANTUM SEARCH ENGINE RUNNING ON http://localhost:" << port << endl;
        cout << "⚛️  Algorithms: Inverted Index + Trie + B+ Tree + BM25 + TF-IDF + Cosine + LRU Cache" << endl;
        cout << "🔬 Quantum: Grover's Algorithm + Quantum Walk + Quantum Probability Ranking" << endl;
        cout << "🔐 Post-Quantum: CRYSTALS-inspired lattice hash + Zero-Knowledge Proofs\n"
             << endl;
        return true;
    }

    void run()
    {
        while (true)
        {
            sockaddr_in clientAddr{};
            socklen_t clientLen = sizeof(clientAddr);
            SOCKET_TYPE client_fd = accept(server_fd, (sockaddr *)&clientAddr, &clientLen);
            if (client_fd == INVALID_SOCKET)
                continue;

            const size_t maximumHeaderBytes = 16384;
            const size_t maximumBodyBytes = 8 * 1024 * 1024;
            string request;
            char buf[8192];
            int received = recv(client_fd, buf, sizeof(buf), 0);
            if (received <= 0)
            {
                CLOSE_SOCKET(client_fd);
                continue;
            }
            request.append(buf, received);
            size_t headerEnd = request.find("\r\n\r\n");
            while (headerEnd == string::npos && request.size() < maximumHeaderBytes)
            {
                received = recv(client_fd, buf, sizeof(buf), 0);
                if (received <= 0)
                    break;
                request.append(buf, received);
                headerEnd = request.find("\r\n\r\n");
            }
            if (headerEnd == string::npos || headerEnd > maximumHeaderBytes)
            {
                CLOSE_SOCKET(client_fd);
                continue;
            }
            size_t expectedBodyBytes = 0;
            string headers = request.substr(0, headerEnd);
            string lowerHeaders = headers;
            transform(lowerHeaders.begin(), lowerHeaders.end(), lowerHeaders.begin(),
                      [](unsigned char c) { return (char)tolower(c); });
            size_t lengthPosition = lowerHeaders.find("\r\ncontent-length:");
            if (lengthPosition != string::npos)
            {
                size_t colon = headers.find(':', lengthPosition);
                if (colon != string::npos)
                {
                    istringstream lengthStream(headers.substr(colon + 1));
                    lengthStream >> expectedBodyBytes;
                }
            }
            if (expectedBodyBytes > maximumBodyBytes)
            {
                string tooLarge = buildResponse(413, "Payload Too Large", "application/json",
                                                "{\"error\":\"Request body exceeds 8 MB\"}");
                send(client_fd, tooLarge.c_str(), (int)tooLarge.size(), 0);
                CLOSE_SOCKET(client_fd);
                continue;
            }
            size_t requiredBytes = headerEnd + 4 + expectedBodyBytes;
            while (request.size() < requiredBytes)
            {
                received = recv(client_fd, buf, sizeof(buf), 0);
                if (received <= 0)
                    break;
                request.append(buf, received);
            }
            if (request.size() < requiredBytes)
            {
                string incomplete = buildResponse(400, "Bad Request", "application/json",
                                                  "{\"error\":\"Incomplete request body\"}");
                send(client_fd, incomplete.c_str(), (int)incomplete.size(), 0);
                CLOSE_SOCKET(client_fd);
                continue;
            }
            string response;

            // OPTIONS preflight
            if (request.find("OPTIONS") == 0)
            {
                response = "HTTP/1.1 204 No Content\r\nAccess-Control-Allow-Origin: *\r\n"
                           "Access-Control-Allow-Methods: GET,POST,OPTIONS\r\n"
                           "Access-Control-Allow-Headers: Content-Type\r\n\r\n";
            }

            // POST /api/search
            else if (request.find("POST /api/search") != string::npos)
            {
                size_t js = request.find("{");
                if (js != string::npos)
                {
                    string body = request.substr(js);
                    string query = extractJsonValue(body, "query");
                    if (!query.empty())
                    {
                        cout << "🔍 Search: " << query << endl;
                        response = buildResponse(200, "OK", "application/json", engine.searchJSON(query));
                    }
                }
            }

            // POST /api/web-search  {query, limit}
            else if (request.find("POST /api/web-search") != string::npos)
            {
                size_t js = request.find("{");
                if (js != string::npos)
                {
                    string body = request.substr(js);
                    string query = extractJsonValue(body, "query");
                    int limit = 10;
                    size_t limitPos = body.find("\"limit\"");
                    if (limitPos != string::npos)
                    {
                        size_t colon = body.find(':', limitPos);
                        if (colon != string::npos)
                        {
                            size_t digit = colon + 1;
                            while (digit < body.size() && !isdigit((unsigned char)body[digit]) && body[digit] != '-')
                                digit++;
                            if (digit < body.size())
                                limit = max(1, min(20, atoi(body.c_str() + digit)));
                        }
                    }
                    if (!query.empty())
                        response = buildResponse(200, "OK", "application/json", engine.webSearchJSON(query, limit));
                }
            }

            // POST /api/upload
            else if (request.find("POST /api/upload") != string::npos)
            {
                string body = request.substr(headerEnd + 4, expectedBodyBytes);
                string originalName = extractJsonStringValue(body, "filename");
                string content = extractJsonStringValue(body, "content");
                string extension;
                size_t dot = originalName.find_last_of('.');
                if (dot != string::npos)
                    extension = originalName.substr(dot);
                transform(extension.begin(), extension.end(), extension.begin(),
                          [](unsigned char c) { return (char)tolower(c); });
                static atomic<unsigned long long> uploadCounter(0);
                unsigned long long stamp = (unsigned long long)duration_cast<milliseconds>(
                                               system_clock::now().time_since_epoch())
                                               .count();
                string generatedName = "upload_" + to_string(stamp) + "_" +
                                       to_string(uploadCounter++) + extension;
                string savedPath;
                if (content.size() > 1024 * 1024)
                    response = buildResponse(413, "Payload Too Large", "application/json",
                                             "{\"error\":\"Uploaded file exceeds 1 MB\"}");
                else if (engine.uploadDocument(generatedName, content, savedPath))
                {
                    int docId = engine.resolveDocumentId(savedPath);
                    ostringstream bodyJson;
                    bodyJson << "{\"success\":true,\"filename\":\"" << engine.escapeJson(savedPath)
                             << "\",\"docId\":" << docId << "}";
                    response = buildResponse(200, "OK", "application/json", bodyJson.str());
                }
                else
                    response = buildResponse(400, "Bad Request", "application/json",
                                             "{\"error\":\"Upload must be a non-empty .txt, .md, .html, or .htm file\"}");
            }

            // GET /api/suggestions?q=...
            else if (request.find("GET /api/suggestions") != string::npos)
            {
                size_t qp = request.find("q=");
                if (qp != string::npos)
                {
                    size_t qs = qp + 2, qe = request.find(" HTTP/", qs);
                    if (qe == string::npos)
                        qe = request.find(" ", qs);
                    string prefix = urlDecode(request.substr(qs, qe - qs));
                    response = buildResponse(200, "OK", "application/json", engine.suggestJSON(prefix));
                }
            }

            // GET /api/semantic-path?from=...&to=...
            else if (request.find("GET /api/semantic-path") != string::npos)
            {
                string from = queryParameter(request, "from");
                string to = queryParameter(request, "to");
                response = buildResponse(200, "OK", "application/json",
                                         engine.semanticPathJSON(from, to));
            }

            // GET /api/daa-analytics?q=...
            else if (request.find("GET /api/daa-analytics") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.daaAnalyticsJSON(queryParameter(request, "q")));
            }

            // GET /api/phrase-search?q=...  (quoted phrases or consecutive terms)
            else if (request.find("GET /api/phrase-search") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.phraseSearchJSON(queryParameter(request, "q")));
            }

            // GET /api/near-search?q=...&distance=5&limit=20
            else if (request.find("GET /api/near-search") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.nearSearchJSON(queryParameter(request, "q"),
                                                               queryIntParameter(request, "distance", 5, 1, 50),
                                                               queryIntParameter(request, "limit", 20, 1, 50)));
            }

            // GET /api/diverse-search?q=...&limit=10&concepts=1
            else if (request.find("GET /api/diverse-search") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.diverseSearchJSON(queryParameter(request, "q"),
                                                                   queryIntParameter(request, "limit", 10, 1, 50),
                                                                   queryParameter(request, "concepts") != "0"));
            }

            // GET /api/matching-analysis?q=...
            else if (request.find("GET /api/matching-analysis") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.matchingAnalysisJSON(queryParameter(request, "q")));
            }

            // GET /api/query-expansion?q=...&depth=2&limit=10
            else if (request.find("GET /api/query-expansion") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.queryExpansionJSON(queryParameter(request, "q"),
                                                                   queryIntParameter(request, "depth", 2, 1, 4),
                                                                   queryIntParameter(request, "limit", 10, 1, 50)));
            }

            // GET /api/near-duplicates?thresholdPercent=70&limit=20
            else if (request.find("GET /api/near-duplicates") != string::npos)
            {
                double threshold = queryIntParameter(request, "thresholdPercent", 70, 50, 95) / 100.0;
                response = buildResponse(200, "OK", "application/json",
                                         engine.nearDuplicateJSON(threshold,
                                                                  queryIntParameter(request, "limit", 20, 1, 50)));
            }

            // GET /api/related-docs?doc=...  or  ?q=...&limit=8
            else if (request.find("GET /api/related-docs") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.relatedDocsJSON(queryParameter(request, "doc"),
                                                                queryParameter(request, "q"),
                                                                queryIntParameter(request, "limit", 8, 1, 50)));
            }

            // GET /api/suffix-search?q=...&limit=20
            else if (request.find("GET /api/suffix-search") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json",
                                         engine.suffixSearchJSON(queryParameter(request, "q"),
                                                                 queryIntParameter(request, "limit", 20, 1, 50)));
            }

            // GET /api/quantum-analysis?q=...
            else if (request.find("GET /api/quantum-analysis") != string::npos)
            {
                size_t qp = request.find("q=");
                if (qp != string::npos)
                {
                    size_t qs = qp + 2, qe = request.find(" HTTP/", qs);
                    if (qe == string::npos)
                        qe = request.find(" ", qs);
                    string q = urlDecode(request.substr(qs, qe - qs));
                    response = buildResponse(200, "OK", "application/json", engine.quantumAnalysisJSON(q));
                }
            }

            // GET /api/concept-map?q=...
            else if (request.find("GET /api/concept-map") != string::npos)
            {
                size_t qp = request.find("q=");
                if (qp != string::npos)
                {
                    size_t qs = qp + 2, qe = request.find(" HTTP/", qs);
                    if (qe == string::npos)
                        qe = request.find(" ", qs);
                    string q = urlDecode(request.substr(qs, qe - qs));
                    response = buildResponse(200, "OK", "application/json", engine.conceptMapJSON(q));
                }
            }

            // POST /api/login
            else if (request.find("POST /api/login") != string::npos)
            {
                size_t js = request.find("{");
                if (js != string::npos)
                {
                    string body = request.substr(js);
                    string email = extractJsonValue(body, "email");
                    string password = extractJsonValue(body, "password");
                    bool ok = engine.loginUser(email, password);
                    string resp = ok ? "{\"success\":true,\"message\":\"Login successful\"}"
                                     : "{\"success\":false,\"message\":\"Invalid credentials\"}";
                    response = buildResponse(ok ? 200 : 401, ok ? "OK" : "Unauthorized",
                                             "application/json", resp);
                }
            }

            // POST /api/register
            else if (request.find("POST /api/register") != string::npos)
            {
                size_t js = request.find("{");
                if (js != string::npos)
                {
                    string body = request.substr(js);
                    string fn = extractJsonValue(body, "firstName");
                    string ln = extractJsonValue(body, "lastName");
                    string email = extractJsonValue(body, "email");
                    string pwd = extractJsonValue(body, "password");
                    bool ok = engine.registerUser(fn, ln, email, pwd);
                    string resp = ok ? "{\"success\":true}" : "{\"success\":false,\"message\":\"Email exists\"}";
                    response = buildResponse(ok ? 200 : 409, ok ? "OK" : "Conflict", "application/json", resp);
                }
            }

            // POST /api/logout
            else if (request.find("POST /api/logout") != string::npos)
            {
                engine.logoutUser();
                response = buildResponse(200, "OK", "application/json", "{\"success\":true}");
            }

            // GET /api/current-user
            else if (request.find("GET /api/current-user") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json", engine.getCurrentUserInfo());
            }

            // GET /api/search-history
            else if (request.find("GET /api/search-history") != string::npos)
            {
                response = buildResponse(200, "OK", "application/json", engine.getSearchHistoryJSON());
            }

            // POST /api/clear-history
            else if (request.find("POST /api/clear-history") != string::npos)
            {
                engine.clearSearchHistory();
                response = buildResponse(200, "OK", "application/json", "{\"success\":true}");
            }

            // POST /api/extract-sentences
            else if (request.find("POST /api/extract-sentences") != string::npos)
            {
                size_t js = request.find("{");
                if (js != string::npos)
                {
                    string body = request.substr(js);
                    string filename = extractJsonValue(body, "filename");
                    string term = extractJsonValue(body, "searchTerm");
                    response = buildResponse(200, "OK", "application/json",
                                             engine.extractSentencesWithTerm(filename, term));
                }
            }

            // POST /api/extract-snippets  {filename, searchTerm, maxChars}
            else if (request.find("POST /api/extract-snippets") != string::npos)
            {
                size_t js = request.find("{");
                if (js != string::npos)
                {
                    string body = request.substr(js);
                    string filename = extractJsonValue(body, "filename");
                    string term = extractJsonValue(body, "searchTerm");
                    int maxChars = 1200;
                    size_t maxCharsPos = body.find("\"maxChars\"");
                    if (maxCharsPos != string::npos)
                    {
                        size_t colon = body.find(':', maxCharsPos);
                        if (colon != string::npos)
                        {
                            size_t digit = colon + 1;
                            while (digit < body.size() && !isdigit((unsigned char)body[digit]) && body[digit] != '-')
                                digit++;
                            if (digit < body.size())
                                maxChars = max(200, min(5000, atoi(body.c_str() + digit)));
                        }
                    }
                    response = buildResponse(200, "OK", "application/json",
                                             engine.extractSnippetsJSON(filename, term, maxChars));
                }
            }

            // POST /api/refresh-index
            else if (request.find("POST /api/refresh-index") != string::npos)
            {
                engine.refreshIndex();
                response = buildResponse(200, "OK", "application/json",
                                         "{\"success\":true,\"message\":\"Index rebuilt\"}");
            }

            // Serve static files
            else if (request.find("GET /") == 0)
            {
                size_t end = request.find(" HTTP/");
                string path = (end != string::npos) ? request.substr(4, end - 4) : "/";
                if (path.empty() || path == "/")
                    path = "index.html";
                else
                    path = path.substr(1); // strip leading /
                if (path.find("..") != string::npos)
                    path = "index.html";

                string content = readFile(path);
                if (content.empty())
                {
                    response = buildResponse(404, "Not Found", "text/plain", "File not found: " + path);
                }
                else
                {
                    response = buildResponse(200, "OK", contentType(path), content, false);
                }
            }

            else
            {
                response = buildResponse(404, "Not Found", "text/plain", "Not Found");
            }

            if (!response.empty())
                send(client_fd, response.c_str(), response.size(), 0);
            CLOSE_SOCKET(client_fd);
        }
    }
};

int main(int argc, char **argv)
{
    const char *envPort = getenv("PORT");
    int port = argc > 1 ? atoi(argv[1]) : (envPort ? atoi(envPort) : 8000);
    CppWebServer server;
    if (server.start(port))
    {
        server.run();
    }
    else
    {
        cerr << "❌ Failed to start server on port " << port << endl;
        return 1;
    }
    return 0;
}
