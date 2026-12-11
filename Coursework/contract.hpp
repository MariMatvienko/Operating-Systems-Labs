#ifndef CONTRACT_H
#define CONTRACT_H

#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <unistd.h>
#include <cctype>

/*
Служебное сообщение (шлётся автоматически в connectToServer, не вводится игроком):
- HELLO <логин> <файл команд> <файл ответов>

Команды клиента (вводятся в меню):
- CREATE <имя> <длина числа> <места>
- JOIN <имя>
- FIND
- GUESS <число>
- QUIT

Ответы сервера:
- OK <текст> / ERR <причина>
- ANSWER <быки> <коровы>
- OK bye
- сообщение о победе/конце игры
*/

inline const std::string BULLS_DIR = "/tmp/bulls";

inline std::string readLine(int fd) 
{
    std::string result;
    char ch;
    while (read(fd, &ch, 1) == 1 && ch != '\n')
        result += ch;
    return result;
}

inline std::vector<std::string> split(const std::string& s) 
{
    std::istringstream iss(s);
    std::vector<std::string> words;
    std::string w;
    while (iss >> w) words.push_back(w);
    return words;
}

void sendLine(int fd, const std::string& s) 
{
    std::string m = s + "\n";       // дописываем перевод строки - конец сообщения
    write(fd, m.c_str(), m.size()); // и отправляем байты в канал
}

#endif