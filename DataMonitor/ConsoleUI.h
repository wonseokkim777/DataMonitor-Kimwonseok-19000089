#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <string>
#include <vector>
#include "DataStore.h"

enum Color : WORD {
    WHITE   = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    GRAY    = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
    CYAN    = FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY,
    GREEN_C = FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    YELLOW  = FOREGROUND_RED  | FOREGROUND_GREEN | FOREGROUND_INTENSITY,
    RED_C   = FOREGROUND_RED  | FOREGROUND_INTENSITY,
    MAGENTA = FOREGROUND_RED  | FOREGROUND_BLUE  | FOREGROUND_INTENSITY,
};

// Korean strings as UTF-8 hex escapes (safe for any MSVC encoding setting)
// "\xEC\x8B\xA4\xEC\x8B\x9C\xEA\xB0\x84 \xEB\xAC\xB4\xEB\x8B\xA4 \xEB\xB3\xB4\xEB\x8B\xA4" = irrelevant
static const char* STR_TITLE  = "DataMonitor | \xEC\xA3\xBC\xEB\xB0\xB8\xC2\xB7\xEC\x8B\x9C\xEB\xA3\x8C \xEB\xA0\xBC\xEA\xB3\xA0 \xEC\x8B\xA4\xEC\x8B\x9C\xEA\xB0\x84 \xEB\xB3\xB4\xEB\x8B\xA4";

class ConsoleUI {
public:
    ConsoleUI() {
        hOut_ = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
        CONSOLE_CURSOR_INFO ci{ 1, FALSE };
        SetConsoleCursorInfo(hOut_, &ci);
        SetConsoleTitle(L"DataMonitor - \xC8\xFC\xB9\xAC/\xBD\xC3\xB7\xE1 \xC0\xE7\xB0\xED \xBF\xD5\xBC\xD3 \xB8\xF0\xB4\xCF\xC5\xCD\xB8\xAE\xBD\xC7");
        SMALL_RECT rect{ 0, 0, 109, 46 };
        SetConsoleWindowInfo(hOut_, TRUE, &rect);
        COORD size{ 110, 47 };
        SetConsoleScreenBufferSize(hOut_, size);
    }

    ~ConsoleUI() {
        CONSOLE_CURSOR_INFO ci{ 1, TRUE };
        SetConsoleCursorInfo(hOut_, &ci);
        SetConsoleTextAttribute(hOut_, GRAY);
    }

    void render(const DataStore& ds) {
        moveTo(0, 0);
        drawHeader(ds.lastUpdate());
        drawOrders(ds.orders());
        drawSamples(ds.samples());
        drawFooter();
    }

private:
    HANDLE hOut_;

    void moveTo(int x, int y) {
        COORD c{ (SHORT)x, (SHORT)y };
        SetConsoleCursorPosition(hOut_, c);
    }

    void print(const char* s, WORD color = WHITE) {
        SetConsoleTextAttribute(hOut_, color);
        DWORD written;
        WriteConsoleA(hOut_, s, (DWORD)strlen(s), &written, nullptr);
    }

    void drawHeader(const std::string& ts) {
        print("==============================================================================================================\n", CYAN);
        char buf[128];
        // "[DataMonitor] | 주문/시료 재고 실시간 모니터링 | 최종 갱신: HH:MM:SS | 갱신주기: 2s"
        // Using hex escapes for Korean in format string
        snprintf(buf, sizeof(buf),
            "  [DataMonitor]  \xEC\xA3\xBC\xEB\xB0\xB8/\xEC\x8B\x9C\xEB\xA3\x8C \xEC\x9E\xAC\xEA\xB3\xA0 \xEC\x8B\xA4\xEC\x8B\x9C\xEA\xB0\x84 \xEB\xAA\xA8\xEB\x8B\x88\xED\x84\xB0\xEB\xA7\x81  |  "
            "\xEC\xB5\x9C\xEC\xA2\x85 \xEA\xB0\xB1\xEC\x8B\xA0: %s  |  \xEA\xB0\xB1\xEC\x8B\xA0\xEC\xA3\xBC\xEA\xB8\xB0: 2s",
            ts.c_str());
        print(buf, CYAN);
        print("\n==============================================================================================================\n\n", CYAN);
    }

    void drawOrders(const std::vector<Order>& orders) {
        // "[ 주문 현황 ]"
        print("  [ \xEC\xA3\xBC\xEB\xB0\xB8 \xED\x98\x84\xED\x99\xA9 ]\n", YELLOW);
        print("  +--------+--------------+----------+--------------+----------+\n", GRAY);
        // "| 주문번호 | 품목 | 수량 | 상태 | 접수시각 |"
        print("  | \xEC\xA3\xBC\xEB\xB0\xB8\xEB\xB2\x88\xED\x98\xB8 | "
              "\xED\x92\x88\xEB\xAA\xA9\xEB\xAA\xA9         | "
              "\xEC\x88\x98\xEB\x9F\x89    | "
              "\xEC\x83\x81\xED\x83\x9C      | "
              "\xEC\xA0\x91\xEC\x88\x98\xEC\x8B\x9C\xEA\xB0\x81 |\n", WHITE);
        print("  +--------+--------------+----------+--------------+----------+\n", GRAY);

        int shown = 0;
        for (const auto& o : orders) {
            if (shown >= 10) break;
            char left[80], right[30];
            snprintf(left,  sizeof(left),  "  | %6d | %-12s | %8d | ", o.id, o.product.c_str(), o.quantity);
            snprintf(right, sizeof(right), " | %-8s |\n", o.timestamp.c_str());
            print(left, GRAY);
            char stBuf[14];
            snprintf(stBuf, sizeof(stBuf), "%-12s", orderStatusStr(o.status));
            print(stBuf, orderStatusColor(o.status));
            print(right, GRAY);
            ++shown;
        }
        for (int i = shown; i < 10; ++i)
            print("  |        |              |          |              |          |\n", GRAY);

        print("  +--------+--------------+----------+--------------+----------+\n\n", GRAY);
    }

    void drawSamples(const std::vector<SampleItem>& items) {
        // "[ 시료 재고 현황 ]"
        print("  [ \xEC\x8B\x9C\xEB\xA3\x8C \xEC\x9E\xAC\xEA\xB3\xA0 \xED\x98\x84\xED\x99\xA9 ]\n", YELLOW);
        print("  +----+----------------+----------+-----------+--------------+----------+\n", GRAY);
        // "| ID | 시료명 | 현재재고 | 최소기준 | 보관위치 | 상태 |"
        print("  | ID | \xEC\x8B\x9C\xEB\xA3\x8C\xEB\xAA\x85         | "
              "\xED\x98\x84\xEC\x9E\xAC\xEC\x9E\xAC\xEA\xB3\xA0 | "
              "\xEC\xB5\x9C\xEC\x86\x8C\xEA\xB8\xB0\xEC\xA4\x80  | "
              "\xEB\xB3\xB4\xEA\xB4\x80\xEC\x9C\x84\xEC\xB9\x98    | "
              "\xEC\x83\x81\xED\x83\x9C     |\n", WHITE);
        print("  +----+----------------+----------+-----------+--------------+----------+\n", GRAY);

        for (const auto& s : items) {
            char left[128], right[8];
            snprintf(left,  sizeof(left),  "  | %2d | %-14s | %8d | %9d | %-12s | ",
                s.id, s.name.c_str(), s.stock, s.minStock, s.location.c_str());
            snprintf(right, sizeof(right), "|\n");
            print(left, GRAY);
            char stBuf[10];
            snprintf(stBuf, sizeof(stBuf), "%-8s", sampleStatusStr(s.status));
            print(stBuf, sampleStatusColor(s.status));
            print(right, GRAY);
        }

        print("  +----+----------------+----------+-----------+--------------+----------+\n\n", GRAY);

        // Legend
        print("  ", GRAY);
        print("[\xEC\xA0\x95\xEC\x83\x81]", GREEN_C);  print("  ", GRAY);   // [정상]
        print("[\xEB\xB6\x80\xEC\xA1\xB1]", YELLOW);   print("  ", GRAY);   // [부족]
        print("[\xEC\x9C\x84\xED\x97\x98]", RED_C);    print("  ", GRAY);   // [위험]
        print("[\xEC\x86\x8C\xEC\xA7\x84]", MAGENTA);  print("\n", GRAY);   // [소진]
    }

    void drawFooter() {
        // "  Q: 종료"
        print("\n  Q: \xEC\xA2\x85\xEB\xA3\x8C\n", GRAY);
    }

    static const char* orderStatusStr(OrderStatus s) {
        switch (s) {
        case OrderStatus::PENDING:    return "\xEB\x8C\x80\xEA\xB8\xB0\xEC\xA4\x91";   // 대기중
        case OrderStatus::PROCESSING: return "\xEC\xB2\x98\xEB\xA6\xAC\xEC\xA4\x91";   // 처리중
        case OrderStatus::COMPLETED:  return "\xEC\x99\x84\xEB\xA3\x8C";               // 완료
        case OrderStatus::CANCELLED:  return "\xEC\xB7\xA8\xEC\x86\x8C";               // 취소
        }
        return "";
    }

    static WORD orderStatusColor(OrderStatus s) {
        switch (s) {
        case OrderStatus::PENDING:    return YELLOW;
        case OrderStatus::PROCESSING: return CYAN;
        case OrderStatus::COMPLETED:  return GREEN_C;
        case OrderStatus::CANCELLED:  return MAGENTA;
        }
        return WHITE;
    }

    static const char* sampleStatusStr(SampleStatus s) {
        switch (s) {
        case SampleStatus::NORMAL:       return "\xEC\xA0\x95\xEC\x83\x81";            // 정상
        case SampleStatus::LOW:          return "\xEB\xB6\x80\xEC\xA1\xB1";            // 부족
        case SampleStatus::CRITICAL:     return "\xEC\x9C\x84\xED\x97\x98";            // 위험
        case SampleStatus::OUT_OF_STOCK: return "\xEC\x86\x8C\xEC\xA7\x84";            // 소진
        }
        return "";
    }

    static WORD sampleStatusColor(SampleStatus s) {
        switch (s) {
        case SampleStatus::NORMAL:       return GREEN_C;
        case SampleStatus::LOW:          return YELLOW;
        case SampleStatus::CRITICAL:     return RED_C;
        case SampleStatus::OUT_OF_STOCK: return MAGENTA;
        }
        return WHITE;
    }
};
