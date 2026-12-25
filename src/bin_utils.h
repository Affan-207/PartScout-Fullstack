#pragma once

#include <fstream>
#include <string>

using namespace std;

inline void writeString(ofstream& out, const string& s) {
    size_t len = s.size();
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    out.write(s.data(), len);
}

inline string readString(ifstream& in) {
    size_t len = 0;
    in.read(reinterpret_cast<char*>(&len), sizeof(len));
    string s(len, '\0');
    in.read(&s[0], len);
    return s;
}

template <typename T>
inline void writeVal(ofstream& out, const T& val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(val));
}

template <typename T>
inline T readVal(ifstream& in) {
    T val{};
    in.read(reinterpret_cast<char*>(&val), sizeof(val));
    return val;
}
