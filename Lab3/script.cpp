#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <openssl/sha.h>
#include <sys/stat.h>

using namespace std;
namespace fs = std::filesystem;

string get_hash(const string& path) {
    ifstream f(path, ios::binary);
    if (!f) return "";
    
    SHA_CTX ctx;
    SHA1_Init(&ctx);
    char buf[8192];
    
    while (f.read(buf, sizeof(buf)) || f.gcount() > 0) {
        SHA1_Update(&ctx, buf, f.gcount());
    }
    
    unsigned char hash[20];
    SHA1_Final(hash, &ctx);
    
    string res;
    char hex[3];
    for (int i = 0; i < 20; ++i) {
        snprintf(hex, 3, "%02x", hash[i]);
        res += hex;
    }
    return res;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <dir>\n";
        return 1;
    }

    unordered_map<string, vector<string>> files;
    
    try {
        for (const auto& entry : fs::recursive_directory_iterator(argv[1])) {
            if (entry.is_regular_file()) {
                string h = get_hash(entry.path().string());
                if (!h.empty()) files[h].push_back(entry.path().string());
            }
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
    }

    for (auto& pair : files) {
        if (pair.second.size() > 1) {
            string main_file = pair.second[0];
            struct stat st_main;
            if (stat(main_file.c_str(), &st_main) != 0) continue;

            for (size_t i = 1; i < pair.second.size(); ++i) {
                string dup = pair.second[i];
                struct stat st_dup;
                
                if (stat(dup.c_str(), &st_dup) == 0 && st_main.st_ino == st_dup.st_ino) {
                    continue;
                }

                try {
                    fs::remove(dup);
                    fs::create_hard_link(main_file, dup);
                    cout << "Linked: " << dup << " -> " << main_file << "\n";
                } catch (const exception& e) {
                    cerr << "Fail: " << dup << "\n";
                }
            }
        }
    }
    return 0;
}