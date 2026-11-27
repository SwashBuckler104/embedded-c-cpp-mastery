// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 08_hardware_io / _3_hal_and_mock_uart
// Java: InputStream / OutputStream abstract the byte source.
// Firmware equivalent: a HAL (Hardware Abstraction Layer) interface, with one
// implementation for the real chip and one MOCK implementation for unit tests
// on your PC. This is how professional teams test firmware without boards.

#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string_view>

#include "emb/check.hpp"

// ---- The HAL interface -------------------------------------------------------
class ISerial {
public:
    virtual ~ISerial() = default;
    virtual std::size_t write(std::span<const uint8_t> data) = 0;
    virtual std::size_t read(std::span<uint8_t> out) = 0;
};

// ---- Mock used on the host --------------------------------------------------
class MockSerial final : public ISerial {
public:
    std::size_t write(std::span<const uint8_t> data) override {
        std::size_t n = 0;
        for (uint8_t b : data) {
            if (tx_len_ == tx_.size()) { break; }
            tx_[tx_len_++] = b;
            ++n;
        }
        return n;
    }
    std::size_t read(std::span<uint8_t> out) override {
        std::size_t n = 0;
        while (n < out.size() && rx_pos_ < rx_len_) {
            out[n++] = rx_[rx_pos_++];
        }
        return n;
    }

    // Test helpers
    void inject_rx(std::string_view s) {
        for (char c : s) {
            if (rx_len_ < rx_.size()) { rx_[rx_len_++] = static_cast<uint8_t>(c); }
        }
    }
    std::string_view transmitted() const {
        return {reinterpret_cast<const char*>(tx_.data()), tx_len_};
    }

private:
    std::array<uint8_t, 128> tx_{};
    std::array<uint8_t, 128> rx_{};
    std::size_t tx_len_ = 0, rx_len_ = 0, rx_pos_ = 0;
};

// ---- Application code: only knows ISerial ----------------------------------
// A tiny command shell: "PING\n" -> "PONG\n", "LED 1\n" -> turns LED on.
class CommandShell {
public:
    explicit CommandShell(ISerial& io) : io_(io) {}

    void poll() {
        std::array<uint8_t, 16> chunk{};
        const std::size_t n = io_.read(chunk);
        for (std::size_t i = 0; i < n; ++i) {
            feed(static_cast<char>(chunk[i]));
        }
    }

    bool led() const { return led_; }

private:
    void feed(char c) {
        if (c == '\n') {
            handle({line_.data(), len_});
            len_ = 0;
        } else if (len_ < line_.size()) {
            line_[len_++] = c;
        }
    }

    void handle(std::string_view cmd) {
        // TODO: PING -> reply "PONG\n"; "LED 1"/"LED 0" -> set led_ and reply "OK\n"; else "ERR\n"
    }

    void reply(std::string_view s) {
        io_.write({reinterpret_cast<const uint8_t*>(s.data()), s.size()});
    }

    ISerial& io_;
    std::array<char, 32> line_{};
    std::size_t len_ = 0;
    bool led_ = false;
};

int main() {
    MockSerial serial;
    CommandShell shell(serial);

    serial.inject_rx("PING\nLED 1\nFORMAT\n");
    shell.poll();
    shell.poll();   // input arrives in 16-byte chunks

    std::printf("TX log:\n%.*s", static_cast<int>(serial.transmitted().size()), serial.transmitted().data());
    EMB_CHECK(serial.transmitted() == "PONG\nOK\nERR\n");
    EMB_CHECK(shell.led());

    return emb::report("08_hardware_io/_3_hal_and_mock_uart");
}
