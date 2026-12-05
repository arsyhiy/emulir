// #include "basic.hpp"
// #include "hardware/machine.hpp"
// #include "text_screen.hpp"
// 
// #include <iostream>
// #include <sstream>
// #include <algorithm>
// #include <cstring>
// #include <fstream>
// #include <cctype>
// #include <dirent.h>
// #include <sys/stat.h>
// 
// namespace homecomputer {
// 
// BasicInterpreter::BasicInterpreter(Machine& machine)
//     : machine_{machine}
// {
// }
// 
// void BasicInterpreter::init()
// {
//     std::uint8_t* memory = machine_.getMemory();
//     
//     // Очищаем видеопамять и выводим приветствие.
//     TextScreen::clear(memory);
//     TextScreen::writeText(memory, 0, 0, "TRS-80 HOME COMPUTER v0.2");
//     TextScreen::writeText(memory, 1, 0, "READY");
//     TextScreen::writeText(memory, 2, 0, "");
//     TextScreen::writeText(memory, 3, 0, "TYPE HELP FOR COMMANDS");
//     
//     std::cout << "\n========================================\n";
//     std::cout << "  TRS-80 HOME COMPUTER v0.2\n";
//     std::cout << "  READY\n";
//     std::cout << "  Type HELP for commands\n";
//     std::cout << "========================================\n\n";
// }
// 
// void BasicInterpreter::showPrompt()
// {
//     std::cout << "> ";
//     std::cout.flush();
// }
// 
// std::vector<std::string> BasicInterpreter::listPrograms()
// {
//     std::vector<std::string> files;
//     
//     DIR* dir = opendir("programs");
//     if (dir == nullptr) {
//         return files;
//     }
//     
//     struct dirent* entry;
//     while ((entry = readdir(dir)) != nullptr) {
//         if (entry->d_name[0] == '.') continue;
//         if (entry->d_type == DT_DIR) continue;
//         files.push_back(entry->d_name);
//     }
//     
//     closedir(dir);
//     std::sort(files.begin(), files.end());
//     return files;
// }
// 
// bool BasicInterpreter::isFile(const std::string& filename)
// {
//     struct stat buffer;
//     return (stat(filename.c_str(), &buffer) == 0 && S_ISREG(buffer.st_mode));
// }
// 
// std::string BasicInterpreter::findFile(const std::string& pattern)
// {
//     // Если это абсолютный путь, проверяем его напрямую
//     if (isFile(pattern)) {
//         return pattern;
//     }
//     
//     // Иначе ищем в папке programs/
//     std::string in_programs = "programs/" + pattern;
//     if (isFile(in_programs)) {
//         return in_programs;
//     }
//     
//     // Пробуем по расширению
//     std::string with_bin = pattern + ".bin";
//     if (isFile(with_bin)) {
//         return with_bin;
//     }
//     
//     in_programs = "programs/" + pattern + ".bin";
//     if (isFile(in_programs)) {
//         return in_programs;
//     }
//     
//     return "";  // Not found
// }
// 
// std::string BasicInterpreter::trimQuotes(const std::string& str)
// {
//     std::string result = str;
//     
//     // Удаляем кавычки в начале и конце
//     if (!result.empty() && result.front() == '"' && result.back() == '"') {
//         result = result.substr(1, result.length() - 2);
//     }
//     
//     return result;
// }
// 
// std::string BasicInterpreter::expandVariables(const std::string& str)
// {
//     // Простое расширение переменных вида $VAR
//     std::string result = str;
//     
//     for (auto& var : variables_) {
//         std::string var_ref = "$" + var.first;
//         size_t pos = 0;
//         while ((pos = result.find(var_ref, pos)) != std::string::npos) {
//             result.replace(pos, var_ref.length(), var.second);
//             pos += var.second.length();
//         }
//     }
//     
//     return result;
// }
// 
// void BasicInterpreter::executeCommand(const std::string& input)
// {
//     // Пропускаем пустые команды
//     if (input.empty() || input.find_first_not_of(" \t") == std::string::npos) {
//         return;
//     }
//     
//     // Парсим команду
//     std::istringstream iss(input);
//     std::string cmd;
//     iss >> cmd;
//     
//     // Преобразуем в верхний регистр
//     std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
//     
//     // Получаем оставшиеся аргументы
//     std::string args;
//     std::getline(iss, args);
//     
//     // Удаляем пробелы в начале аргументов
//     args.erase(0, args.find_first_not_of(" \t"));
//     
//     // Выполняем команду
//     if (cmd == "PRINT" || cmd == "?") {
//         cmdPrint(args);
//     } else if (cmd == "LOAD") {
//         cmdLoad(args);
//     } else if (cmd == "RUN") {
//         cmdRun(args);
//     } else if (cmd == "SYSTEM" || cmd == "SYS") {
//         cmdSystem(args);
//     } else if (cmd == "CPU") {
//         cmdCPU(args);
//     } else if (cmd == "CLEAR" || cmd == "CLS") {
//         cmdClear();
//     } else if (cmd == "LIST") {
//         cmdList(args);
//     } else if (cmd == "LET") {
//         cmdLet(args);
//     } else if (cmd == "HELP" || cmd == "H") {
//         cmdHelp();
//     } else if (cmd == "EXIT" || cmd == "QUIT" || cmd == "BYE") {
//         running_ = false;
//         std::cout << "Goodbye!\n";
//     } else if (!cmd.empty()) {
//         std::cout << "SYNTAX ERROR\n";
//         std::uint8_t* memory = machine_.getMemory();
//         TextScreen::writeText(memory, 5, 0, "ERROR: Unknown command");
//     }
// }
// 
// void BasicInterpreter::cmdPrint(const std::string& args)
// {
//     if (args.empty()) {
//         std::cout << "\n";
//         return;
//     }
//     
//     // Удаляем кавычки, если есть
//     std::string text = trimQuotes(args);
//     
//     // Расширяем переменные
//     text = expandVariables(text);
//     
//     std::cout << text << "\n";
//     
//     // Выводим также на видеопамять
//     std::uint8_t* memory = machine_.getMemory();
//     
//     // Ищем свободную строку для вывода
//     static int output_row = 5;
//     if (output_row >= 15) {
//         output_row = 5;  // Переполнение, начинаем заново
//     }
//     
//     TextScreen::writeText(memory, output_row++, 0, text.c_str());
// }
// 
// void BasicInterpreter::cmdLoad(const std::string& args)
// {
//     if (args.empty()) {
//         std::cout << "LOAD: Missing filename\n";
//         std::cout << "Usage: LOAD \"filename\"\n";
//         return;
//     }
//     
//     std::string filename = trimQuotes(args);
//     
//     // Ищем файл
//     std::string fullpath = findFile(filename);
//     
//     if (fullpath.empty()) {
//         std::cout << "FILE NOT FOUND: " << filename << "\n";
//         std::cout << "Available files:\n";
//         
//         for (const auto& f : listPrograms()) {
//             std::cout << "  " << f << "\n";
//         }
//         
//         std::uint8_t* memory = machine_.getMemory();
//         TextScreen::writeText(memory, 5, 0, "ERROR: FILE NOT FOUND");
//         return;
//     }
//     
//     std::cout << "LOADING " << fullpath << "\n";
//     
//     // Определяем адрес загрузки по расширению файла
//     std::uint16_t load_address = 0x3000;  // Default
//     
//     // Загружаем программу
//     if (machine_.loadProgram(fullpath.c_str(), load_address)) {
//         std::cout << "PROGRAM LOADED AT 0x" << std::hex << load_address << std::dec << "\n";
//         
//         // Получаем размер файла
//         std::ifstream file(fullpath, std::ios::binary | std::ios::ate);
//         if (file.good()) {
//             size_t size = file.tellg();
//             std::cout << "FILE SIZE: " << size << " bytes\n";
//         }
//         
//         last_loaded_file_ = fullpath;
//         
//         std::uint8_t* memory = machine_.getMemory();
//         TextScreen::writeText(memory, 5, 0, "LOADED OK");
//     } else {
//         std::cout << "LOAD ERROR\n";
//         std::uint8_t* memory = machine_.getMemory();
//         TextScreen::writeText(memory, 5, 0, "ERROR: LOAD FAILED");
//     }
// }
// 
// void BasicInterpreter::cmdRun(const std::string& args)
// {
//     std::string filename;
//     
//     // RUN с аргументом = LOAD + RUN
//     if (!args.empty()) {
//         filename = trimQuotes(args);
//         
//         // Ищем файл
//         std::string fullpath = findFile(filename);
//         
//         if (fullpath.empty()) {
//             std::cout << "FILE NOT FOUND: " << filename << "\n";
//             return;
//         }
//         
//         // Загружаем
//         if (!machine_.loadProgram(fullpath.c_str(), 0x3000)) {
//             std::cout << "LOAD ERROR\n";
//             return;
//         }
//         
//         last_loaded_file_ = fullpath;
//     }
//     
//     std::cout << "RUNNING";
//     if (!last_loaded_file_.empty()) {
//         std::cout << " (" << last_loaded_file_ << ")";
//     }
//     std::cout << "\n";
//     
//     std::uint8_t* memory = machine_.getMemory();
//     TextScreen::writeText(memory, 6, 0, "RUNNING...");
//     
//     // Запускаем программу (выполняем инструкции)
//     // Пока это просто выводит содержимое файла
//     for (int i = 0; i < 1000; ++i) {
//         machine_.run(1);
//     }
//     
//     std::cout << "PROGRAM STOPPED\n";
//     TextScreen::writeText(memory, 7, 0, "STOPPED");
// }
// 
// void BasicInterpreter::cmdSystem(const std::string& args)
// {
//     // SYSTEM или SYS — прыжок на машинный код по адресу
//     std::uint16_t address = 0x3000;  // Default
//     
//     if (!args.empty()) {
//         try {
//             if (args.find("0x") == 0 || args.find("0X") == 0) {
//                 address = std::stoul(args, nullptr, 16);
//             } else {
//                 address = std::stoul(args, nullptr, 16);
//             }
//         } catch (...) {
//             std::cout << "INVALID ADDRESS\n";
//             return;
//         }
//     }
//     
//     std::cout << "JUMPING TO 0x" << std::hex << address << std::dec << "\n";
//     
//     std::uint8_t* memory = machine_.getMemory();
//     TextScreen::writeText(memory, 8, 0, "SYSTEM CALL");
//     
//     // Выполняем машинный код
//     for (int i = 0; i < 100; ++i) {
//         machine_.run(1);
//     }
// }
// 
// void BasicInterpreter::cmdClear()
// {
//     std::cout << "\033[2J\033[H";  // ANSI clear screen
//     std::cout.flush();
//     
//     std::uint8_t* memory = machine_.getMemory();
//     TextScreen::clear(memory);
//     TextScreen::writeText(memory, 0, 0, "SCREEN CLEARED");
// }
// 
// void BasicInterpreter::cmdList(const std::string& args)
// {
//     (void)args;
//     
//     std::cout << "AVAILABLE PROGRAMS:\n\n";
//     
//     auto files = listPrograms();
//     
//     if (files.empty()) {
//         std::cout << "No programs found in 'programs/' directory\n";
//         return;
//     }
//     
//     int count = 0;
//     for (const auto& file : files) {
//         std::cout << "  " << (count + 1) << ". " << file;
//         
//         // Показываем размер файла
//         try {
//             size_t size = 0;
//             struct stat st;
//             if (stat(("programs/" + file).c_str(), &st) == 0) {
//                 size = st.st_size;
//                 std::cout << " (" << size << " bytes)";
//             }
//             std::cout << " (" << size << " bytes)";
//         } catch (...) {
//         }
//         
//         std::cout << "\n";
//         count++;
//     }
//     
//     std::cout << "\nUsage: LOAD \"filename\"\n";
// }
// 
// void BasicInterpreter::cmdLet(const std::string& args)
// {
//     // LET var = value
//     // Простой парсер: VAR = "VALUE"
//     
//     size_t eq_pos = args.find('=');
//     if (eq_pos == std::string::npos) {
//         std::cout << "LET SYNTAX ERROR\n";
//         std::cout << "Usage: LET VAR = \"value\"\n";
//         return;
//     }
//     
//     std::string var_name = args.substr(0, eq_pos);
//     std::string var_value = args.substr(eq_pos + 1);
//     
//     // Удаляем пробелы
//     var_name.erase(0, var_name.find_first_not_of(" \t"));
//     var_name.erase(var_name.find_last_not_of(" \t") + 1);
//     var_value.erase(0, var_value.find_first_not_of(" \t"));
//     var_value.erase(var_value.find_last_not_of(" \t") + 1);
//     
//     // Преобразуем в верхний регистр
//     std::transform(var_name.begin(), var_name.end(), var_name.begin(), ::toupper);
//     
//     // Удаляем кавычки из значения
//     var_value = trimQuotes(var_value);
//     
//     variables_[var_name] = var_value;
//     
//     std::cout << "LET " << var_name << " = " << var_value << "\n";
// }
// 
// void BasicInterpreter::cmdHelp()
// {
//     std::cout << "\n";
//     std::cout << "╔════════════════════════════════════════╗\n";
//     std::cout << "║  TRS-80 BASIC COMMANDS (v0.2)         ║\n";
//     std::cout << "╚════════════════════════════════════════╝\n\n";
//     
//     std::cout << "FILE OPERATIONS:\n";
//     std::cout << "  LIST                    - List available programs\n";
//     std::cout << "  LOAD \"filename\"         - Load program from disk\n";
//     std::cout << "  RUN                     - Run loaded program\n";
//     std::cout << "  RUN \"filename\"          - Load and run program\n";
//     std::cout << "  SYSTEM [address]        - Jump to machine code\n";
//     std::cout << "\n";
//     
//     std::cout << "OUTPUT:\n";
//     std::cout << "  PRINT \"text\"            - Print text to screen\n";
//     std::cout << "  ?                       - Shortcut for PRINT\n";
//     std::cout << "  CLEAR                   - Clear screen\n";
//     std::cout << "\n";
//     
//     std::cout << "VARIABLES:\n";
//     std::cout << "  LET VAR = \"value\"       - Assign variable\n";
//     std::cout << "  PRINT $VAR              - Print variable (use $VAR)\n";
//     std::cout << "\n";
//     
//     std::cout << "DEBUG:\n";
//     std::cout << "  CPU STEP                - Execute one CPU instruction\n";
//     std::cout << "  CPU RUN N               - Execute N instructions\n";
//     std::cout << "\n";
//     
//     std::cout << "OTHER:\n";
//     std::cout << "  HELP                    - Show this help\n";
//     std::cout << "  EXIT                    - Exit emulator\n";
//     std::cout << "\n";
//     
//     std::cout << "EXAMPLES:\n";
//     std::cout << "  > LIST\n";
//     std::cout << "  > LOAD \"hello.txt\"\n";
//     std::cout << "  > RUN\n";
//     std::cout << "  > LET FILE = \"programs/test.bin\"\n";
//     std::cout << "  > RUN $FILE\n";
//     std::cout << "\n";
// }
// 
// void BasicInterpreter::cmdCPU(const std::string& args)
// {
//     std::string cmd = args;
//     if (cmd.empty()) {
//         cmd = "STEP";
//     }
//     
//     std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
//     
//     if (cmd == "STEP") {
//         std::cout << "CPU STEP EXECUTED\n";
//         machine_.run(1);
//     } else if (cmd.find("RUN") == 0) {
//         int count = 10;  // Default
//         
//         // Парсим число после RUN
//         std::string num_str = cmd.substr(3);
//         num_str.erase(0, num_str.find_first_not_of(" \t"));
//         
//         if (!num_str.empty()) {
//             try {
//                 count = std::stoi(num_str);
//             } catch (...) {
//                 count = 10;
//             }
//         }
//         
//         machine_.run(count);
//         std::cout << "CPU RAN " << count << " STEPS\n";
//     } else {
//         std::cout << "CPU USAGE:\n";
//         std::cout << "  CPU STEP    - Execute one instruction\n";
//         std::cout << "  CPU RUN N   - Execute N instructions\n";
//     }
// }
// 
// } // namespace homecomputer


#include "basic.hpp"

#include "hardware/machine.hpp"
#include "text_screen.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace homecomputer {

namespace {

std::string trim(const std::string& value)
{
    const auto first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return "";
    }

    const auto last = value.find_last_not_of(" \t\r\n");

    return value.substr(first, last - first + 1);
}

} // namespace

BasicInterpreter::BasicInterpreter(Machine& machine)
    : machine_{machine}
{
}

// ============================================================
// INITIALIZATION
// ============================================================

void BasicInterpreter::init()
{
    std::uint8_t* memory = machine_.getMemory();

    TextScreen::clear(memory);

    TextScreen::writeText(
        memory, 0, 0,
        "TRS-80 HOME COMPUTER v0.2"
    );

    TextScreen::writeText(
        memory, 1, 0,
        "COPYRIGHT 2026"
    );

    TextScreen::writeText(
        memory, 2, 0,
        "READY"
    );

    TextScreen::writeText(
        memory, 3, 0,
        "TYPE HELP FOR COMMANDS"
    );

    output_row_ = 4;
    input_.clear();
    history_.clear();
    history_index_ = 0;

    running_ = true;
}

bool BasicInterpreter::isRunning() const noexcept
{
    return running_;
}

// ============================================================
// SCREEN
// ============================================================

void BasicInterpreter::scrollScreen()
{
    std::uint8_t* memory = machine_.getMemory();

    constexpr int FIRST_ROW = 4;

    const std::uint16_t start =
        TextScreen::VIDEO_MEMORY_START +
        FIRST_ROW * TextScreen::COLUMNS;

    // Сдвигаем строки вверх
    std::memmove(
        memory + start,
        memory + start + TextScreen::COLUMNS,
        (TextScreen::ROWS - FIRST_ROW - 1) *
            TextScreen::COLUMNS
    );

    // Очищаем последнюю строку
    std::memset(
        memory + start +
            (TextScreen::ROWS - FIRST_ROW - 1) *
                TextScreen::COLUMNS,
        ' ',
        TextScreen::COLUMNS
    );

    output_row_ = TextScreen::ROWS - 1;
}

void BasicInterpreter::printLine(const std::string& text)
{
    std::uint8_t* memory = machine_.getMemory();

    constexpr int WIDTH = TextScreen::COLUMNS;

    // Пустая строка
    if (text.empty()) {

        if (output_row_ >= TextScreen::ROWS) {
            scrollScreen();
        }

        TextScreen::writeText(
            memory,
            output_row_++,
            0,
            ""
        );

        return;
    }

    // Перенос длинного текста
    std::size_t position = 0;

    while (position < text.size()) {

        if (output_row_ >= TextScreen::ROWS) {
            scrollScreen();
        }

        std::string part = text.substr(position, WIDTH);

        TextScreen::writeText(
            memory,
            output_row_,
            0,
            part.c_str()
        );

        position += part.size();
        output_row_++;
    }
}

void BasicInterpreter::print(const std::string& text)
{
    printLine(text);
}

void BasicInterpreter::clearScreen()
{
    TextScreen::clear(machine_.getMemory());
    output_row_ = 0;
}

void BasicInterpreter::cmdClear()
{
    clearScreen();

    printLine("TRS-80 HOME COMPUTER v0.2");
    printLine("READY");
    printLine("SCREEN CLEARED");

    output_row_ = 4;
}

// ============================================================
// INPUT
// ============================================================

void BasicInterpreter::beginInput()
{
    input_.clear();
    history_index_ = history_.size();

    if (output_row_ >= TextScreen::ROWS) {
        scrollScreen();
    }

    drawInputLine();
}

// void BasicInterpreter::drawInputLine()
// {
//     std::uint8_t* memory = machine_.getMemory();
// 
//     if (output_row_ >= TextScreen::ROWS) {
//         scrollScreen();
//     }
// 
//     // Очищаем текущую строку
//     TextScreen::writeText(
//         memory,
//         output_row_,
//         0,
//         ""
//     );
// 
//     // Приглашение
//     TextScreen::writeText(
//         memory,
//         output_row_,
//         0,
//         "> "
//     );
// 
//     // Введённый текст
//     TextScreen::writeText(
//         memory,
//         output_row_,
//         INPUT_COLUMN,
//         input_.c_str()
//     );
// 
//     // Курсор
//     const int cursor_column =
//         INPUT_COLUMN + static_cast<int>(input_.size());
// 
//     if (cursor_column < TextScreen::COLUMNS) {
// 
//         TextScreen::writeText(
//             memory,
//             output_row_,
//             cursor_column,
//             "_"
//         );
//     }
// }

void BasicInterpreter::drawInputLine()
{
    std::uint8_t* memory = machine_.getMemory();

    if (output_row_ >= TextScreen::ROWS) {
        scrollScreen();
    }

    // Адрес начала текущей строки видеопамяти.
    const std::uint16_t offset =
        TextScreen::VIDEO_MEMORY_START +
        output_row_ * TextScreen::COLUMNS;

    // Полностью очищаем строку.
    std::memset(
        memory + offset,
        ' ',
        TextScreen::COLUMNS
    );

    // Приглашение.
    TextScreen::writeText(
        memory,
        output_row_,
        0,
        "> "
    );

    // Введённый текст.
    TextScreen::writeText(
        memory,
        output_row_,
        INPUT_COLUMN,
        input_.c_str()
    );

    // Курсор.
    const int cursor_column =
        INPUT_COLUMN + static_cast<int>(input_.size());

    if (cursor_column < TextScreen::COLUMNS) {
        TextScreen::writeText(
            memory,
            output_row_,
            cursor_column,
            "_"
        );
    }
}


void BasicInterpreter::appendInput(const std::string& text)
{
    if (input_.size() + text.size() > MAX_INPUT_LENGTH) {
        return;
    }

    input_ += text;

    drawInputLine();
}

void BasicInterpreter::removeInputCharacter()
{
    if (input_.empty()) {
        return;
    }

    // Удаляем последний UTF-8 символ целиком
    std::size_t pos = input_.size() - 1;

    while (pos > 0 &&
           (static_cast<unsigned char>(input_[pos]) & 0xC0) == 0x80) {
        --pos;
    }

    input_.erase(pos);

    drawInputLine();
}

void BasicInterpreter::submitInput()
{
    std::string command = trim(input_);

    // Переводим строку на следующую позицию
    output_row_++;

    if (!command.empty()) {

        // Сохраняем историю
        history_.push_back(command);

        history_index_ = history_.size();

        // Выполняем команду
        executeCommand(command);
    }

    if (running_) {
        beginInput();
    }
}

void BasicInterpreter::historyUp()
{
    if (history_.empty() || history_index_ == 0) {
        return;
    }

    --history_index_;

    input_ = history_[history_index_];

    if (input_.size() > MAX_INPUT_LENGTH) {
        input_.resize(MAX_INPUT_LENGTH);
    }

    drawInputLine();
}

void BasicInterpreter::historyDown()
{
    if (history_index_ >= history_.size()) {
        return;
    }

    ++history_index_;

    if (history_index_ == history_.size()) {
        input_.clear();
    } else {
        input_ = history_[history_index_];
    }

    drawInputLine();
}

void BasicInterpreter::showPrompt()
{
    beginInput();
}

// ============================================================
// FILE SYSTEM
// ============================================================

std::vector<std::string> BasicInterpreter::listPrograms()
{
    std::vector<std::string> files;

    DIR* dir = opendir("programs");

    if (!dir) {
        return files;
    }

    struct dirent* entry;

    while ((entry = readdir(dir)) != nullptr) {

        if (entry->d_name[0] == '.') {
            continue;
        }

        if (entry->d_type == DT_DIR) {
            continue;
        }

        files.push_back(entry->d_name);
    }

    closedir(dir);

    std::sort(files.begin(), files.end());

    return files;
}

bool BasicInterpreter::isFile(const std::string& filename)
{
    struct stat buffer;

    return stat(filename.c_str(), &buffer) == 0 &&
           S_ISREG(buffer.st_mode);
}

std::string BasicInterpreter::findFile(
    const std::string& pattern)
{
    if (isFile(pattern)) {
        return pattern;
    }

    std::string path = "programs/" + pattern;

    if (isFile(path)) {
        return path;
    }

    path = pattern + ".bin";

    if (isFile(path)) {
        return path;
    }

    path = "programs/" + pattern + ".bin";

    if (isFile(path)) {
        return path;
    }

    return "";
}

// ============================================================
// STRING UTILITIES
// ============================================================

std::string BasicInterpreter::trimQuotes(
    const std::string& str)
{
    std::string result = trim(str);

    if (result.size() >= 2 &&
        result.front() == '"' &&
        result.back() == '"') {

        result = result.substr(
            1,
            result.size() - 2
        );
    }

    return result;
}

std::string BasicInterpreter::expandVariables(
    const std::string& str)
{
    std::string result = str;

    for (const auto& var : variables_) {

        const std::string reference = "$" + var.first;

        std::size_t position = 0;

        while ((position = result.find(
            reference, position)) != std::string::npos) {

            result.replace(
                position,
                reference.size(),
                var.second
            );

            position += var.second.size();
        }
    }

    return result;
}

// ============================================================
// COMMAND PARSER
// ============================================================

void BasicInterpreter::executeCommand(
    const std::string& input)
{
    if (trim(input).empty()) {
        return;
    }

    std::istringstream stream(input);

    std::string command;

    stream >> command;

    std::transform(
        command.begin(),
        command.end(),
        command.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );

    std::string args;

    std::getline(stream, args);

    args = trim(args);

    if (command == "PRINT" || command == "?") {
        cmdPrint(args);
    }

    else if (command == "LOAD") {
        cmdLoad(args);
    }

    else if (command == "RUN") {
        cmdRun(args);
    }

    else if (command == "SYSTEM" || command == "SYS") {
        cmdSystem(args);
    }

    else if (command == "CPU") {
        cmdCPU(args);
    }

    else if (command == "CLEAR" || command == "CLS") {
        cmdClear();
    }

    else if (command == "LIST") {
        cmdList(args);
    }

    else if (command == "LET") {
        cmdLet(args);
    }

    else if (command == "INPUT") {
        cmdInput(args);
    }

    else if (command == "HELP" || command == "H") {
        cmdHelp();
    }

    else if (command == "EXIT" ||
             command == "QUIT" ||
             command == "BYE") {

        printLine("GOODBYE!");
        running_ = false;
    }

    else {
        printLine("SYNTAX ERROR");
        printLine("UNKNOWN COMMAND");
    }
}

// ============================================================
// PRINT
// ============================================================

void BasicInterpreter::cmdPrint(const std::string& args)
{
    if (args.empty()) {
        printLine();
        return;
    }

    std::string text = trimQuotes(args);

    text = expandVariables(text);

    printLine(text);
}

// ============================================================
// LOAD
// ============================================================

void BasicInterpreter::cmdLoad(const std::string& args)
{
    if (args.empty()) {
        printLine("LOAD: MISSING FILENAME");
        printLine("USAGE: LOAD \"filename\"");
        return;
    }

    std::string filename = trimQuotes(args);

    std::string fullpath = findFile(filename);

    if (fullpath.empty()) {

        printLine("FILE NOT FOUND: " + filename);
        printLine("AVAILABLE FILES:");

        for (const auto& file : listPrograms()) {
            printLine("  " + file);
        }

        return;
    }

    printLine("LOADING " + fullpath);

    constexpr std::uint16_t LOAD_ADDRESS = 0x3000;

    if (!machine_.loadProgram(
        fullpath.c_str(),
        LOAD_ADDRESS)) {

        printLine("LOAD ERROR");
        return;
    }

    last_loaded_file_ = fullpath;

    std::ifstream file(
        fullpath,
        std::ios::binary | std::ios::ate
    );

    if (file.good()) {

        const auto size = file.tellg();

        printLine(
            "FILE SIZE: " +
            std::to_string(static_cast<long long>(size)) +
            " BYTES"
        );
    }

    printLine("PROGRAM LOADED AT 0x3000");
    printLine("LOAD OK");
}

// ============================================================
// RUN
// ============================================================

// void BasicInterpreter::cmdRun(const std::string& args)
// {
//     if (!args.empty()) {
// 
//         const std::string filename = trimQuotes(args);
// 
//         const std::string fullpath = findFile(filename);
// 
//         if (fullpath.empty()) {
//             printLine("FILE NOT FOUND: " + filename);
//             return;
//         }
// 
//         if (!machine_.loadProgram(
//             fullpath.c_str(),
//             0x3000)) {
// 
//             printLine("LOAD ERROR");
//             return;
//         }
// 
//         last_loaded_file_ = fullpath;
//     }
// 
//     if (last_loaded_file_.empty()) {
//         printLine("NO PROGRAM LOADED");
//         return;
//     }
// 
//     printLine("RUNNING: " + last_loaded_file_);
// 
//     for (int i = 0; i < 1000; ++i) {
//         machine_.run(1);
//     }
// 
//     printLine("PROGRAM STOPPED");
// }


//   void BasicInterpreter::cmdRun(const std::string& args)
// {
//     if (!args.empty()) {
//         const std::string filename = trimQuotes(args);
//         const std::string fullpath = findFile(filename);
// 
//         if (fullpath.empty()) {
//             printLine("FILE NOT FOUND: " + filename);
//             return;
//         }
// 
//         if (!machine_.loadProgram(
//                 fullpath.c_str(),
//                 0x3000)) {
//             printLine("LOAD ERROR");
//             return;
//         }
// 
//         last_loaded_file_ = fullpath;
//     }
// 
//     if (last_loaded_file_.empty()) {
//         printLine("NO PROGRAM LOADED");
//         return;
//     }
// 
//     printLine("RUNNING: " + last_loaded_file_);
// 
//     constexpr std::size_t MAX_INSTRUCTIONS = 1000000;
// 
//     if (machine_.runProgram(0x3000, MAX_INSTRUCTIONS)) {
//         printLine("PROGRAM HALTED");
//     } else {
//         printLine("EXECUTION LIMIT REACHED");
//     }
// }



// void BasicInterpreter::cmdRun(const std::string& args)
// {
//     if (!args.empty()) {
//         const std::string filename = trimQuotes(args);
//         const std::string fullpath = findFile(filename);
// 
//         if (fullpath.empty()) {
//             printLine("FILE NOT FOUND: " + filename);
//             return;
//         }
// 
//         if (!machine_.loadProgram(fullpath.c_str(), 0x3000)) {
//             printLine("LOAD ERROR");
//             return;
//         }
// 
//         last_loaded_file_ = fullpath;
//     }
// 
//     if (last_loaded_file_.empty()) {
//         printLine("NO PROGRAM LOADED");
//         return;
//     }
// 
//     printLine("RUNNING: " + last_loaded_file_);
// 
//     constexpr std::size_t MAX_INSTRUCTIONS = 1000000;
// 
//     const bool halted = machine_.runProgram(
//         0x3000,
//         MAX_INSTRUCTIONS
//     );
// 
//     // Сохраняем результаты до вывода текста на экран.
//     const std::uint8_t* memory = machine_.getMemory();
// 
//     const unsigned int result4000 = memory[0x4000];
//     const unsigned int resultF300 = memory[0xF300];
// 
//     if (halted) {
//         printLine("PROGRAM HALTED");
//     } else {
//         printLine("EXECUTION LIMIT REACHED");
//     }
// 
//     printLine("RAM[4000] = " + std::to_string(result4000));
//     printLine("RAM[F300] = " + std::to_string(resultF300));
// }


void BasicInterpreter::cmdRun(const std::string& args)
{
    if (program_running_) {
        printLine("PROGRAM ALREADY RUNNING");
        return;
    }

    if (!args.empty()) {
        const std::string filename = trimQuotes(args);
        const std::string fullpath = findFile(filename);

        if (fullpath.empty()) {
            printLine("FILE NOT FOUND: " + filename);
            return;
        }

        if (!machine_.loadProgram(fullpath.c_str(), 0x3000)) {
            printLine("LOAD ERROR");
            return;
        }

        last_loaded_file_ = fullpath;
    }

    if (last_loaded_file_.empty()) {
        printLine("NO PROGRAM LOADED");
        return;
    }

    if (!machine_.startProgram(0x3000)) {
        printLine("START ERROR");
        return;
    }

    program_running_ = true;
    printLine("RUNNING: " + last_loaded_file_);
}


// ============================================================
// SYSTEM
// ============================================================

void BasicInterpreter::cmdSystem(const std::string& args)
{
    std::uint16_t address = 0x3000;

    if (!args.empty()) {

        try {

            std::string value = args;

            if (value.size() > 2 &&
                value.substr(0, 2) == "0x") {

                value = value.substr(2);
            }

            const unsigned long parsed =
                std::stoul(value, nullptr, 16);

            if (parsed > 0xFFFF) {
                printLine("INVALID ADDRESS");
                return;
            }

            address = static_cast<std::uint16_t>(parsed);

        } catch (...) {

            printLine("INVALID ADDRESS");
            return;
        }
    }

    printLine(
        "SYSTEM ADDRESS: 0x" +
        [&]() {
            static constexpr char hex[] = "0123456789ABCDEF";
            std::string result(4, '0');

            for (int i = 3; i >= 0; --i) {
                result[i] = hex[address & 0xF];
                address >>= 4;
            }

            return result;
        }()
    );

    // Machine пока не предоставляет интерфейс
    // для непосредственной установки PC.
    printLine("RUNNING 100 CPU STEPS");

    machine_.run(100);
}

// ============================================================
// CPU
// ============================================================

void BasicInterpreter::cmdCPU(const std::string& args)
{
    std::string command = args;

    if (command.empty()) {
        command = "STEP";
    }

    std::transform(
        command.begin(),
        command.end(),
        command.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );

    if (command == "STEP") {

        machine_.run(1);

        printLine("CPU STEP EXECUTED");
    }

    else if (command.find("RUN") == 0) {

        int count = 10;

        std::string number = trim(command.substr(3));

        if (!number.empty()) {

            try {
                count = std::stoi(number);
            } catch (...) {
                printLine("INVALID STEP COUNT");
                return;
            }
        }

        if (count < 0 || count > 1000000) {
            printLine("INVALID STEP COUNT");
            return;
        }

        machine_.run(count);

        printLine(
            "CPU RAN " +
            std::to_string(count) +
            " STEPS"
        );
    }

    else {

        printLine("CPU COMMANDS:");
        printLine("CPU STEP");
        printLine("CPU RUN N");
    }
}

// ============================================================
// LIST
// ============================================================

void BasicInterpreter::cmdList(const std::string& args)
{
    (void)args;

    printLine("AVAILABLE PROGRAMS:");
    printLine();

    const auto files = listPrograms();

    if (files.empty()) {
        printLine("NO PROGRAMS FOUND");
        return;
    }

    int index = 1;

    for (const auto& filename : files) {

        struct stat info{};

        std::string result =
            std::to_string(index++) + ". " + filename;

        if (stat(
            ("programs/" + filename).c_str(),
            &info) == 0) {

            result += " (" +
                std::to_string(info.st_size) +
                " BYTES)";
        }

        printLine(result);
    }
}

// ============================================================
// LET
// ============================================================

void BasicInterpreter::cmdLet(const std::string& args)
{
    const std::size_t position = args.find('=');

    if (position == std::string::npos) {
        printLine("LET SYNTAX ERROR");
        printLine("USAGE: LET VAR = \"VALUE\"");
        return;
    }

    std::string name = trim(args.substr(0, position));

    std::string value = trim(
        args.substr(position + 1)
    );

    if (name.empty() || value.empty()) {
        printLine("LET SYNTAX ERROR");
        return;
    }

    std::transform(
        name.begin(),
        name.end(),
        name.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        }
    );

    value = trimQuotes(value);

    variables_[name] = value;

    printLine("LET " + name + " = " + value);
}

// ============================================================
// INPUT
// ============================================================

void BasicInterpreter::cmdInput(const std::string& args)
{
    (void)args;

    printLine("INPUT IS NOT IMPLEMENTED YET");
}

// ============================================================
// HELP
// ============================================================

void BasicInterpreter::cmdHelp()
{
    printLine("TRS-80 BASIC COMMANDS");
    printLine("------------------------------");

    printLine("FILE OPERATIONS:");
    printLine("LIST");
    printLine("LOAD \"filename\"");
    printLine("RUN");
    printLine("RUN \"filename\"");
    printLine("SYSTEM [ADDRESS]");

    printLine();

    printLine("OUTPUT:");
    printLine("PRINT \"TEXT\"");
    printLine("? \"TEXT\"");
    printLine("CLEAR / CLS");

    printLine();

    printLine("VARIABLES:");
    printLine("LET VAR = \"VALUE\"");
    printLine("PRINT $VAR");

    printLine();

    printLine("CPU:");
    printLine("CPU STEP");
    printLine("CPU RUN N");

    printLine();

    printLine("OTHER:");
    printLine("HELP");
    printLine("EXIT");
}


bool BasicInterpreter::programRunning() const noexcept
{
    return program_running_;
}

// void BasicInterpreter::finishProgram()
// {
//     program_running_ = false;
//     printLine("PROGRAM HALTED");
// }

void BasicInterpreter::finishProgram()
{
    program_running_ = false;

    const std::uint8_t* memory = machine_.getMemory();

    printLine("PROGRAM HALTED");
    printLine("RAM[4000] = " + std::to_string(memory[0x4000]));
    printLine("RAM[F300] = " + std::to_string(memory[0xF300]));
}
} // namespace homecomputer
