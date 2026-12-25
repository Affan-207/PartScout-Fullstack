#include "models.h"

#include <algorithm>
#include <cctype>
#include <queue>
#include <vector>

using namespace std;

const vector<Product>& getAllProducts();
bool getProductById(const string& productId, Product& product);
vector<string> checkCompatibility(const Build& build);

static const string CATEGORIES[] = {
    "CPU",
    "Motherboard",
    "RAM",
    "GPU",
    "PSU",
    "Case"
};

static bool containsPart(const vector<string>& ownedPartIds,
                         const string& productId) {
    for (const string& ownedPartId : ownedPartIds) {
        if (ownedPartId == productId) {
            return true;
        }
    }
    return false;
}

static int partCost(const Product& product,
                    const vector<string>& ownedPartIds) {
    return containsPart(ownedPartIds, product.id) ? 0 : product.basePrice;
}

static int useCaseScore(const Product& product, const string& useCase) {
    int score = product.tier * 100;
    string lowerUseCase = useCase;
    transform(lowerUseCase.begin(), lowerUseCase.end(),
              lowerUseCase.begin(), ::tolower);

    if (lowerUseCase == "gaming" && product.category == "GPU") {
        score += 300;
    } else if (lowerUseCase == "workstation" &&
               (product.category == "CPU" || product.category == "RAM")) {
        score += 300;
    } else if (lowerUseCase == "budget") {
        score += 200 - product.basePrice / 1000;
    }
    return score;
}

static int buildScore(const Build& build, const string& useCase) {
    const vector<string> ids = {
        build.cpuID,
        build.moboID,
        build.ramID,
        build.gpuID,
        build.psuID,
        build.caseID
    };

    int score = 0;
    for (const string& id : ids) {
        Product product;
        if (getProductById(id, product)) {
            score += useCaseScore(product, useCase);
        }
    }
    return score;
}

static void dfsGenerate(size_t categoryIndex,
                        int budget,
                        int spent,
                        const string& useCase,
                        const vector<string>& ownedPartIds,
                        Build& currentBuild,
                        Build& bestBuild,
                        int& bestScore,
                        bool& foundBuild) {
    if (categoryIndex == 6) {
        if (!checkCompatibility(currentBuild).empty()) {
            return;
        }

        int score = buildScore(currentBuild, useCase);
        if (!foundBuild || score > bestScore) {
            bestBuild = currentBuild;
            bestScore = score;
            foundBuild = true;
        }
        return;
    }

    for (const Product& product : getAllProducts()) {
        if (product.category != CATEGORIES[categoryIndex]) {
            continue;
        }

        int cost = partCost(product, ownedPartIds);
        if (spent + cost > budget) {
            continue;
        }

        switch (categoryIndex) {
            case 0: currentBuild.cpuID = product.id; break;
            case 1: currentBuild.moboID = product.id; break;
            case 2: currentBuild.ramID = product.id; break;
            case 3: currentBuild.gpuID = product.id; break;
            case 4: currentBuild.psuID = product.id; break;
            case 5: currentBuild.caseID = product.id; break;
        }

        dfsGenerate(categoryIndex + 1,
                    budget,
                    spent + cost,
                    useCase,
                    ownedPartIds,
                    currentBuild,
                    bestBuild,
                    bestScore,
                    foundBuild);
    }
}

bool generateBuild(int budget,
                   const string& useCase,
                   const vector<string>& ownedPartIds,
                   Build& resultBuild) {
    if (budget < 0) {
        return false;
    }

    Build currentBuild;
    Build bestBuild;
    int bestScore = 0;
    bool foundBuild = false;

    dfsGenerate(0,
                budget,
                0,
                useCase,
                ownedPartIds,
                currentBuild,
                bestBuild,
                bestScore,
                foundBuild);

    if (!foundBuild) {
        return false;
    }

    resultBuild = bestBuild;
    return true;
}

vector<Product> findNearestAlternatives(const string& productId,
                                        size_t maximumResults = 3) {
    vector<Product> alternatives;
    if (maximumResults == 0) {
        return alternatives;
    }

    Product start;
    if (!getProductById(productId, start)) {
        return alternatives;
    }

    const vector<Product>& allProducts = getAllProducts();
    vector<bool> visited(allProducts.size(), false);
    queue<size_t> pending;
    size_t startIndex = allProducts.size();

    for (size_t i = 0; i < allProducts.size(); ++i) {
        if (allProducts[i].id == productId) {
            startIndex = i;
            break;
        }
    }
    if (startIndex == allProducts.size()) {
        return alternatives;
    }

    visited[startIndex] = true;
    pending.push(startIndex);

    while (!pending.empty() && alternatives.size() < maximumResults) {
        pending.pop();
        for (size_t i = 0; i < allProducts.size(); ++i) {
            if (visited[i]) {
                continue;
            }

            const Product& candidate = allProducts[i];
            if (candidate.category != start.category) {
                continue;
            }

            int tierDifference =
                candidate.tier > start.tier
                    ? candidate.tier - start.tier
                    : start.tier - candidate.tier;
            if (tierDifference > 1) {
                continue;
            }

            visited[i] = true;
            pending.push(i);
            alternatives.push_back(candidate);
            if (alternatives.size() == maximumResults) {
                break;
            }
        }
    }

    return alternatives;
}
