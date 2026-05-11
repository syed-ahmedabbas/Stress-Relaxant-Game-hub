# Stress Relaxant Games 🎮🧘‍♂️

Welcome to **Stress Relaxant Games**, a collection of classic, brain-teasing, and relaxing games designed to help you unwind and de-stress! Developed by a team of 4 members as our Object-Oriented Programming (OOP) project, this all-in-one Game Hub brings together nostalgic favorites into a single, polished application.

Built using **C++** and the **Raylib** library, the project showcases the practical application of OOP principles through clean architecture, modular design, and interactive gameplay.

---

## 🚀 Features

The **Game Hub** includes 9 fully playable mini-games, accessible from a unified main menu:

1. **♟️ Chess** - The classic game of strategy.
2. **🎴 Memory Card Game** - Test your memory by finding matching pairs.
3. **💣 Minesweeper** - Carefully flag the mines without triggering them!
4. **🏓 Ping Pong** - A retro-style table tennis game.
5. **🧩 Slide Puzzle** - Rearrange the scrambled tiles back in order.
6. **🐍 Snake** - Grow your snake by eating apples, but avoid the walls!
7. **🔢 Sudoku** - Challenge your logical thinking with this number puzzle.
8. **❌⭕ Tic-Tac-Toe** - The timeless game of Xs and Os.
9. **🔍 Word Search** - Find the hidden words in the grid.

- **Unified Interface:** All games are managed through a central `GameHub` controller.
- **Dynamic Scaling:** Built-in support for window resizing, keeping the aspect ratio consistent.
- **Smooth Graphics:** Rendered flawlessly using Raylib.

---

## 🛠️ Technologies Used

- **Language:** C++
- **Graphics Library:** [Raylib](https://www.raylib.com/)
- **Architecture:** Object-Oriented Programming (OOP)

## 🏗️ Project Architecture (OOP)

This project heavily relies on core OOP principles:
- **Encapsulation:** Each game is contained within its own class (e.g., `ChessGame`, `SnakeGame`), keeping its logic, state, and rendering independent.
- **Inheritance & Polymorphism:** Ensures that the central `GameHub` can manage different game states uniformly.
- **Modularity:** Games can be easily added, modified, or removed without breaking the core application.

---

## ⚙️ How to Build and Run

### Prerequisites
- A C++ Compiler (GCC/MinGW, MSVC, or Clang)
- [Raylib](https://github.com/raysan5/raylib) installed and configured for your environment.

### Compilation
If you are using **VS Code** with a properly configured `tasks.json` for Raylib, you can simply run your build task.

Alternatively, using the command line with g++:
```bash
g++ main.cpp GameHub.cpp ChessGame.cpp MemoryCardGame.cpp MinesweeperGame.cpp PingPongGame.cpp SlidePuzzleGame.cpp SnakeGame.cpp SudokuGame.cpp TicTacToeGame.cpp WordSearchGame.cpp -o StressRelaxantGames.exe -lraylib -lgdi32 -lwinmm
```

### Running
Run the compiled executable:
```bash
./StressRelaxantGames.exe
```

---

## 👥 Meet the Team

This project was proudly developed by our team of 4 for our OOP course. 

*(Feel free to add your team members' names or GitHub profiles here!)*

---

## 📄 License

This project is open-source and available for educational purposes.
