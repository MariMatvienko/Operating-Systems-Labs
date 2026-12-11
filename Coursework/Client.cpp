#include "contract.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <csignal>

int g_cmd_fd = -1; // Сюда запишется номер дескриптора для отправки команд
int g_out_fd = -1; // Сюда запишется номер дескриптора для чтения ответов
std::string g_cmd; // путь к файлу для отправки команд серверу
std::string g_out; // путь к файлу с ответами от сервера

std::string ask(const std::string& cmd) 
{
    std::string m = cmd + "\n";
    write(g_cmd_fd, m.c_str(), m.size());
    return readLine(g_out_fd);
}

std::string askLogin() {
    std::string login;
    while (true) 
    {
        std::cout << "Введите логин: ";
        std::getline(std::cin, login);
        if (login.empty()) { std::cout << "Пусто, ещё раз\n"; continue; }
        if (login.find(' ') != std::string::npos) { std::cout << "Без пробелов\n"; continue; }
        return login;
    }
}

bool connectToServer(std::string login)
{
    int hello_fd = open((BULLS_DIR + "/hello").c_str(), O_WRONLY | O_NONBLOCK);
    if (hello_fd == -1)
    {
        std::cout << "Сервер не включён\n";
        return false;
    }
    std::string base = BULLS_DIR + "/" + login + "_" + std::to_string(getpid());
    std::string loginCmd = base + ".cmd";
    std::string loginOut = base + ".out";

    g_cmd = loginCmd;
    g_out = loginOut;

    if (mkfifo(loginCmd.c_str(), 0666) == -1)
    {
        unlink((loginCmd.c_str()));
        mkfifo(loginCmd.c_str(), 0666);
    }

    if (mkfifo(loginOut.c_str(), 0666) == -1)
    {
        unlink(loginOut.c_str());
        mkfifo(loginOut.c_str(), 0666);
    }

    std::string msg = "HELLO " + login + " " + loginCmd + " " + loginOut + "\n";
    write(hello_fd, msg.c_str(), msg.size());
    close(hello_fd);

    int cmd_fd = open(loginCmd.c_str(), O_WRONLY);  // подождёт, пока поток сервера откроет на чтение
    if (cmd_fd == -1)
    {
        std::cout << "Не удалось открыть файл для команд серверу\n";
        unlink(g_cmd.c_str()); unlink(g_out.c_str());
        return false;
    }
    int out_fd = open(loginOut.c_str(), O_RDONLY);  // подождёт первого ответа сервера
    if (out_fd == -1)
    {
        std::cout << "Не удалось открыть файл для чтения ответов от сервера\n";
        unlink(g_cmd.c_str()); unlink(g_out.c_str());
        return false;
    }

    std::string answer = readLine(out_fd);
    if (answer.rfind("OK", 0) != 0) // второй параметр - слово должно начинаться на этом индексе или левее
    {   // пришло не OK - ошибка
        std::cout << "Сервер сказал: " << answer << "\n";
        close(cmd_fd); close(out_fd);
        unlink(g_cmd.c_str()); unlink(g_out.c_str());
        return false;
    }
    g_cmd_fd = cmd_fd;
    g_out_fd = out_fd;
    return true;
}

void menuLoop()
{
    std::string msg = "Команды, доступные игроку:\n- CREATE <имя> <длина числа> <места>\n- JOIN <имя>\n- FIND\n- <число-догадка>\n- LEAVE\n- QUIT\n";
    msg += "Просим обратить внимание, что в загадываемом числе все цифры будут разными, соответсвенно, максимальная длина загадонного числа может быть 10.\nПри ведении длины больше 10 загаданное число всё равно будет создано длины 10.\n";
    std::cout << msg;
    std::cout << "Пожалуйста, вводите команды так же, как указано выше.\n";

    std::string cmd;
    while (true)
    {
        std::cout << "> ";
        if (!std::getline(std::cin, cmd)) {   // EOF (Ctrl+D) или ошибка терминала
            std::cout << "\n";
            return;
        }
        auto w = split(cmd);
        if (w.empty()) continue;

        std::string key = w[0];
        for (char& ch : key) ch = toupper(ch);

        if (key == "QUIT") return;

        std::string out;
        if (key == "CREATE" || key == "JOIN" || key == "LEAVE" || key == "FIND" || key == "GUESS") 
        {
            out = key;
            for (size_t i = 1; i < w.size(); ++i) out += " " + w[i];
        } else if (w.size() == 1) 
        {
            out = "GUESS " + key;              // одно слово и не команда — значит догадка
        } else 
        {
            std::cout << "Неизвестная команда, см. справку выше\n";
            continue;
        }

        std::string answer = ask(out);
        if (answer.empty()) { std::cout << "Связь с сервером потеряна\n"; return; }
        std::cout << answer << "\n";
    }
}

void cleanup()
{
    ask("QUIT");
    close(g_cmd_fd); close(g_out_fd);
    unlink(g_cmd.c_str()); unlink(g_out.c_str());
}

int main() 
{
    signal(SIGPIPE, SIG_IGN);
    std::string login = askLogin();
    if (!connectToServer(login)) return 1;

    menuLoop();
    cleanup();
}
