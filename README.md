## Запуск

**Windows (Visual Studio 2022):** открыть `CompoundCalculator.sln`, выбрать конфигурацию Release x64 и нажать Ctrl+F5. (уже сделано, CompoundCalculator.exe уже в x64/Release и в папке "Собранное приложение")

Готовый `CompoundCalculator.exe` из папки `x64/Release` запускается двойным щелчком, без Visual Studio. 

**macOS:**
```
cmake -B build && cmake --build build
./build/CompoundCalculator
```
или `clang++ -std=c++17 CompoundCalculator/*.cpp -o calc && ./calc`.

При первом запуске рядом с программой создаются файлы `users.txt`, `taxes.txt`, `deposits.txt`
с демонстрационными данными. Учётные записи: `admin / admin123` (администратор),
`ivanov / client123`, `petrova / client123` (клиенты). Чтобы вернуть исходные данные, удалите эти три файла.
