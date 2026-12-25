#pragma once

#include "models.h"

#include <functional>
#include <list>
#include <queue>
#include <stack>
#include <string>
#include <utility>
#include <vector>

using namespace std;

// Phase 1 dynamic arrays are vectors.
using ProductList = vector<Product>;
using OfferList = vector<Offer>;

// Undo snapshots use a stack of Build records.
using BuildUndoStack = stack<Build>;

class CircularQueue {
public:
    explicit CircularQueue(size_t maxSize = 300)
        : buffer(maxSize), front(0), rear(0), count(0) {}

    bool enqueue(const Job& job) {
        if (buffer.empty() || count >= buffer.size()) {
            return false;
        }
        buffer[rear] = job;
        rear = (rear + 1) % buffer.size();
        ++count;
        return true;
    }

    bool dequeue(Job& job) {
        if (count == 0) {
            return false;
        }
        job = buffer[front];
        buffer[front] = Job{};
        front = (front + 1) % buffer.size();
        --count;
        return true;
    }

    bool resize(size_t maxSize) {
        if (maxSize == 0 || maxSize < count) {
            return false;
        }
        if (maxSize == buffer.size()) {
            return true;
        }

        vector<Job> resizedBuffer(maxSize);
        for (size_t i = 0; i < count; ++i) {
            resizedBuffer[i] = buffer[(front + i) % buffer.size()];
        }
        buffer.swap(resizedBuffer);
        front = 0;
        rear = count % buffer.size();
        return true;
    }

    size_t size() const {
        return count;
    }

    size_t capacity() const {
        return buffer.size();
    }

    bool empty() const {
        return count == 0;
    }

    vector<Job> pendingJobs() const {
        vector<Job> pending;
        pending.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            pending.push_back(buffer[(front + i) % buffer.size()]);
        }
        return pending;
    }

private:
    vector<Job> buffer;
    size_t front;
    size_t rear;
    size_t count;
};

// Recursive merge sort for Offer records, ordered by pricePKR.
inline void mergeOffers(OfferList& offers, size_t left, size_t middle, size_t right) {
    size_t leftSize = middle - left;
    size_t rightSize = right - middle;

    vector<Offer> leftPart(offers.begin() + left, offers.begin() + middle);
    vector<Offer> rightPart(offers.begin() + middle, offers.begin() + right);

    size_t i = 0;
    size_t j = 0;
    size_t k = left;

    while (i < leftSize && j < rightSize) {
        if (leftPart[i].pricePKR <= rightPart[j].pricePKR) {
            offers[k++] = leftPart[i++];
        } else {
            offers[k++] = rightPart[j++];
        }
    }

    while (i < leftSize) {
        offers[k++] = leftPart[i++];
    }
    while (j < rightSize) {
        offers[k++] = rightPart[j++];
    }
}

inline void mergeSortOffers(OfferList& offers, size_t left, size_t right) {
    if (right - left < 2) {
        return;
    }

    size_t middle = left + (right - left) / 2;
    mergeSortOffers(offers, left, middle);
    mergeSortOffers(offers, middle, right);
    mergeOffers(offers, left, middle, right);
}

inline void mergeSortOffers(OfferList& offers) {
    mergeSortOffers(offers, 0, offers.size());
}

// Priority queue comparator for a min-heap of offers.
struct CheaperOfferFirst {
    bool operator()(const Offer& first, const Offer& second) const {
        return first.pricePKR > second.pricePKR;
    }
};

using CheapestOfferHeap = priority_queue<Offer, vector<Offer>, CheaperOfferFirst>;

// Per-product chronological price history.
using PriceHistory = list<PriceEvent>;

// Category tree for browse and count operations.
struct CategoryNode {
    string name;
    vector<CategoryNode*> children;
    int productCount;

    CategoryNode(const string& categoryName = "")
        : name(categoryName), productCount(0) {}

    ~CategoryNode() {
        for (CategoryNode* child : children) {
            delete child;
        }
    }

    void preorder(function<void(const CategoryNode&)> visit) const;
    void postorder(function<void(const CategoryNode&)> visit) const;
};

inline void CategoryNode::preorder(function<void(const CategoryNode&)> visit) const {
    visit(*this);
    for (CategoryNode* child : children) {
        child->preorder(visit);
    }
}

inline void CategoryNode::postorder(function<void(const CategoryNode&)> visit) const {
    for (CategoryNode* child : children) {
        child->postorder(visit);
    }
    visit(*this);
}

// BST ordered by Product.name.
struct BSTNode {
    Product product;
    BSTNode* left;
    BSTNode* right;

    BSTNode(const Product& value)
        : product(value), left(nullptr), right(nullptr) {}
};

class ProductBST {
public:
    ProductBST() : root(nullptr) {}

    ~ProductBST() {
        destroy(root);
    }

    void clear() {
        destroy(root);
        root = nullptr;
    }

    void insert(const Product& product) {
        root = insert(root, product);
    }

    BSTNode* find(const string& name) const {
        return find(root, name);
    }

    void inorder(function<void(const Product&)> visit) const {
        inorder(root, visit);
    }

private:
    BSTNode* root;

    static void destroy(BSTNode* node) {
        if (node == nullptr) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    static BSTNode* insert(BSTNode* node, const Product& product) {
        if (node == nullptr) {
            return new BSTNode(product);
        }
        if (product.name < node->product.name) {
            node->left = insert(node->left, product);
        } else if (product.name > node->product.name) {
            node->right = insert(node->right, product);
        }
        return node;
    }

    static BSTNode* find(BSTNode* node, const string& name) {
        if (node == nullptr) {
            return nullptr;
        }
        if (name == node->product.name) {
            return node;
        }
        if (name < node->product.name) {
            return find(node->left, name);
        }
        return find(node->right, name);
    }

    static void inorder(BSTNode* node, function<void(const Product&)> visit) {
        if (node == nullptr) {
            return;
        }
        inorder(node->left, visit);
        visit(node->product);
        inorder(node->right, visit);
    }
};

// AVL tree ordered by Offer.pricePKR for price-range queries.
struct AVLNode {
    Offer offer;
    AVLNode* left;
    AVLNode* right;
    int height;

    AVLNode(const Offer& value)
        : offer(value), left(nullptr), right(nullptr), height(1) {}
};

class OfferAVL {
public:
    OfferAVL() : root(nullptr) {}

    ~OfferAVL() {
        destroy(root);
    }

    void clear() {
        destroy(root);
        root = nullptr;
    }

    void insert(const Offer& offer) {
        root = insert(root, offer);
    }

    void range(int minimum, int maximum, vector<Offer>& results) const {
        range(root, minimum, maximum, results);
    }

private:
    AVLNode* root;

    static int height(AVLNode* node) {
        return node == nullptr ? 0 : node->height;
    }

    static int balance(AVLNode* node) {
        return node == nullptr ? 0 : height(node->left) - height(node->right);
    }

    static void destroy(AVLNode* node) {
        if (node == nullptr) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    static AVLNode* rotateRight(AVLNode* node) {
        AVLNode* pivot = node->left;
        AVLNode* moving = pivot->right;
        pivot->right = node;
        node->left = moving;
        node->height = 1 + (height(node->left) > height(node->right)
                                ? height(node->left)
                                : height(node->right));
        pivot->height = 1 + (height(pivot->left) > height(pivot->right)
                                ? height(pivot->left)
                                : height(pivot->right));
        return pivot;
    }

    static AVLNode* rotateLeft(AVLNode* node) {
        AVLNode* pivot = node->right;
        AVLNode* moving = pivot->left;
        pivot->left = node;
        node->right = moving;
        node->height = 1 + (height(node->left) > height(node->right)
                                ? height(node->left)
                                : height(node->right));
        pivot->height = 1 + (height(pivot->left) > height(pivot->right)
                                ? height(pivot->left)
                                : height(pivot->right));
        return pivot;
    }

    static AVLNode* insert(AVLNode* node, const Offer& offer) {
        if (node == nullptr) {
            return new AVLNode(offer);
        }

        if (offer.pricePKR < node->offer.pricePKR) {
            node->left = insert(node->left, offer);
        } else {
            node->right = insert(node->right, offer);
        }

        node->height = 1 + (height(node->left) > height(node->right)
                                ? height(node->left)
                                : height(node->right));
        int balanceFactor = balance(node);

        if (balanceFactor > 1 && offer.pricePKR < node->left->offer.pricePKR) {
            return rotateRight(node);
        }
        if (balanceFactor < -1 && offer.pricePKR >= node->right->offer.pricePKR) {
            return rotateLeft(node);
        }
        if (balanceFactor > 1 && offer.pricePKR >= node->left->offer.pricePKR) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        if (balanceFactor < -1 && offer.pricePKR < node->right->offer.pricePKR) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }
        return node;
    }

    static void range(AVLNode* node, int minimum, int maximum,
                      vector<Offer>& results) {
        if (node == nullptr) {
            return;
        }
        if (node->offer.pricePKR > minimum) {
            range(node->left, minimum, maximum, results);
        }
        if (node->offer.pricePKR >= minimum &&
            node->offer.pricePKR <= maximum) {
            results.push_back(node->offer);
        }
        if (node->offer.pricePKR < maximum) {
            range(node->right, minimum, maximum, results);
        }
    }
};

// Own chaining hash table. It replaces unordered_map/map.
template <typename T>
class HashTable {
public:
    explicit HashTable(size_t bucketCount = 101)
        : buckets(bucketCount) {}

    size_t size() const {
        return bucketCount;
    }

    void put(const string& key, const T& value) {
        list<pair<string, T>>& bucket = buckets[indexFor(key)];
        for (pair<string, T>& entry : bucket) {
            if (entry.first == key) {
                entry.second = value;
                return;
            }
        }
        bucket.push_back(make_pair(key, value));
    }

    bool contains(const string& key) const {
        const list<pair<string, T>>& bucket = buckets[indexFor(key)];
        for (const pair<string, T>& entry : bucket) {
            if (entry.first == key) {
                return true;
            }
        }
        return false;
    }

    bool get(const string& key, T& value) const {
        const list<pair<string, T>>& bucket = buckets[indexFor(key)];
        for (const pair<string, T>& entry : bucket) {
            if (entry.first == key) {
                value = entry.second;
                return true;
            }
        }
        return false;
    }

    bool remove(const string& key) {
        list<pair<string, T>>& bucket = buckets[indexFor(key)];
        for (typename list<pair<string, T>>::iterator entry = bucket.begin();
             entry != bucket.end(); ++entry) {
            if (entry->first == key) {
                bucket.erase(entry);
                return true;
            }
        }
        return false;
    }

    void clear() {
        for (list<pair<string, T>>& bucket : buckets) {
            bucket.clear();
        }
    }

private:
    vector<list<pair<string, T>>> buckets;
    size_t bucketCount = buckets.size();

    size_t indexFor(const string& key) const {
        size_t hash = 0;
        for (char ch : key) {
            hash = (hash * 31 + static_cast<unsigned char>(ch));
        }
        return hash % buckets.size();
    }
};

// Unweighted adjacency list for BFS alternatives.
using PartAdjacencyList = vector<vector<string>>;

inline vector<string> bfsAlternatives(
    const PartAdjacencyList& graph,
    const vector<string>& nodeIDs,
    const string& start,
    size_t maximumResults = 3) {
    vector<string> result;
    vector<bool> visited(nodeIDs.size(), false);
    size_t startIndex = nodeIDs.size();

    for (size_t i = 0; i < nodeIDs.size(); ++i) {
        if (nodeIDs[i] == start) {
            startIndex = i;
            break;
        }
    }
    if (startIndex == nodeIDs.size()) {
        return result;
    }

    queue<size_t> pending;
    visited[startIndex] = true;
    pending.push(startIndex);

    while (!pending.empty() && result.size() < maximumResults) {
        size_t current = pending.front();
        pending.pop();

        for (const string& neighborID : graph[current]) {
            size_t neighborIndex = nodeIDs.size();
            for (size_t i = 0; i < nodeIDs.size(); ++i) {
                if (nodeIDs[i] == neighborID) {
                    neighborIndex = i;
                    break;
                }
            }
            if (neighborIndex == nodeIDs.size() || visited[neighborIndex]) {
                continue;
            }
            visited[neighborIndex] = true;
            pending.push(neighborIndex);
            if (neighborID != start) {
                result.push_back(neighborID);
                if (result.size() == maximumResults) {
                    break;
                }
            }
        }
    }
    return result;
}

// Generic recursive DFS backtracking primitive for category candidates.
template <typename T, typename Complete, typename Reject>
bool dfsBacktrack(const vector<vector<T>>& candidates,
                  size_t categoryIndex,
                  vector<T>& selection,
                  Complete isComplete,
                  Reject shouldReject) {
    if (categoryIndex == candidates.size()) {
        return isComplete(selection);
    }

    for (const T& candidate : candidates[categoryIndex]) {
        selection.push_back(candidate);
        if (!shouldReject(selection)) {
            if (dfsBacktrack(candidates, categoryIndex + 1,
                             selection, isComplete, shouldReject)) {
                return true;
            }
        }
        selection.pop_back();
    }
    return false;
}

// Bloom filter for weak-password warnings.
class BloomFilter {
public:
    explicit BloomFilter(size_t bitCount = 1024)
        : bits(bitCount, false) {}

    void add(const string& value) {
        for (size_t i = 0; i < 3; ++i) {
            bits[hash(value, i)] = true;
        }
    }

    bool contains(const string& value) const {
        for (size_t i = 0; i < 3; ++i) {
            if (!bits[hash(value, i)]) {
                return false;
            }
        }
        return true;
    }

private:
    vector<bool> bits;

    size_t hash(const string& value, size_t seed) const {
        size_t hashValue = seed == 0 ? 5381 : (seed == 1 ? 33 : 97);
        for (char ch : value) {
            hashValue = (hashValue * 33 + static_cast<unsigned char>(ch));
        }
        return bits.empty() ? 0 : hashValue % bits.size();
    }
};