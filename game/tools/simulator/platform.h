#pragma once

#ifndef CARDPUTER_HOLLOWROAD
#define CARDPUTER_HOLLOWROAD 1
#endif

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

#ifndef FILE_READ
#define FILE_READ "rb"
#endif
#ifndef FILE_WRITE
#define FILE_WRITE "wb"
#endif
#ifndef IDLEATOM_SD_SHIM
#define IDLEATOM_SD_SHIM 1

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
    void flush() { if (stream_ && std::fflush(stream_) != 0) errno = EIO; }
    int getWriteError() const { return 0; }
    void close() { if (stream_) { std::fclose(stream_); stream_ = nullptr; } }
private:
    FILE* stream_;
};

struct TestSD {
    std::string root = "/tmp/cardputer-sd-layout-test";
    bool failRead = false;
    bool failWrite = false;
    bool exists(const char* path) { return std::filesystem::exists(root + path); }
    bool remove(const char* path) { return std::filesystem::remove(root + path); }
    bool mkdir(const char* path) { return std::filesystem::create_directories(root + path); }
    File open(const char* path, const char* mode) {
        if ((failRead && mode[0] == 'r') || (failWrite && mode[0] == 'w')) return File();
        std::filesystem::create_directories(root + std::filesystem::path(path).parent_path().string());
        return File(std::fopen((root + path).c_str(), mode));
    }
} SD;
#endif

namespace sim {

struct TextCommand {
    int x;
    int y;
    uint16_t color;
    std::string text;
};

struct Runtime {
    uint32_t now = 0;
    float speed = 1.0f;
    bool running = true;
    bool paused = false;
    char heldMove = 0;
    float accelX = 0;
    float accelY = 0;
    std::filesystem::path output;
    std::filesystem::path nvs;
    std::mt19937 rng{1};
#ifdef CARDPUTER_HOLLOWROAD
    std::vector<TextCommand> lastText;
#endif
};

inline Runtime runtime;

inline uint16_t swapColor(uint16_t color) {
    return static_cast<uint16_t>((color << 8) | (color >> 8));
}

inline std::string jsonEscape(const std::string &value) {
    std::string escaped;
    for (unsigned char character : value) {
        if (character == '"' || character == '\\') {
            escaped += '\\';
            escaped += static_cast<char>(character);
        } else if (character == '\n') escaped += "\\n";
        else if (character == '\r') escaped += "\\r";
        else if (character == '\t') escaped += "\\t";
        else if (character >= 32) escaped += static_cast<char>(character);
    }
    return escaped;
}

inline void atomicWrite(const std::filesystem::path &path, const char *data, size_t size) {
    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        output.write(data, static_cast<std::streamsize>(size));
    }
    std::error_code error;
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(path, error);
        std::filesystem::rename(temporary, path);
    }
}

inline void publishFrame(const std::vector<uint16_t> &pixels, int width, int height,
                         const std::vector<TextCommand> &text) {
#ifdef CARDPUTER_HOLLOWROAD
    runtime.lastText = text;
#endif
    if (runtime.output.empty()) return;
    atomicWrite(runtime.output / "screen.rgb565", reinterpret_cast<const char *>(pixels.data()),
                pixels.size() * sizeof(uint16_t));
    std::string json = "[";
    for (size_t index = 0; index < text.size(); index++) {
        if (index) json += ",";
        json += "{\"x\":" + std::to_string(text[index].x)
            + ",\"y\":" + std::to_string(text[index].y)
            + ",\"color\":" + std::to_string(text[index].color)
            + ",\"text\":\"" + jsonEscape(text[index].text) + "\"}";
    }
    json += "]";
    atomicWrite(runtime.output / "screen-text.json", json.data(), json.size());
    std::string dimensions = std::to_string(width) + " " + std::to_string(height);
    atomicWrite(runtime.output / "screen-size.txt", dimensions.data(), dimensions.size());
}

}

class Button {
public:
    bool isPressed() const { return pressed_; }
    bool wasPressed() { bool value = pressedEvent_; pressedEvent_ = false; return value; }
    bool wasReleased() { bool value = releasedEvent_; releasedEvent_ = false; return value; }
    void setPressed(bool pressed) {
        if (pressed == pressed_) return;
        pressed_ = pressed;
        if (pressed) pressedEvent_ = true;
        else releasedEvent_ = true;
    }
    void tap() { pressedEvent_ = true; }

private:
    bool pressed_ = false;
    bool pressedEvent_ = false;
    bool releasedEvent_ = false;
};

class M5Display {
public:
    void setRotation(int) {}
    void setBrightness(uint8_t) {}
    void fillScreen(uint16_t) {}
    void setTextColor(uint16_t) {}
    void setCursor(int, int) {}
    void print(const char *) {}
};

class Canvas {
public:
    explicit Canvas(M5Display *) {}
    bool createSprite(int width, int height) {
        width_ = width;
        height_ = height;
        pixels_.assign(static_cast<size_t>(width) * height, 0);
        return true;
    }
    void setColorDepth(int) {}
    void setTextSize(int size) { textSize_ = size; }
    void setTextWrap(bool) {}
    size_t bufferLength() const { return pixels_.size() * sizeof(uint16_t); }
    void *getBuffer() { return pixels_.data(); }
    void setCursor(int x, int y) { cursorX_ = x; cursorY_ = y; }
    void setTextColor(uint16_t color) { textColor_ = color; }
    void print(const char *text) {
        if (text) text_.push_back({cursorX_, cursorY_, textColor_, text});
    }
    void printf(const char *format, ...) {
        char buffer[256];
        va_list arguments;
        va_start(arguments, format);
        vsnprintf(buffer, sizeof(buffer), format, arguments);
        va_end(arguments);
        print(buffer);
    }
    void fillScreen(uint16_t color) {
        std::fill(pixels_.begin(), pixels_.end(), sim::swapColor(color));
    }
    void fillRect(int x, int y, int width, int height, uint16_t color) {
        for (int row = std::max(0, y); row < std::min(height_, y + height); row++)
            for (int column = std::max(0, x); column < std::min(width_, x + width); column++)
                pixel(column, row, color);
    }
    void drawRect(int x, int y, int width, int height, uint16_t color) {
        drawFastHLine(x, y, width, color);
        drawFastHLine(x, y + height - 1, width, color);
        drawLine(x, y, x, y + height - 1, color);
        drawLine(x + width - 1, y, x + width - 1, y + height - 1, color);
    }
    void drawFastHLine(int x, int y, int width, uint16_t color) {
        for (int column = std::max(0, x); column < std::min(width_, x + width); column++) pixel(column, y, color);
    }
    void drawPixel(int x, int y, uint16_t color) { pixel(x, y, color); }
    void drawLine(int x0, int y0, int x1, int y1, uint16_t color) {
        int dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
        int dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
        int error = dx + dy;
        while (true) {
            pixel(x0, y0, color);
            if (x0 == x1 && y0 == y1) break;
            int twice = 2 * error;
            if (twice >= dy) { error += dy; x0 += sx; }
            if (twice <= dx) { error += dx; y0 += sy; }
        }
    }
    void fillCircle(int centerX, int centerY, int radius, uint16_t color) {
        for (int y = -radius; y <= radius; y++)
            for (int x = -radius; x <= radius; x++)
                if (x * x + y * y <= radius * radius) pixel(centerX + x, centerY + y, color);
    }
    void pushSprite(int, int) {
        sim::publishFrame(pixels_, width_, height_, text_);
        text_.clear();
    }

private:
    void pixel(int x, int y, uint16_t color) {
        if (x >= 0 && y >= 0 && x < width_ && y < height_)
            pixels_[static_cast<size_t>(y) * width_ + x] = sim::swapColor(color);
    }
    int width_ = 0;
    int height_ = 0;
    int cursorX_ = 0;
    int cursorY_ = 0;
    int textSize_ = 1;
    uint16_t textColor_ = 0xffff;
    std::vector<uint16_t> pixels_;
    std::vector<sim::TextCommand> text_;
};

using M5Canvas = Canvas;

struct ImuData {
    struct { float x = 0; float y = 0; } accel;
};

class SimImu {
public:
    bool update() { return true; }
    ImuData getImuData() const { return {{sim::runtime.accelX, sim::runtime.accelY}}; }
};

namespace m5 {
enum class board_t { board_Cardputer };
struct M5Config { board_t fallback_board = board_t::board_Cardputer; };
}

class Device {
public:
    M5Display Display;
    Button BtnA;
    Button BtnB;
    SimImu Imu;
    m5::M5Config config() const { return {}; }
    void begin(const m5::M5Config &) {}
    void update() {}
};

struct Preferences {
    bool begin(const char *name, bool) {
        namespace_ = name ? name : "default";
        load();
        return true;
    }
    bool clear() {
        for (auto iterator = values_.begin(); iterator != values_.end();) {
            if (iterator->first.rfind(namespace_ + ":", 0) == 0) iterator = values_.erase(iterator);
            else ++iterator;
        }
        persist();
        return true;
    }
    bool isKey(const char *key) const { return values_.count(fullKey(key)) != 0; }
    bool remove(const char *key) {
        bool removed=values_.erase(fullKey(key)) != 0;
        if (removed) persist();
        return removed;
    }
    size_t getBytesLength(const char *key) const {
        auto found = values_.find(fullKey(key));
        return found == values_.end() ? 0 : found->second.size();
    }
    size_t getBytes(const char *key, void *destination, size_t length) const {
        auto found = values_.find(fullKey(key));
        if (found == values_.end()) return 0;
        size_t copied = std::min(length, found->second.size());
        std::memcpy(destination, found->second.data(), copied);
        return copied;
    }
    size_t putBytes(const char *key, const void *source, size_t length) {
        // ESP32 NVS Preferences rejects one value above 1984 bytes.
        if (length > 1984) return 0;
        return putLegacyBytes(key, source, length);
    }
    size_t putLegacyBytes(const char *key, const void *source, size_t length) {
        const auto *begin = static_cast<const uint8_t *>(source);
        values_[fullKey(key)] = std::vector<uint8_t>(begin, begin + length);
        persist();
        return length;
    }
    uint8_t getUChar(const char *key, uint8_t fallback) const { return getValue(key, fallback); }
    uint16_t getUShort(const char *key, uint16_t fallback) const { return getValue(key, fallback); }
    uint32_t getUInt(const char *key, uint32_t fallback) const { return getValue(key, fallback); }
    size_t putUChar(const char *key, uint8_t value) { return putValue(key, value); }
    size_t putUShort(const char *key, uint16_t value) { return putValue(key, value); }
    size_t putUInt(const char *key, uint32_t value) { return putValue(key, value); }

private:
    std::string fullKey(const char *key) const { return namespace_ + ":" + (key ? key : ""); }
    template<typename Value> Value getValue(const char *key, Value fallback) const {
        Value value{};
        return getBytes(key, &value, sizeof(value)) == sizeof(value) ? value : fallback;
    }
    template<typename Value> size_t putValue(const char *key, Value value) {
        return putBytes(key, &value, sizeof(value));
    }
    void load() {
        if (loaded_ || sim::runtime.nvs.empty()) return;
        loaded_ = true;
        std::ifstream input(sim::runtime.nvs, std::ios::binary);
        uint32_t count = 0;
        if (!input.read(reinterpret_cast<char *>(&count), sizeof(count)) || count > 1000) return;
        for (uint32_t index = 0; index < count; index++) {
            uint16_t keySize = 0;
            uint32_t valueSize = 0;
            if (!input.read(reinterpret_cast<char *>(&keySize), sizeof(keySize))
                || !input.read(reinterpret_cast<char *>(&valueSize), sizeof(valueSize))
                || keySize > 512 || valueSize > 1'984) return;
            std::string key(keySize, '\0');
            std::vector<uint8_t> value(valueSize);
            if (!input.read(key.data(), keySize)
                || !input.read(reinterpret_cast<char *>(value.data()), valueSize)) return;
            values_[key] = std::move(value);
        }
    }
    void persist() const {
        if (sim::runtime.nvs.empty()) return;
        std::filesystem::create_directories(sim::runtime.nvs.parent_path());
        auto temporary = sim::runtime.nvs;
        temporary += ".tmp";
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        uint32_t count = static_cast<uint32_t>(values_.size());
        output.write(reinterpret_cast<const char *>(&count), sizeof(count));
        for (const auto &entry : values_) {
            uint16_t keySize = static_cast<uint16_t>(entry.first.size());
            uint32_t valueSize = static_cast<uint32_t>(entry.second.size());
            output.write(reinterpret_cast<const char *>(&keySize), sizeof(keySize));
            output.write(reinterpret_cast<const char *>(&valueSize), sizeof(valueSize));
            output.write(entry.first.data(), keySize);
            output.write(reinterpret_cast<const char *>(entry.second.data()), valueSize);
        }
        output.close();
        std::error_code error;
        std::filesystem::rename(temporary, sim::runtime.nvs, error);
        if (error) {
            std::filesystem::remove(sim::runtime.nvs, error);
            std::filesystem::rename(temporary, sim::runtime.nvs);
        }
    }
    std::string namespace_ = "default";
    bool loaded_ = false;
    std::map<std::string, std::vector<uint8_t>> values_;
};

class SerialPort {
public:
    explicit operator bool() const { return true; }
    void begin(unsigned long) {}
    int availableForWrite() const { return 256; }
    void inject(char value) { input_.push_back(value); }
    int available() const { return static_cast<int>(input_.size()); }
    int read() {
        if (input_.empty()) return -1;
        char value = input_.front();
        input_.erase(input_.begin());
        return static_cast<unsigned char>(value);
    }
    size_t write(const uint8_t *data, size_t size) {
        if (!sim::runtime.output.empty()) {
            std::ofstream output(sim::runtime.output / "telemetry.jsonl", std::ios::binary | std::ios::app);
            output.write(reinterpret_cast<const char *>(data), static_cast<std::streamsize>(size));
        }
        return size;
    }
    int printf(const char *, ...) { return 0; }

private:
    std::vector<char> input_;
};

inline Device M5;
inline SerialPort Serial;

inline uint32_t millis() { return sim::runtime.now; }
inline void delay(uint32_t milliseconds) { sim::runtime.now += milliseconds; }
inline void randomSeed(unsigned long seed) { sim::runtime.rng.seed(seed); }
inline uint32_t esp_random() { return sim::runtime.rng(); }
inline long random(long maximum) {
    if (maximum <= 0) return 0;
    return std::uniform_int_distribution<long>(0, maximum - 1)(sim::runtime.rng);
}
inline long random(long minimum, long maximum) {
    if (maximum <= minimum) return minimum;
    return std::uniform_int_distribution<long>(minimum, maximum - 1)(sim::runtime.rng);
}
template<typename Value, typename Minimum, typename Maximum>
inline Value constrain(Value value, Minimum minimum, Maximum maximum) {
    return std::max<Value>(static_cast<Value>(minimum), std::min<Value>(static_cast<Value>(maximum), value));
}

inline void usb_serial_jtag_ll_txfifo_flush() {}
constexpr uint32_t USB_SERIAL_JTAG_INTR_SERIAL_IN_EMPTY = 1;
inline void usb_serial_jtag_ll_ena_intr_mask(uint32_t) {}
