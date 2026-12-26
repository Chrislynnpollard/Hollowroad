#pragma once
#ifndef IDLEATOM_SD_SHIM
#define IDLEATOM_SD_SHIM 1
#include <cerrno>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>

#ifndef FILE_READ
#define FILE_READ "rb"
#endif
#ifndef FILE_WRITE
#define FILE_WRITE "wb"
#endif

class File {
public:
    explicit File(FILE* stream = nullptr) : stream_(stream) {}
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    File(File&& other) noexcept : stream_(std::exchange(other.stream_, nullptr)) {}
    File& operator=(File&& other) noexcept { if(this!=&other){close();stream_=std::exchange(other.stream_,nullptr);}return *this; }
    size_t size() { if(!stream_)return 0;long here=std::ftell(stream_);std::fseek(stream_,0,SEEK_END);long end=std::ftell(stream_);std::fseek(stream_,here,SEEK_SET);return end<0?0:size_t(end); }
    bool seek(uint32_t offset) { return stream_ && std::fseek(stream_,offset,SEEK_SET)==0; }
    ~File() { close(); }
    explicit operator bool() const { return stream_ != nullptr; }
    size_t read(uint8_t* data, size_t size) { return std::fread(data, 1, size, stream_); }
    size_t write(const uint8_t* data, size_t size) { return std::fwrite(data, 1, size, stream_); }
    void flush() { if (std::fflush(stream_) != 0) errno = EIO; }
    int getWriteError() const { return 0; }
    void close() { if (stream_) { std::fclose(stream_); stream_ = nullptr; } }
private:
    FILE* stream_;
};

struct TestSD {
    std::string root = "/tmp/cardputer-sd-layout-test";
    bool exists(const char* path) { return std::filesystem::exists(root + path); }
    bool mkdir(const char* path) { return std::filesystem::create_directories(root + path); }
    File open(const char* path, const char* mode) {
        std::filesystem::create_directories(root + std::filesystem::path(path).parent_path().string());
        return File(std::fopen((root + path).c_str(), mode));
    }
} SD;
#endif
