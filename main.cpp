// sec2 — контроль списка библиотек в Makefile.
//
// Программа читает файл Makefile, находит в нём библиотеки,
// подключаемые флагами -l<имя>, и сверяет их с разрешённым списком.
// Разрешённый список берётся из второго аргумента командной строки
// или из файла allowed.txt рядом с Makefile.
//
// Использование: sec2 <файл_Makefile> [файл_разрешённых]
// Коды выхода: 0 — все разрешены, 1 — ошибка, 2 — найдены запрещённые.

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <set>

// Одна библиотека, найденная в Makefile: имя и номер строки
struct LibraryUse {
    std::string name;
    int line;
};

// Допустимый символ в имени библиотеки
static bool isNameChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '+' || c == '.' || c == '~';
}

// Убирает комментарий: всё от '#' вне кавычек до конца строки
static std::string stripComments(const std::string& line) {
    bool inSingle = false;
    bool inDouble = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\'' && !inDouble) inSingle = !inSingle;
        else if (c == '"' && !inSingle) inDouble = !inDouble;
        else if (c == '#' && !inSingle && !inDouble) {
            return line.substr(0, i);
        }
    }
    return line;
}

// Вытаскивает библиотеки из одной строки Makefile:
// разбивает строку на слова и проверяет каждое на токен -l<имя>
static void findLibrariesInLine(const std::string& line, int lineNo,
                                std::vector<LibraryUse>& out) {
    std::istringstream tokens(line);
    std::string token;
    while (tokens >> token) {
        if (token.size() < 3 || token[0] != '-' || token[1] != 'l') {
            continue;
        }
        // имя — самый длинный начальный кусок из допустимых символов после -l
        std::string name = token.substr(2);
        size_t k = 0;
        while (k < name.size() && isNameChar(name[k])) {
            ++k;
        }
        name = name.substr(0, k);
        if (!name.empty()) {
            out.push_back({name, lineNo});
        }
    }
}

// Читает Makefile и собирает все имена библиотек из него
static std::vector<LibraryUse> parseMakefile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("не удалось открыть файл: " + path);
    }

    std::vector<LibraryUse> result;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        // убираем '\r', если файл был создан под Windows
        if (!line.empty() && line.back() == '\r') line.pop_back();
        findLibrariesInLine(stripComments(line), lineNo, result);
    }
    return result;
}

// Читает разрешённый список: по одному имени библиотеки в строке,
// '#' начинает комментарий (в том числе в конце строки)
static std::vector<std::string> loadAllowed(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        throw std::runtime_error("не удалось открыть файл разрешённых библиотек: " + path);
    }

    std::vector<std::string> result;
    std::string line;
    while (std::getline(in, line)) {
        size_t hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        size_t start = line.find_first_not_of(" \t\r");
        if (start == std::string::npos) continue;
        size_t end = line.find_last_not_of(" \t\r");
        result.push_back(line.substr(start, end - start + 1));
    }
    return result;
}

// Директория из пути (чтобы найти allowed.txt рядом с Makefile)
static std::string directoryOf(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    if (slash == std::string::npos) return ".";
    if (slash == 0) return "/";
    return path.substr(0, slash);
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Использование: " << argv[0]
                  << " <файл_Makefile> [файл_разрешённых]\n";
        std::cerr << "Коды выхода: 0 — все разрешены, 1 — ошибка, 2 — найдены запрещённые.\n";
        return 1;
    }

    std::string makefilePath = argv[1];
    std::string allowedPath = (argc == 3)
        ? argv[2]
        : directoryOf(makefilePath) + "/allowed.txt";

    try {
        std::vector<LibraryUse> found = parseMakefile(makefilePath);
        std::vector<std::string> allowed = loadAllowed(allowedPath);
        std::set<std::string> allowedSet(allowed.begin(), allowed.end());

        std::cout << "=== Контроль списка библиотек ===\n";
        std::cout << "Файл Makefile:          " << makefilePath << "\n";
        std::cout << "Файл разрешённых:       " << allowedPath << "\n";
        std::cout << "Разрешённые библиотеки: ";
        if (allowed.empty()) {
            std::cout << "(список пуст)\n";
        } else {
            for (size_t i = 0; i < allowed.size(); ++i) {
                if (i > 0) std::cout << ", ";
                std::cout << "-l" << allowed[i];
            }
            std::cout << "\n";
        }

        std::cout << "\nНайденные библиотеки по флагам -l:\n";
        if (found.empty()) {
            std::cout << "  (не найдено)\n";
        }
        int allowedCount = 0, deniedCount = 0;
        for (const LibraryUse& use : found) {
            std::cout << "  строка " << use.line << ": -l" << use.name << "   ";
            if (allowedSet.count(use.name) > 0) {
                std::cout << "РАЗРЕШЕНА\n";
                ++allowedCount;
            } else {
                std::cout << "ЗАПРЕЩЕНА\n";
                ++deniedCount;
            }
        }

        std::cout << "\nИтог: найдено библиотек — " << found.size()
                  << ", разрешено — " << allowedCount
                  << ", запрещено — " << deniedCount << "\n";

        if (deniedCount > 0) {
            std::cout << "\nРезультат: НЕТ УСПЕХА — найдены запрещённые библиотеки.\n";
            std::cout << "Исправьте Makefile или добавьте библиотеки в файл разрешённых.\n";
            return 2;
        }

        std::cout << "\nРезультат: УСПЕХ — все библиотеки разрешены.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
}