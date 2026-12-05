

#pragma once

#include <cstdint>
#include <string>
#include <map>
#include <vector>


#include "basic.hpp"
#include "hardware/machine.hpp"
#include "text_screen.hpp"

namespace homecomputer {

class Machine;

class BasicInterpreter {
public:
    explicit BasicInterpreter(Machine& machine);

    void init();

    // Управление терминалом
    void beginInput();
    void appendInput(const std::string& text);
    void removeInputCharacter();
    void submitInput();

    // История команд
    void historyUp();
    void historyDown();

    // Совместимость со старым интерфейсом
    void showPrompt();

    // Выполнение команды
    void executeCommand(const std::string& input);

    // Состояние интерпретатора
    [[nodiscard]] bool isRunning() const noexcept;

    // Список программ
    std::vector<std::string> listPrograms();


[[nodiscard]] bool programRunning() const noexcept;
void finishProgram();

private:
    Machine& machine_;

    bool running_{true};

    std::map<std::string, std::string> variables_;

    std::string last_loaded_file_;

    // Состояние терминала
    std::string input_;
    std::vector<std::string> history_;

    int history_index_{0};
    int output_row_{4};

    static constexpr int INPUT_COLUMN = 2;
    static constexpr int MAX_INPUT_LENGTH = 61;

    // Работа с экраном
    void print(const std::string& text);
    void printLine(const std::string& text = "");
    void drawInputLine();
    void scrollScreen();
    void clearScreen();

    // BASIC-команды
    void cmdPrint(const std::string& args);
    void cmdLoad(const std::string& args);
    void cmdRun(const std::string& args);
    void cmdSystem(const std::string& args);
    void cmdCPU(const std::string& args);
    void cmdClear();
    void cmdList(const std::string& args);
    void cmdHelp();
    void cmdLet(const std::string& args);
    void cmdInput(const std::string& args);

    // Утилиты
    std::string trimQuotes(const std::string& str);
    std::string expandVariables(const std::string& str);

    bool isFile(const std::string& filename);
    std::string findFile(const std::string& pattern);

bool program_running_{false};
};

} // namespace homecomputer
// #pragma once
// 
// #include <cstdint>
// #include <string>
// #include <map>
// #include <vector>
// 
// namespace homecomputer {
// 
// class Machine;
// 
// // Расширенный BASIC интерпретатор для TRS-80 style эмулятора.
// class BasicInterpreter {
// public:
//     explicit BasicInterpreter(Machine& machine);
//     
//     // Инициализирует BASIC: выводит приветствие, устанавливает начальное состояние.
//     void init();
//     
//     // Показывает prompt и ожидает ввода.
//     void showPrompt();
//     
//     // Парсит и выполняет BASIC команду.
//     void executeCommand(const std::string& input);
//     
//     // Возвращает список файлов в папке programs/
//     std::vector<std::string> listPrograms();
// 
// private:
//     Machine& machine_;
//     bool running_{true};
//     std::map<std::string, std::string> variables_;  // Переменные (пока строки)
//     std::string last_loaded_file_;  // Последний загруженный файл
//     
//     // Команды BASIC
//     void cmdPrint(const std::string& args);
//     void cmdLoad(const std::string& args);
//     void cmdRun(const std::string& args);
//     void cmdSystem(const std::string& args);
//     void cmdCPU(const std::string& args);
//     void cmdClear();
//     void cmdList(const std::string& args);  // LIST — список файлов
//     void cmdHelp();
//     void cmdLet(const std::string& args);   // LET — присваивание переменной
//     void cmdInput(const std::string& args); // INPUT — ввод переменной
//     
//     // Утилиты
//     std::string trimQuotes(const std::string& str);
//     std::string expandVariables(const std::string& str);
//     bool isFile(const std::string& filename);
//     std::string findFile(const std::string& pattern);
// };
// 
// } // namespace homecomputer

