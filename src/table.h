#pragma once
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include <ftxui/dom/elements.hpp>
#include <ftxui/dom/table.hpp>
#include <ftxui/screen/screen.hpp>

// Tabela do wyświetlenia: pierwszy wiersz to nagłówek.
using TextTable = std::vector<std::vector<std::string>>;

// Długość tekstu w ZNAKACH, nie w bajtach (polskie litery w UTF-8 mają 2 bajty).
inline std::size_t textLength(const std::string& text) {
    std::size_t n = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) n++;
    }
    return n;
}

// Zamienia tabelę na zwykły tekst z równymi kolumnami (używa tego raport do pliku).
inline std::string formatTable(const TextTable& rows) {
    if (rows.empty()) return "";
    std::vector<std::size_t> width(rows[0].size(), 0);
    for (const auto& row : rows)
        for (std::size_t i = 0; i < row.size() && i < width.size(); i++)
            width[i] = std::max(width[i], textLength(row[i]));

    std::size_t lineWidth = 0;
    for (std::size_t w : width) lineWidth += w + 2;

    std::string result;
    for (std::size_t r = 0; r < rows.size(); r++) {
        for (std::size_t i = 0; i < width.size(); i++) {
            std::string cell = i < rows[r].size() ? rows[r][i] : "";
            result += cell + std::string(width[i] - textLength(cell) + 2, ' ');
        }
        result += '\n';
        if (r == 0) result += std::string(lineWidth, '-') + '\n';   // kreska pod nagłówkiem
    }
    return result;
}

// Wypisuje tabelę w konsoli za pomocą FTXUI (ramka, pogrubiony nagłówek).
inline void printTable(const TextTable& rows) {
    using namespace ftxui;
    Table table(rows);
    table.SelectAll().Border(LIGHT);
    table.SelectRow(0).Decorate(bold);
    Element document = table.Render();

    Screen screen = Screen::Create(Dimension::Full(), Dimension::Fit(document));
    Render(screen, document);
    screen.Print();
    std::cout << std::endl;
}