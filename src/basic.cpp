#include "basic.hpp"
#include "hardware/machine.hpp"
#include "text_screen.hpp"

#include <iostream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <cctype>
#include <dirent.h>
#include <sys/stat.h>

namespace homecomputer {

BasicInterpreter::BasicInterpreter(Machine& machine)
    : machine_{machine}
{
}

void BasicInterpreter::init()
{
    std::uint8_t* memory = machine_.getMemory();
    
    // Очищаем видеопамять и выводим приветствие.
    TextScreen::clear(memory);
    TextScreen::writeText(memory, 0, 0, "TRS-80 HOME COMPUTER v0.2");
    TextScreen::writeText(memory, 1, 0, "READY");
    TextScreen::writeText(memory, 2, 0, "");
    TextScreen::writeText(memory, 3, 0, "TYPE HELP FOR COMMANDS");
    
    std::cout << "\n========================================\n";
    std::cout << "  TRS-80 HOME COMPUTER v0.2\n";
    std::cout << "  READY\n";
    std::cout << "  Type HELP for commands\n";
    std::cout << "========================================\n\n";
}

void BasicInterpreter::showPrompt()
{
    std::cout << "> ";
    std::cout.flush();
}

std::vector<std::string> BasicInterpreter::listPrograms()
{
    std::vector<std::string> files;
    
    DIR* dir = opendir("programs");
    if (dir == nullptr) {
        return files;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_name[0] == '.') continue;
        if (entry->d_type == DT_DIR) continue;
        files.push_back(entry->d_name);
    }
    
    closedir(dir);
    std::sort(files.begin(), files.end());
    return files;
}

bool BasicInterpreter::isFile(const std::string& filename)
{
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0 && S_ISREG(buffer.st_mode));
}

std::string BasicInterpreter::findFile(const std::string& pattern)
{
    // Если это абсолютный путь, проверяем его напрямую
    if (isFile(pattern)) {
        return pattern;
    }
    
    // Иначе ищем в папке programs/
    std::string in_programs = "programs/" + pattern;
    if (isFile(in_programs)) {
        return in_programs;
    }
    
    // Пробуем по расширению
    std::string with_bin = pattern + ".bin";
    if (isFile(with_bin)) {
        return with_bin;
    }
    
    in_programs = "programs/" + pattern + ".bin";
    if (isFile(in_programs)) {
        return in_programs;
    }
    
    return "";  // Not found
}

std::string BasicInterpreter::trimQuotes(const std::string& str)
{
    std::string result = str;
    
    // Удаляем кавычки в начале и конце
    if (!result.empty() && result.front() == '"' && result.back() == '"') {
        result = result.substr(1, result.length() - 2);
    }
    
    return result;
}

std::string BasicInterpreter::expandVariables(const std::string& str)
{
    // Простое расширение переменных вида $VAR
    std::string result = str;
    
    for (auto& var : variables_) {
        std::string var_ref = "$" + var.first;
        size_t pos = 0;
        while ((pos = result.find(var_ref, pos)) != std::string::npos) {
            result.replace(pos, var_ref.length(), var.second);
            pos += var.second.length();
        }
    }
    
    return result;
}

void BasicInterpreter::executeCommand(const std::string& input)
{
    // Пропускаем пустые команды
    if (input.empty() || input.find_first_not_of(" \t") == std::string::npos) {
        return;
    }
    
    // Парсим команду
    std::istringstream iss(input);
    std::string cmd;
    iss >> cmd;
    
    // Преобразуем в верхний регистр
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
    
    // Получаем оставшиеся аргументы
    std::string args;
    std::getline(iss, args);
    
    // Удаляем пробелы в начале аргументов
    args.erase(0, args.find_first_not_of(" \t"));
    
    // Выполняем команду
    if (cmd == "PRINT" || cmd == "?") {
        cmdPrint(args);
    } else if (cmd == "LOAD") {
        cmdLoad(args);
    } else if (cmd == "RUN") {
        cmdRun(args);
    } else if (cmd == "SYSTEM" || cmd == "SYS") {
        cmdSystem(args);
    } else if (cmd == "CPU") {
        cmdCPU(args);
    } else if (cmd == "CLEAR" || cmd == "CLS") {
        cmdClear();
    } else if (cmd == "LIST") {
        cmdList(args);
    } else if (cmd == "LET") {
        cmdLet(args);
    } else if (cmd == "HELP" || cmd == "H") {
        cmdHelp();
    } else if (cmd == "EXIT" || cmd == "QUIT" || cmd == "BYE") {
        running_ = false;
        std::cout << "Goodbye!\n";
    } else if (!cmd.empty()) {
        std::cout << "SYNTAX ERROR\n";
        std::uint8_t* memory = machine_.getMemory();
        TextScreen::writeText(memory, 5, 0, "ERROR: Unknown command");
    }
}

void BasicInterpreter::cmdPrint(const std::string& args)
{
    if (args.empty()) {
        std::cout << "\n";
        return;
    }
    
    // Удаляем кавычки, если есть
    std::string text = trimQuotes(args);
    
    // Расширяем переменные
    text = expandVariables(text);
    
    std::cout << text << "\n";
    
    // Выводим также на видеопамять
    std::uint8_t* memory = machine_.getMemory();
    
    // Ищем свободную строку для вывода
    static int output_row = 5;
    if (output_row >= 15) {
        output_row = 5;  // Переполнение, начинаем заново
    }
    
    TextScreen::writeText(memory, output_row++, 0, text.c_str());
}

void BasicInterpreter::cmdLoad(const std::string& args)
{
    if (args.empty()) {
        std::cout << "LOAD: Missing filename\n";
        std::cout << "Usage: LOAD \"filename\"\n";
        return;
    }
    
    std::string filename = trimQuotes(args);
    
    // Ищем файл
    std::string fullpath = findFile(filename);
    
    if (fullpath.empty()) {
        std::cout << "FILE NOT FOUND: " << filename << "\n";
        std::cout << "Available files:\n";
        
        for (const auto& f : listPrograms()) {
            std::cout << "  " << f << "\n";
        }
        
        std::uint8_t* memory = machine_.getMemory();
        TextScreen::writeText(memory, 5, 0, "ERROR: FILE NOT FOUND");
        return;
    }
    
    std::cout << "LOADING " << fullpath << "\n";
    
    // Определяем адрес загрузки по расширению файла
    std::uint16_t load_address = 0x3000;  // Default
    
    // Загружаем программу
    if (machine_.loadProgram(fullpath.c_str(), load_address)) {
        std::cout << "PROGRAM LOADED AT 0x" << std::hex << load_address << std::dec << "\n";
        
        // Получаем размер файла
        std::ifstream file(fullpath, std::ios::binary | std::ios::ate);
        if (file.good()) {
            size_t size = file.tellg();
            std::cout << "FILE SIZE: " << size << " bytes\n";
        }
        
        last_loaded_file_ = fullpath;
        
        std::uint8_t* memory = machine_.getMemory();
        TextScreen::writeText(memory, 5, 0, "LOADED OK");
    } else {
        std::cout << "LOAD ERROR\n";
        std::uint8_t* memory = machine_.getMemory();
        TextScreen::writeText(memory, 5, 0, "ERROR: LOAD FAILED");
    }
}

void BasicInterpreter::cmdRun(const std::string& args)
{
    std::string filename;
    
    // RUN с аргументом = LOAD + RUN
    if (!args.empty()) {
        filename = trimQuotes(args);
        
        // Ищем файл
        std::string fullpath = findFile(filename);
        
        if (fullpath.empty()) {
            std::cout << "FILE NOT FOUND: " << filename << "\n";
            return;
        }
        
        // Загружаем
        if (!machine_.loadProgram(fullpath.c_str(), 0x3000)) {
            std::cout << "LOAD ERROR\n";
            return;
        }
        
        last_loaded_file_ = fullpath;
    }
    
    std::cout << "RUNNING";
    if (!last_loaded_file_.empty()) {
        std::cout << " (" << last_loaded_file_ << ")";
    }
    std::cout << "\n";
    
    std::uint8_t* memory = machine_.getMemory();
    TextScreen::writeText(memory, 6, 0, "RUNNING...");
    
    // Запускаем программу (выполняем инструкции)
    // Пока это просто выводит содержимое файла
    for (int i = 0; i < 1000; ++i) {
        machine_.run(1);
    }
    
    std::cout << "PROGRAM STOPPED\n";
    TextScreen::writeText(memory, 7, 0, "STOPPED");
}

void BasicInterpreter::cmdSystem(const std::string& args)
{
    // SYSTEM или SYS — прыжок на машинный код по адресу
    std::uint16_t address = 0x3000;  // Default
    
    if (!args.empty()) {
        try {
            if (args.find("0x") == 0 || args.find("0X") == 0) {
                address = std::stoul(args, nullptr, 16);
            } else {
                address = std::stoul(args, nullptr, 16);
            }
        } catch (...) {
            std::cout << "INVALID ADDRESS\n";
            return;
        }
    }
    
    std::cout << "JUMPING TO 0x" << std::hex << address << std::dec << "\n";
    
    std::uint8_t* memory = machine_.getMemory();
    TextScreen::writeText(memory, 8, 0, "SYSTEM CALL");
    
    // Выполняем машинный код
    for (int i = 0; i < 100; ++i) {
        machine_.run(1);
    }
}

void BasicInterpreter::cmdClear()
{
    std::cout << "\033[2J\033[H";  // ANSI clear screen
    std::cout.flush();
    
    std::uint8_t* memory = machine_.getMemory();
    TextScreen::clear(memory);
    TextScreen::writeText(memory, 0, 0, "SCREEN CLEARED");
}

void BasicInterpreter::cmdList(const std::string& args)
{
    (void)args;
    
    std::cout << "AVAILABLE PROGRAMS:\n\n";
    
    auto files = listPrograms();
    
    if (files.empty()) {
        std::cout << "No programs found in 'programs/' directory\n";
        return;
    }
    
    int count = 0;
    for (const auto& file : files) {
        std::cout << "  " << (count + 1) << ". " << file;
        
        // Показываем размер файла
        try {
            size_t size = 0;
            struct stat st;
            if (stat(("programs/" + file).c_str(), &st) == 0) {
                size = st.st_size;
                std::cout << " (" << size << " bytes)";
            }
            std::cout << " (" << size << " bytes)";
        } catch (...) {
        }
        
        std::cout << "\n";
        count++;
    }
    
    std::cout << "\nUsage: LOAD \"filename\"\n";
}

void BasicInterpreter::cmdLet(const std::string& args)
{
    // LET var = value
    // Простой парсер: VAR = "VALUE"
    
    size_t eq_pos = args.find('=');
    if (eq_pos == std::string::npos) {
        std::cout << "LET SYNTAX ERROR\n";
        std::cout << "Usage: LET VAR = \"value\"\n";
        return;
    }
    
    std::string var_name = args.substr(0, eq_pos);
    std::string var_value = args.substr(eq_pos + 1);
    
    // Удаляем пробелы
    var_name.erase(0, var_name.find_first_not_of(" \t"));
    var_name.erase(var_name.find_last_not_of(" \t") + 1);
    var_value.erase(0, var_value.find_first_not_of(" \t"));
    var_value.erase(var_value.find_last_not_of(" \t") + 1);
    
    // Преобразуем в верхний регистр
    std::transform(var_name.begin(), var_name.end(), var_name.begin(), ::toupper);
    
    // Удаляем кавычки из значения
    var_value = trimQuotes(var_value);
    
    variables_[var_name] = var_value;
    
    std::cout << "LET " << var_name << " = " << var_value << "\n";
}

void BasicInterpreter::cmdHelp()
{
    std::cout << "\n";
    std::cout << "╔════════════════════════════════════════╗\n";
    std::cout << "║  TRS-80 BASIC COMMANDS (v0.2)         ║\n";
    std::cout << "╚════════════════════════════════════════╝\n\n";
    
    std::cout << "FILE OPERATIONS:\n";
    std::cout << "  LIST                    - List available programs\n";
    std::cout << "  LOAD \"filename\"         - Load program from disk\n";
    std::cout << "  RUN                     - Run loaded program\n";
    std::cout << "  RUN \"filename\"          - Load and run program\n";
    std::cout << "  SYSTEM [address]        - Jump to machine code\n";
    std::cout << "\n";
    
    std::cout << "OUTPUT:\n";
    std::cout << "  PRINT \"text\"            - Print text to screen\n";
    std::cout << "  ?                       - Shortcut for PRINT\n";
    std::cout << "  CLEAR                   - Clear screen\n";
    std::cout << "\n";
    
    std::cout << "VARIABLES:\n";
    std::cout << "  LET VAR = \"value\"       - Assign variable\n";
    std::cout << "  PRINT $VAR              - Print variable (use $VAR)\n";
    std::cout << "\n";
    
    std::cout << "DEBUG:\n";
    std::cout << "  CPU STEP                - Execute one CPU instruction\n";
    std::cout << "  CPU RUN N               - Execute N instructions\n";
    std::cout << "\n";
    
    std::cout << "OTHER:\n";
    std::cout << "  HELP                    - Show this help\n";
    std::cout << "  EXIT                    - Exit emulator\n";
    std::cout << "\n";
    
    std::cout << "EXAMPLES:\n";
    std::cout << "  > LIST\n";
    std::cout << "  > LOAD \"hello.txt\"\n";
    std::cout << "  > RUN\n";
    std::cout << "  > LET FILE = \"programs/test.bin\"\n";
    std::cout << "  > RUN $FILE\n";
    std::cout << "\n";
}

void BasicInterpreter::cmdCPU(const std::string& args)
{
    std::string cmd = args;
    if (cmd.empty()) {
        cmd = "STEP";
    }
    
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);
    
    if (cmd == "STEP") {
        std::cout << "CPU STEP EXECUTED\n";
        machine_.run(1);
    } else if (cmd.find("RUN") == 0) {
        int count = 10;  // Default
        
        // Парсим число после RUN
        std::string num_str = cmd.substr(3);
        num_str.erase(0, num_str.find_first_not_of(" \t"));
        
        if (!num_str.empty()) {
            try {
                count = std::stoi(num_str);
            } catch (...) {
                count = 10;
            }
        }
        
        machine_.run(count);
        std::cout << "CPU RAN " << count << " STEPS\n";
    } else {
        std::cout << "CPU USAGE:\n";
        std::cout << "  CPU STEP    - Execute one instruction\n";
        std::cout << "  CPU RUN N   - Execute N instructions\n";
    }
}

} // namespace homecomputer
