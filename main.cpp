#include "ProcessManager.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>


int main(int argc, char *argv[]) {
    try {
        std::cout << "Welcome to Lab2OSProgramm_MultiThreadTimSort!\n" << std::endl;
        if (argc < 2) {
            throw std::invalid_argument("Use: ./Lab_02 --num_threads=N");
        }
        int max_threads = 4;
        std::string arg = argv[1];
        if (arg.substr(0, 14) == "--num_threads=") {
            max_threads = std::stoi(arg.substr(14));
        }
        std::cout << "Input file name: ";
        std::string filename;
        std::cin >> filename;
        std::cout << "Thanks!" << std::endl;
        Array<int> spis;
        int cnt = ProcessManager::readFile(filename, spis);
        if (cnt == 0) {
            std::cout << "Empty file\n" << std::endl;
            return 0;
        }
        ProcessManager manager;
        ProcessManager::TimSortMultiThread(manager, spis, max_threads);
        for (int i = 0; i < spis.GetSize(); ++i) {
            std::cout << spis.GetItem(i) << " ";
        }
        std::cout << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return -1;
    }
}