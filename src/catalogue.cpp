#include "bin_utils.h"
#include "ds.h"

#include <algorithm>
#include <filesystem>

using namespace std;

static const string PRODUCTS_FILE = "data/products.bin";
static const string OFFERS_FILE = "data/offers.bin";
static const string PRICES_FILE = "data/prices.bin";

static vector<Product> allProducts;
static vector<Offer> allOffers;
static vector<PriceEvent> allHistory;

static HashTable<int> productIndexTable(101);
static ProductBST productNameIndex;
static OfferAVL offerPriceIndex;
static CategoryNode* categoryRoot = nullptr;
static vector<vector<PriceEvent>> priceHistoryByProduct;

static void clearCategoryIndex() {
    delete categoryRoot;
    categoryRoot = nullptr;
}

static void rebuildCategoryIndex() {
    clearCategoryIndex();
    categoryRoot = new CategoryNode("PartScout Catalogue");

    for (const Product& product : allProducts) {
        CategoryNode* categoryNode = nullptr;
        for (CategoryNode* child : categoryRoot->children) {
            if (child->name == product.category) {
                categoryNode = child;
                break;
            }
        }
        if (categoryNode == nullptr) {
            categoryNode = new CategoryNode(product.category);
            categoryRoot->children.push_back(categoryNode);
        }
        categoryNode->productCount++;

    }
    categoryRoot->productCount = static_cast<int>(allProducts.size());
}

static void rebuildCatalogIndexes() {
    productIndexTable.clear();
    productNameIndex.clear();
    offerPriceIndex.clear();

    for (size_t i = 0; i < allProducts.size(); ++i) {
        productIndexTable.put(allProducts[i].id, static_cast<int>(i));
        productNameIndex.insert(allProducts[i]);
    }

    for (const Offer& offer : allOffers) {
        offerPriceIndex.insert(offer);
    }

    rebuildCategoryIndex();

    priceHistoryByProduct.clear();
    priceHistoryByProduct.resize(allProducts.size());
    for (const PriceEvent& event : allHistory) {
        int productIndex = -1;
        if (productIndexTable.get(event.productID, productIndex) &&
            productIndex >= 0 &&
            productIndex < static_cast<int>(priceHistoryByProduct.size())) {
            priceHistoryByProduct[static_cast<size_t>(productIndex)].push_back(event);
        }
    }
}

bool saveProducts() {
    filesystem::create_directories("data");
    ofstream out(PRODUCTS_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, allProducts.size());
    for (const Product& product : allProducts) {
        writeString(out, product.id);
        writeString(out, product.category);
        writeString(out, product.brand);
        writeString(out, product.name);
        writeString(out, product.socket);
        writeString(out, product.ramGen);
        writeString(out, product.formFactor);
        writeVal(out, product.wattage);
        writeVal(out, product.lengthMM);
        writeVal(out, product.tier);
        writeVal(out, product.basePrice);
    }
    return out.good();
}

bool saveOffers() {
    filesystem::create_directories("data");
    ofstream out(OFFERS_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, allOffers.size());
    for (const Offer& offer : allOffers) {
        writeString(out, offer.productID);
        writeString(out, offer.retailer);
        writeString(out, offer.url);
        writeVal(out, offer.pricePKR);
        writeVal(out, offer.inStock);
        writeString(out, offer.lastChecked);
    }
    return out.good();
}

bool savePriceHistory() {
    filesystem::create_directories("data");
    ofstream out(PRICES_FILE, ios::binary | ios::trunc);
    if (!out) {
        return false;
    }

    writeVal(out, allHistory.size());
    for (const PriceEvent& event : allHistory) {
        writeString(out, event.productID);
        writeVal(out, event.pricePKR);
        writeString(out, event.date);
    }
    return out.good();
}

bool loadProducts() {
    ifstream in(PRODUCTS_FILE, ios::binary);
    if (!in) {
        allProducts.clear();
        rebuildCatalogIndexes();
        return true;
    }

    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in) {
        allProducts.clear();
        rebuildCatalogIndexes();
        return false;
    }

    allProducts.clear();
    for (size_t i = 0; i < count; ++i) {
        Product product;
        product.id = readString(in);
        product.category = readString(in);
        product.brand = readString(in);
        product.name = readString(in);
        product.socket = readString(in);
        product.ramGen = readString(in);
        product.formFactor = readString(in);
        product.wattage = readVal<int>(in);
        product.lengthMM = readVal<int>(in);
        product.tier = readVal<int>(in);
        product.basePrice = readVal<int>(in);
        if (!in) {
            allProducts.clear();
            rebuildCatalogIndexes();
            return false;
        }
        allProducts.push_back(product);
    }
    rebuildCatalogIndexes();
    return in.good();
}

bool loadOffers() {
    ifstream in(OFFERS_FILE, ios::binary);
    if (!in) {
        allOffers.clear();
        rebuildCatalogIndexes();
        return true;
    }

    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in) {
        allOffers.clear();
        rebuildCatalogIndexes();
        return false;
    }

    allOffers.clear();
    for (size_t i = 0; i < count; ++i) {
        Offer offer;
        offer.productID = readString(in);
        offer.retailer = readString(in);
        offer.url = readString(in);
        offer.pricePKR = readVal<int>(in);
        offer.inStock = readVal<bool>(in);
        offer.lastChecked = readString(in);
        if (!in) {
            allOffers.clear();
            rebuildCatalogIndexes();
            return false;
        }
        allOffers.push_back(offer);
    }
    rebuildCatalogIndexes();
    return in.good();
}

bool loadPriceHistory() {
    ifstream in(PRICES_FILE, ios::binary);
    if (!in) {
        allHistory.clear();
        rebuildCatalogIndexes();
        return true;
    }

    size_t count = 0;
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in) {
        allHistory.clear();
        rebuildCatalogIndexes();
        return false;
    }

    allHistory.clear();
    for (size_t i = 0; i < count; ++i) {
        PriceEvent event;
        event.productID = readString(in);
        event.pricePKR = readVal<int>(in);
        event.date = readString(in);
        if (!in) {
            allHistory.clear();
            rebuildCatalogIndexes();
            return false;
        }
        allHistory.push_back(event);
    }
    rebuildCatalogIndexes();
    return in.good();
}

bool loadCatalogue() {
    bool productsLoaded = loadProducts();
    bool offersLoaded = loadOffers();
    bool historyLoaded = loadPriceHistory();
    return productsLoaded && offersLoaded && historyLoaded;
}

const vector<Product>& getAllProducts() {
    return allProducts;
}

const vector<Offer>& getAllOffers() {
    return allOffers;
}

bool getProductById(const string& productId, Product& product) {
    int productIndex = -1;
    if (!productIndexTable.get(productId, productIndex) ||
        productIndex < 0 ||
        productIndex >= static_cast<int>(allProducts.size())) {
        return false;
    }
    product = allProducts[static_cast<size_t>(productIndex)];
    return true;
}

vector<Product> searchProductsByName(const string& query) {
    vector<Product> results;
    string prefix = query;

    for (const Product& product : allProducts) {
        if (prefix.empty() ||
            (product.name.size() >= prefix.size() &&
             product.name.compare(0, prefix.size(), prefix) == 0) ||
            product.name.find(prefix) != string::npos) {
            results.push_back(product);
        }
    }
    return results;
}

vector<Product> browseProductsByCategory(const string& category) {
    vector<Product> results;
    for (const Product& product : allProducts) {
        if (category.empty() || product.category == category) {
            results.push_back(product);
        }
    }
    return results;
}

vector<Offer> filterOffersByPrice(int minimum, int maximum) {
    vector<Offer> results;
    offerPriceIndex.range(minimum, maximum, results);
    return results;
}

vector<Offer> compareOffers(const string& productId) {
    vector<Offer> offers;
    for (const Offer& offer : allOffers) {
        if (offer.productID == productId) {
            offers.push_back(offer);
        }
    }
    mergeSortOffers(offers);
    return offers;
}

vector<Offer> cheapestOffers(const string& productId, size_t count) {
    if (count == 0) {
        return {};
    }

    vector<Offer> matches;
    for (const Offer& offer : allOffers) {
        if (offer.productID == productId && offer.inStock) {
            matches.push_back(offer);
        }
    }

    CheapestOfferHeap heap;
    for (const Offer& offer : matches) {
        heap.push(offer);
    }

    vector<Offer> cheapest;
    while (!heap.empty() && cheapest.size() < count) {
        cheapest.push_back(heap.top());
        heap.pop();
    }
    return cheapest;
}

vector<PriceEvent> getPriceHistory(const string& productId) {
    int productIndex = -1;
    if (!productIndexTable.get(productId, productIndex) ||
        productIndex < 0 ||
        productIndex >= static_cast<int>(priceHistoryByProduct.size())) {
        return {};
    }
    return priceHistoryByProduct[static_cast<size_t>(productIndex)];
}

bool appendProduct(const Product& product) {
    allProducts.push_back(product);
    rebuildCatalogIndexes();
    if (!saveProducts()) {
        allProducts.pop_back();
        rebuildCatalogIndexes();
        return false;
    }
    return true;
}

bool appendOffer(const Offer& offer) {
    allOffers.push_back(offer);
    rebuildCatalogIndexes();
    if (!saveOffers()) {
        allOffers.pop_back();
        rebuildCatalogIndexes();
        return false;
    }
    return true;
}

bool appendPriceEvent(const PriceEvent& event) {
    allHistory.push_back(event);
    rebuildCatalogIndexes();
    if (!savePriceHistory()) {
        allHistory.pop_back();
        rebuildCatalogIndexes();
        return false;
    }
    return true;
}

void browseCategoryTreePreorder(
    function<void(const CategoryNode&)> visit) {
    if (categoryRoot != nullptr) {
        categoryRoot->preorder(visit);
    }
}

void browseCategoryTreePostorder(
    function<void(const CategoryNode&)> visit) {
    if (categoryRoot != nullptr) {
        categoryRoot->postorder(visit);
    }
}
