#include "models.h"

#include <vector>

using namespace std;

bool getProductById(const string& productId, Product& product);

vector<string> checkCompatibility(const Build& build) {
    vector<string> errors;

    Product cpu;
    Product motherboard;
    Product ram;
    Product gpu;
    Product psu;
    Product pcCase;

    if (!getProductById(build.cpuID, cpu)) {
        errors.push_back("CPU product not found: " + build.cpuID);
    }
    if (!getProductById(build.moboID, motherboard)) {
        errors.push_back("Motherboard product not found: " + build.moboID);
    }
    if (!getProductById(build.ramID, ram)) {
        errors.push_back("RAM product not found: " + build.ramID);
    }
    if (!getProductById(build.gpuID, gpu)) {
        errors.push_back("GPU product not found: " + build.gpuID);
    }
    if (!getProductById(build.psuID, psu)) {
        errors.push_back("PSU product not found: " + build.psuID);
    }
    if (!getProductById(build.caseID, pcCase)) {
        errors.push_back("Case product not found: " + build.caseID);
    }

    if (!cpu.id.empty() && !motherboard.id.empty() &&
        cpu.socket != motherboard.socket) {
        errors.push_back("CPU socket does not match motherboard socket");
    }

    if (!ram.id.empty() && !motherboard.id.empty() &&
        ram.ramGen != motherboard.ramGen) {
        errors.push_back("RAM generation does not match motherboard RAM generation");
    }

    if (!motherboard.id.empty() && !pcCase.id.empty() &&
        motherboard.formFactor == "ATX" &&
        pcCase.formFactor == "mATX") {
        errors.push_back("ATX motherboard does not fit in an mATX case");
    }

    if (!gpu.id.empty() && !pcCase.id.empty() &&
        gpu.lengthMM > pcCase.lengthMM) {
        errors.push_back("GPU is longer than the case's maximum GPU clearance");
    }

    if (!psu.id.empty() && !cpu.id.empty() && !gpu.id.empty() &&
        psu.wattage < cpu.wattage + gpu.wattage + 100) {
        errors.push_back("PSU wattage is insufficient for the CPU and GPU");
    }

    return errors;
}
