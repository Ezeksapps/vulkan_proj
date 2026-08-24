#include "fsiocpp.hpp"
#include <fstream>


std::vector<uint8_t> readAsset(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return {};

    size_t size = file.tellg();
    std::vector<uint8_t> buf(size);
    file.seekg(0);
    file.read(reinterpret_cast<char*>(buf.data()), size);

    return buf;
}
/* add read config if ever needed */
