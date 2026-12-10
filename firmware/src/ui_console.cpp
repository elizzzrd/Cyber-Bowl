#include "ui_internal.hpp"

namespace UiInternal
{
    namespace
    {
        char lines[VISIBLE_ROWS][256];
        char frame[2048];
        size_t sent = 0;
        size_t length = 0;
        bool refresh = true;
        uint32_t lastFrame = 0;
    }

    void requestConsoleRefresh()
    {
        refresh = true;
    }

    void readConsole()
    {
        // One event per loop. Ignore line endings so Enter cannot confirm twice.
        if (FeedingController::busy())
        {
            // Discard navigation queued during dispensing and prioritize stop.
            int pending = Serial.available();
            while (pending-- > 0)
            {
                const int command = Serial.read();
                if (command == 'x' || command == 'a')
                    back.setVirtualPress(true);
                if (command == '?')
                    refresh = true;
            }
            return;
        }
        const int key = Serial.read();
        switch (key)
        {
        case 'w': up.setVirtualPress(true); break;
        case 's': down.setVirtualPress(true); break;
        case 'd': ok.setVirtualPress(true); break;
        case 'a':
        case 'x': back.setVirtualPress(true); break;
        case '?':
            refresh = true;
            state.redrawRequested = true;
            break;
        }
    }

    void flushConsole()
    {
        if (sent >= length)
            return;
        const int room = Serial.availableForWrite();
        if (room <= 0)
            return;
        const size_t count = std::min(length - sent, static_cast<size_t>(room));
        sent += Serial.write(reinterpret_cast<const uint8_t*>(frame + sent), count);
    }

    void beginConsoleFrame()
    {
        for (auto& line : lines)
            line[0] = 0;
    }

    void consoleRow(int slot, const char* left, const char* right, bool selected)
    {
        snprintf(lines[slot], sizeof(lines[slot]), "%s%s%s%s",
                 selected ? "> " : "  ", left, *right ? "  " : "", right);
    }

    void endConsoleFrame(const char* title, const char* footer, bool pageChanged)
    {
        static bool wasBusy = false;
        const bool busy = FeedingController::busy();
        refresh |= pageChanged || wasBusy != busy;
        wasBusy = busy;
        if (sent < length)
            return;
        if (!refresh && millis() - lastFrame < 1000)
            return;
        refresh = false;
        lastFrame = millis();
        // Clear only the visible terminal area. Send in chunks between controller updates.
        length = snprintf(frame, sizeof(frame), "\033[2J\033[H%s%s\r\n\r\n",
                          title, Ui::serviceMode() ? "   [Расписание на паузе]" : "");
        for (const auto& line : lines)
            length += snprintf(frame + length, sizeof(frame) - length, "%s\r\n", line);
        length += snprintf(frame + length, sizeof(frame) - length,
                           "\r\n%s\r\nw UP (+)   s DOWN (-)   d OK   a BACK   x BACK/STOP   ? Refresh\r\n",
                           footer);
        sent = 0;
    }
}
