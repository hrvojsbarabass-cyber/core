#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
struct ClientClass;
class NetvarManager {
public:
    virtual void Initialize(ClientClass* classes);
    virtual int GetOffset(const char* table, const char* prop);
    virtual void Dump(const char* path);
private:
    int LookupOffset(const char* table, const char* prop, std::vector<std::string>& visited);
    std::unordered_map<std::string, int> cache_;
    std::unordered_map<std::string, std::vector<std::string>> bases_;
};
NetvarManager* GetNetvarManager();
