/*
 * ps5-native-app-boilerplate - PS5 Guard home-screen launcher app.
 * Copyright (C) 2026 BlackBearReloaded
 * Copyright (C) 2026 m7md301 (PS5 Guard changes)
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * One tap on the home-screen tile:
 *   1. finds an already running Guard HTTP API on 127.0.0.1:8080..8089;
 *   2. otherwise streams the bundled payload (/app0/assets/ps5-guard.elf)
 *      to the console payload loader on TCP 127.0.0.1:9021 and waits until
 *      the API answers (the payload runs outside the app sandbox);
 *   3. reads the API key from /data/ps5guard/guard.ini when the sandbox allows
 *      known-file reads, and opens the PS5 web browser on the Guard dashboard
 *      with a one-click ?key= login;
 *   4. otherwise draws this status screen (URL + instructions).
 */

#include "demo_renderer.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

extern "C" int sceSystemServiceLaunchWebBrowser(const char *uri, void *param);
extern "C" int sceUserServiceInitialize(void *params);

namespace
{
using ps5::demo::Canvas;
using ps5::demo::Color;

constexpr Color rgb(unsigned r, unsigned g, unsigned b) noexcept
{
    return static_cast<Color>(0xFF000000U | ((b & 0xFFU) << 16) | ((g & 0xFFU) << 8) | (r & 0xFFU));
}

constexpr Color kGold = rgb(242, 194, 48);
constexpr Color kCyan = rgb(132, 214, 238);
constexpr Color kDim = rgb(140, 158, 174);
constexpr Color kGreen = rgb(72, 224, 168);
constexpr Color kWhite = rgb(232, 240, 248);
constexpr Color kWindow = rgb(240, 196, 92);
constexpr Color kBuilding1 = rgb(13, 25, 39);
constexpr Color kBuilding2 = rgb(8, 17, 28);
constexpr Color kPanelFill = rgb(12, 22, 36);
constexpr Color kLine = rgb(38, 58, 80);
constexpr Color kSkyGlow = rgb(31, 64, 82);
constexpr Color kSignal = rgb(158, 200, 214);

constexpr int kLoaderPort = 9021;
constexpr int kFirstPort = 8080;
constexpr int kPortCount = 10;
constexpr const char *kPayloadPath = "/app0/assets/ps5-guard.elf";
constexpr const char *kIniPath = "/data/ps5guard/guard.ini";

std::array<char, 64> g_line1{};
std::array<char, 64> g_line2{};
std::array<char, 96> g_line3{};
std::array<char, 96> g_line4{};
bool g_ok = false;

template <std::size_t N> void copy_text(std::array<char, N> &dst, const char *text) noexcept
{
    std::size_t i = 0;
    for (; text != nullptr && text[i] != '\0' && i + 1 < N; ++i)
        dst[i] = text[i];
    dst[i] = '\0';
}

bool write_all(int fd, const char *data, std::size_t len) noexcept
{
    std::size_t offset = 0;
    while (offset < len)
    {
        const auto written = send(fd, data + offset, len - offset, 0);
        if (written <= 0)
            return false;
        offset += static_cast<std::size_t>(written);
    }
    return true;
}

bool make_loopback(int fd, int port) noexcept
{
    sockaddr_in address{};
    address.sin_len = sizeof(address);
    address.sin_family = AF_INET;
    /* Network-order port and 127.0.0.1 (bytes 7F 00 00 01). */
    address.sin_port = static_cast<std::uint16_t>(((port >> 8) & 0xFF) | ((port & 0xFF) << 8));
    address.sin_addr.s_addr = 0x0100007FU;
    return connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0;
}

/* Returns 0 ok, 1 payload missing, 2 socket error, 3 loader unreachable, 4 send error. */
int send_payload(const char *path, int port) noexcept
{
    const int file = open(path, O_RDONLY);
    if (file < 0)
        return 1;
    const int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        close(file);
        return 2;
    }
    if (!make_loopback(sock, port))
    {
        close(sock);
        close(file);
        return 3;
    }
    std::array<char, 32 * 1024> buffer{};
    int result = 0;
    for (;;)
    {
        const auto count = read(file, buffer.data(), buffer.size());
        if (count < 0)
        {
            result = 4;
            break;
        }
        if (count == 0)
            break;
        if (!write_all(sock, buffer.data(), static_cast<std::size_t>(count)))
        {
            result = 4;
            break;
        }
    }
    close(sock);
    close(file);
    return result;
}

/* True when 127.0.0.1:port answers like a PS5 Guard v0.3+ API. */
bool probe_port(int port) noexcept
{
    const int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
        return false;
    if (!make_loopback(sock, port))
    {
        close(sock);
        return false;
    }
    static constexpr char request[] =
        "GET /api/auth HTTP/1.0\r\nHost: 127.0.0.1\r\nConnection: close\r\n\r\n";
    bool found = false;
    if (write_all(sock, request, sizeof(request) - 1))
    {
        std::array<char, 1024> response{};
        std::size_t length = 0;
        while (length + 1 < response.size())
        {
            fd_set read_set;
            FD_ZERO(&read_set);
            FD_SET(sock, &read_set);
            timeval timeout{};
            timeout.tv_sec = 0;
            timeout.tv_usec = 250000;
            if (select(sock + 1, &read_set, nullptr, nullptr, &timeout) <= 0)
                break;
            const auto count =
                recv(sock, response.data() + length, response.size() - 1 - length, 0);
            if (count <= 0)
                break;
            length += static_cast<std::size_t>(count);
            response[length] = '\0';
            if (std::strstr(response.data(), "\"auth_required\"") != nullptr)
            {
                found = true;
                break;
            }
        }
    }
    close(sock);
    return found;
}

int find_guard() noexcept
{
    for (int port = kFirstPort; port < kFirstPort + kPortCount; ++port)
    {
        if (probe_port(port))
            return port;
    }
    return -1;
}

bool read_api_key(char *out, std::size_t out_size) noexcept
{
    if (out == nullptr || out_size == 0)
        return false;
    out[0] = '\0';
    const int file = open(kIniPath, O_RDONLY);
    if (file < 0)
        return false;
    std::array<char, 2048> buffer{};
    const auto count = read(file, buffer.data(), buffer.size() - 1);
    close(file);
    if (count <= 0)
        return false;
    buffer[static_cast<std::size_t>(count)] = '\0';

    const char *line = buffer.data();
    while (*line != '\0')
    {
        if (std::strncmp(line, "api_key=", 8) == 0)
        {
            const char *value = line + 8;
            std::size_t i = 0;
            while (value[i] != '\0' && value[i] != '\r' && value[i] != '\n' && value[i] != ' ' &&
                   value[i] != '\t' && i + 1 < out_size)
            {
                out[i] = value[i];
                ++i;
            }
            out[i] = '\0';
            return i >= 16;
        }
        const char *newline = std::strchr(line, '\n');
        if (newline == nullptr)
            break;
        line = newline + 1;
    }
    return false;
}

void draw_scene(Canvas &canvas) noexcept
{
    canvas.clear(Color::background);

    // Gotham skyline backdrop.
    static constexpr unsigned heights[] = {300, 170, 420, 250, 360, 200, 310, 165,
                                           390, 225, 340, 190, 300, 360, 235, 170};
    static constexpr unsigned widths[] = {150, 108, 192, 122, 158, 138, 172, 130,
                                          150, 120, 182, 132, 160, 140, 150, 120};
    unsigned x = 0;
    for (std::size_t i = 0; i < 16; ++i)
    {
        const unsigned width = widths[i];
        const unsigned height = heights[i];
        canvas.rectangle(x, 1080 - height, width - 10, height,
                         (i % 3 == 0) ? kBuilding1 : kBuilding2);
        for (unsigned wy = 1080 - height + 26; wy + 16 < 1040; wy += 44)
        {
            for (unsigned wx = x + 18; wx + 12 < x + width - 20; wx += 36)
            {
                if (((wx * 3 + wy + i * 11) % 7) < 3)
                    canvas.rectangle(wx, wy, 8, 12, kWindow);
            }
        }
        x += width;
    }

    // Signal glow in the clouds.
    canvas.circle(1490, 232, 170, kSkyGlow);
    canvas.circle(1490, 232, 126, kPanelFill);
    canvas.circle(1490, 232, 110, kSignal);
    canvas.triangle(1410, 205, 30, 40, kPanelFill);
    canvas.triangle(1540, 205, 30, 40, kPanelFill);
    canvas.triangle(1468, 230, 42, 18, kSignal);
    canvas.triangle(1512, 230, 42, 18, kSignal);

    canvas.text(120, 82, "GOTHAM CYBER PATROL", 4, kCyan);
    canvas.text(110, 126, "PS5 GUARD", 16, kGold);
    canvas.rectangle(114, 268, 560, 5, kGold);

    canvas.rectangle(110, 330, 1700, 540, kPanelFill);
    canvas.rectangle(110, 330, 8, 540, kGold);
    canvas.rectangle(142, 374, 1638, 2, kLine);

    canvas.text(164, 408, g_line1.data(), 8, g_ok ? kGreen : kGold);
    canvas.text(164, 508, g_line2.data(), 6, kWhite);
    canvas.rectangle(164, 602, 1580, 2, kLine);
    canvas.text(164, 640, g_line3.data(), 4, kCyan);
    canvas.text(164, 700, g_line4.data(), 4, kDim);
    canvas.text(164, 792, "THE GUARD PAYLOAD RUNS OUTSIDE THE APP SANDBOX.", 3, kDim);

    canvas.text(120, 950, "PRESS THE PS BUTTON TO RETURN - OPEN PS5 GUARD AGAIN TO RELAUNCH", 3,
                kDim);
}

} // namespace

int main()
{
    (void)sceUserServiceInitialize(nullptr);
    int port = find_guard();
    if (port < 0)
    {
        const int result = send_payload(kPayloadPath, kLoaderPort);
        if (result == 0)
        {
            for (int attempt = 0; attempt < 60 && port < 0; ++attempt)
            {
                usleep(250000);
                port = find_guard();
            }
        }
        if (port < 0)
        {
            g_ok = false;
            if (result == 1)
            {
                copy_text(g_line1, "GUARD PAYLOAD IS MISSING");
                copy_text(g_line2, "APP ASSET /APP0/ASSETS/PS5-GUARD.ELF NOT FOUND");
                copy_text(g_line3, "REINSTALL THE PS5 GUARD APP PACKAGE");
                copy_text(g_line4, "THE APP ARCHIVE SHOULD INCLUDE THE PAYLOAD ELF");
            }
            else if (result == 3)
            {
                copy_text(g_line1, "COULD NOT REACH THE PAYLOAD LOADER");
                copy_text(g_line2, "PORT 9021 IS NOT ACCEPTING CONNECTIONS");
                copy_text(g_line3, "START Y2JB FIRST, THEN OPEN PS5 GUARD AGAIN");
                copy_text(g_line4, "THE GUARD RUNS AS A PAYLOAD OUTSIDE THIS APP");
            }
            else if (result == 0)
            {
                copy_text(g_line1, "GUARD DID NOT ANSWER");
                copy_text(g_line2, "NO API ANSWER ON PORTS 8080-8089");
                copy_text(g_line3, "CHECK /DATA/PS5GUARD/GUARD.LOG WITH WFM");
                copy_text(g_line4, "THEN OPEN PS5 GUARD AGAIN");
            }
            else
            {
                copy_text(g_line1, "COULD NOT SEND THE GUARD PAYLOAD");
                copy_text(g_line2, "TCP 127.0.0.1:9021 FAILED");
                copy_text(g_line3, "START Y2JB FIRST, THEN OPEN PS5 GUARD AGAIN");
                copy_text(g_line4, "ERROR CODE 2=SOCKET 4=SEND");
            }
            ps5::demo::run(draw_scene, "ps5 guard");
        }
    }

    char key[80]{};
    const bool have_key = read_api_key(key, sizeof(key));
    char url[192]{};
    if (have_key)
        std::snprintf(url, sizeof(url), "http://127.0.0.1:%d/?key=%s", port, key);
    else
        std::snprintf(url, sizeof(url), "http://127.0.0.1:%d/", port);

    const bool browser_ok = sceSystemServiceLaunchWebBrowser(url, nullptr) == 0;
    g_ok = true;
    copy_text(g_line1, "GUARD IS RUNNING");
    std::snprintf(g_line2.data(), g_line2.size(), "HTTP://127.0.0.1:%d", port);
    if (browser_ok)
    {
        if (have_key)
        {
            copy_text(g_line3, "BROWSER OPENED - SIGNED IN WITH YOUR API KEY");
            copy_text(g_line4, "IF THE BROWSER DID NOT OPEN, TYPE THE ADDRESS ABOVE");
        }
        else
        {
            copy_text(g_line3, "BROWSER OPENED - SIGN IN WITH YOUR API KEY");
            copy_text(g_line4, "KEY: /DATA/PS5GUARD/GUARD.INI (API_KEY)");
        }
        // Launching the browser does not end this process; stay alive quietly
        // while the browser (already in front) serves the Guard dashboard.
        for (;;)
            usleep(1000000);
    }

    copy_text(g_line3, "OPEN THIS ADDRESS IN THE PS5 WEB BROWSER");
    copy_text(g_line4, "API KEY: /DATA/PS5GUARD/GUARD.INI (API_KEY)");
    ps5::demo::run(draw_scene, "ps5 guard");
}
