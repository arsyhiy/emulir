#pragma once

#include <cstdint>
#include <string>
#include <map>
#include <vector>

namespace homecomputer {

class Machine;

// Расширенный BASIC интерпретатор для TRS-80 style эмулятора.
class BasicInterpreter {
public:
    explicit BasicInterpreter(Machine& machine);
    
    // Инициализирует BASIC: выводит приветствие, устанавливает начальное состояние.
    void init();
    
    // Показывает prompt и ожидает ввода.
    void showPrompt();
    
    // Парсит и выполняет BASIC команду.
    void executeCommand(const std::string& input);
    
    // Возвращает список файлов в папке programs/
    std::vector<std::string> listPrograms();

private:
    Machine& machine_;
    bool running_{true};
    std::map<std::string, std::string> variables_;  // Переменные (пока строки)
    std::string last_loaded_file_;  // Последний загруженный файл
    
    // Команды BASIC
    void cmdPrint(const std::string& args);
    void cmdLoad(const std::string& args);
    void cmdRun(const std::string& args);
    void cmdSystem(const std::string& args);
    void cmdCPU(const std::string& args);
    void cmdClear();
    void cmdList(const std::string& args);  // LIST — список файлов
    void cmdHelp();
    void cmdLet(const std::string& args);   // LET — присваивание переменной
    void cmdInput(const std::string& args); // INPUT — ввод переменной
    
    // Утилиты
    std::string trimQuotes(const std::string& str);
    std::string expandVariables(const std::string& str);
    bool isFile(const std::string& filename);
    std::string findFile(const std::string& pattern);
};

} // namespace homecomputer
