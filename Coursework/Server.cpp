#include "contract.hpp"
#include <map>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <mutex>
#include <thread>
#include <csignal>
#include <cerrno>
#include <random>
#include <algorithm>


std::mutex mtx;
int next_id = 1;
struct Player { std::string login; std::string gameName; }; // gameName пуст, если вне игры
struct Game {
    std::string name; int slots; std::string secret;
    std::vector<int> players; bool finished;
};
std::map<int, Player> players;        // ключ — id соединения, НЕ логин
std::map<std::string, Game> games;    // ключ — имя игры

// если игра игрока доиграна — отпускаем его в лобби
void releaseIfFinished(int id) 
{
    std::string& gn = players[id].gameName;
    if (!gn.empty() && games.count(gn) && games[gn].finished) gn = "";
}

bool ThisNumber(std::string s)
{
    bool norm = true;
    std::string Numbers = "0123456789";
    for (int i = 0; i < (int)s.size(); i++)
    {
        if (Numbers.find(s[i]) == std::string::npos)
        {
            norm = false;
            break;
        }
    }
    return norm;
}

std::pair<int,int> countBC(const std::string& secret, const std::string& guess) 
{
    int bulls = 0, common = 0;
    for (size_t i = 0; i < secret.size(); ++i) 
    {
        if (guess[i] == secret[i]) ++bulls;
        if (secret.find(guess[i]) != std::string::npos) ++common;
    }
    return { bulls, common - bulls };
}

std::string makeSecret(int len) // генерация: len РАЗНЫХ цифр, первая не 0
{
    static std::mt19937 rng(std::random_device{}());
    std::string pool = "0123456789";
    std::shuffle(pool.begin(), pool.end(), rng);
    std::string s = pool.substr(0, len);
    if (s[0] == '0')
        for (int i = 1; i < len; ++i)
            if (s[i] != '0') { std::swap(s[0], s[i]); break; }
    return s;
}

void serveConnection(int myId, std::string login, std::string cmdPath, std::string outPath)
{
    int cmd_fd = open(cmdPath.c_str(), O_RDONLY);
    int out_fd = open(outPath.c_str(), O_WRONLY);

    sendLine(out_fd, "OK добро пожаловать");

    while (true) 
    {
        std::string line = readLine(cmd_fd);
        if (line.empty()) break;                    // клиент умер/вышел
        auto words = split(line);
        for (char& ch : words[0]) ch = toupper(ch);
        std::cout << login << ": " << line << "\n"; // лог в консоль сервера
        
        if (words[0] == "CREATE" && words.size() == 4) 
        {
            std::string answer = "OK игра создана";
            releaseIfFinished(myId);
            if (!players[myId].gameName.empty()) answer = "ERR вы уже в игре";
            else
            {
                std::lock_guard<std::mutex> lk(mtx);
                if (games.count(words[1])) answer = "ERR имя занято";
                else {
                    Game g;
                    if (!ThisNumber(words[3])) { answer = "ERR количество слотов должно быть целым числом"; }
                    else if (!ThisNumber(words[2])) { answer = "ERR длина загадываемого слова далжна быть целым числом"; }
                    else
                    {
                        int len = std::stoi(words[2]); 
                        if (len == 0) { answer = "ERR длина загадываемого числа не может быть 0"; }
                        else
                        {
                            g.name = words[1]; g.slots = std::stoi(words[3]);
                            g.secret = makeSecret(len);
                            g.players.push_back(myId); g.finished = false;
                            games[words[1]] = g;
                            players[myId].gameName = words[1];
                        }
                    }
                }
            }
            sendLine(out_fd, answer);
        } else if (words[0] == "JOIN" && words.size() == 2) 
        {
            std::string answer = "OK вы вошли в игру " + words[1];
            {
                std::lock_guard<std::mutex> lk(mtx);
                releaseIfFinished(myId);
                if (!players[myId].gameName.empty()) answer = "ERR вы уже в игре";
                else if (!games.count(words[1])) { answer = "ERR игры с именем " + words[1] + " не существует"; }
                else
                {
                    Game& g = games.at(words[1]);
                    if (g.slots <= (int)g.players.size()) { answer = "ERR в игре с именем " + words[1] + " нет свободных мест";}
                    else if (g.finished) { answer = "ERR игра с именем " + words[1] + " уже закончилась";} else
                    {
                        g.players.push_back(myId);
                        players[myId].gameName = words[1];
                    }
                }
            }
            sendLine(out_fd, answer);
        } else if (words[0] == "FIND" && words.size() == 1) 
        {
            // выберет самую близкую к запомнению игру и вступит в неё
            std::string answer = "OK вы вошли в игру ";
            releaseIfFinished(myId);
            if (!players[myId].gameName.empty()) answer = "ERR вы уже в игре";
            else
            {
                std::lock_guard<std::mutex> lk(mtx);
                std::string gameName = "";
                int n = 0;
                for (const auto& [nameForGame, game]: games)
                {
                    if ((int)game.players.size() >= n && (int)game.players.size() < game.slots && !game.finished) 
                    {
                        n = game.players.size();
                        gameName = nameForGame;
                    }
                }
                if (gameName.empty()) { answer = "ERR игр с свободными местами нет"; }
                else 
                {
                    answer += gameName;
                    games[gameName].players.push_back(myId);
                    players[myId].gameName = gameName;
                }
            }
            sendLine(out_fd, answer);
        } else if (words[0] == "GUESS" && words.size() == 2) 
        {
            std::string secret, gameName, answer;
            {
                std::lock_guard<std::mutex> lk(mtx);
                gameName = players[myId].gameName;
                if (gameName.empty()) answer = "ERR вы не в игре";
                else if (games[gameName].finished) answer = "ERR игра окончилась, победитель уже есть";
                else secret = games[gameName].secret;
            }
            if (answer.empty()) 
            {
                if ((int)words[1].size() != (int)secret.size()) answer = "ERR другая длина числа";
                else 
                {
                    auto [b, c] = countBC(secret, words[1]);
                    if (b == (int)secret.size()) 
                    {
                        std::lock_guard<std::mutex> lk(mtx);
                        if (games[gameName].finished) 
                        {
                            answer = "ERR вы не успели, победил кто-то другой";
                        } else {
                            games[gameName].finished = true;
                            answer = "OK ВЫ ПОБЕДИЛИ! число было " + secret;
                        }
                    } else answer = std::to_string(b) + " быка(ов) " + std::to_string(c) + " коров(а)";
                }
            }
            sendLine(out_fd, answer);
        } else if (words[0] == "LEAVE" && words.size() == 1) 
        {
            std::string answer = "OK вы вышли из игры ";
            {
                std::lock_guard<std::mutex> lk(mtx);
                std::string gn = players[myId].gameName;
                if (gn.empty()) answer = "ERR вы не в игре";
                else 
                {
                    auto& v = games[gn].players;
                    v.erase(std::remove(v.begin(), v.end(), myId), v.end());
                    players[myId].gameName = "";
                    answer += gn;
                }
            }
            sendLine(out_fd, answer);
        } else if (words[0] == "QUIT") 
        {
            sendLine(out_fd, "OK bye");
            break;
        } else 
        {
            sendLine(out_fd, "ERR неизвестная команда");
        }

    }
    {
        std::lock_guard<std::mutex> lk(mtx);
        std::string gn = players[myId].gameName;
        if (!gn.empty()) {
            auto& v = games[gn].players;
            v.erase(std::remove(v.begin(), v.end(), myId), v.end());
        }
        players.erase(myId);
    }
    close(cmd_fd); close(out_fd);
    std::cout << "Отключился: " << login << "\n";
}


int main()
{
    signal(SIGPIPE, SIG_IGN);
    if (mkdir(BULLS_DIR.c_str(), 0755) == -1 && errno != EEXIST) 
    {
        std::cerr << "Ошибка создания папки игры\n"; 
        return 1;
    }
    
    std::string helloPath = BULLS_DIR + "/hello";
    if (mkfifo(helloPath.c_str(), 0666) == -1 && errno != EEXIST) 
    {
        std::cerr << "Ошибка создания файла fifo\n"; 
        return 1;
    }

    while (true) 
    {
        int g_hello_fd = open((BULLS_DIR + "/hello").c_str(), O_RDONLY);
        std::string cmd_hello = readLine(g_hello_fd);
        std::vector<std::string> cmd_hello_spl = split(cmd_hello);
        if (cmd_hello_spl.empty()) 
        {
            close(g_hello_fd);
            continue;
        }
        if (cmd_hello_spl[0] == "HELLO" && cmd_hello_spl.size() == 4) 
        {
            std::string login = cmd_hello_spl[1];
            std::string cmdPath = cmd_hello_spl[2];
            std::string outPath = cmd_hello_spl[3];
            std::cout << "Подключается: " << login << "\n";
            int id;
            {
                std::lock_guard<std::mutex> lk(mtx);
                id = next_id++;
                players[id] = Player{login, ""};
            }
            std::thread(serveConnection, id, login, cmdPath, outPath).detach(); // создаёт новый поток, который будет выполнять только функцию serveConnection.
        } 
        close(g_hello_fd);
    }
}
