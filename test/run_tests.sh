#!/bin/sh
# Bilgisayarda (Linux/macOS) mantik testleri. Gercek kart testinin yerini tutmaz.
set -e
cd "$(dirname "$0")/.."
# Taşma testi küçük tamponla: gerçek kütüphane 2048 bayt kullanır.
g++ -DMAKERHEX_BUFFER_SIZE=1024 -std=gnu++17 -Wall -Wextra -DESP32 -Itest/mock -o /tmp/makerhex_test src/MakerHex.cpp src/MakerHexSetup.cpp src/MakerHexUtil.cpp test/test_main.cpp
/tmp/makerhex_test
