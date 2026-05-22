# OrderBook_v3

OrderBook_v3 adalah simulasi limit order book L3 dan matching engine dalam C++20. Project ini dibuat sebagai fondasi portfolio HFT engineering: fokusnya correctness, price-time priority, replayability, testing, benchmark, dan struktur code yang mudah dikembangkan.

Project ini bukan production trading system. Ini educational single-threaded prototype yang sengaja dibuat jelas dan mudah dibaca.

## Apa yang Bisa Dilakukan

- Menyimpan order book L3: setiap order individual tetap terlihat di setiap price level.
- Matching limit order dengan price-time priority.
- Mendukung market order, IOC, FOK, cancel, dan modify quantity.
- Mencetak trade report dan execution report.
- Mengecek best bid, best ask, spread, dan mid price.
- Menjalankan invariant checker setelah event saat debug mode aktif.
- Membaca command dari file biasa atau replay file dengan sequence number.
- Mendeteksi gap pada replay sequence.
- Menjalankan fuzz test deterministik.
- Menjalankan benchmark throughput.
- Menjalankan simple market making simulation.
- Melacak net position dan realized PnL sederhana.
- Menolak order lewat risk manager: invalid qty, invalid price, notional terlalu besar, position limit, dan duplicate order ID.

## Quick Start

Build dan run dari terminal:

```bash
cd path/to/OrderBook_v3
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug
./cmake-build-debug/OrderBook_v3 demo
```

Jalankan test:

```bash
./cmake-build-debug/OrderBook_v3 test
```

Atau lewat CTest:

```bash
ctest --test-dir cmake-build-debug --output-on-failure
```

Mode interactive:

```bash
./cmake-build-debug/OrderBook_v3
```

Contoh command interactive:

```text
LIMIT 1 B 10000 10
LIMIT 2 S 10005 5
LIMIT 3 B 10005 7
PRINT
EXIT
```

## Mode Program

```bash
./cmake-build-debug/OrderBook_v3
./cmake-build-debug/OrderBook_v3 demo
./cmake-build-debug/OrderBook_v3 test
./cmake-build-debug/OrderBook_v3 fuzz 100000
./cmake-build-debug/OrderBook_v3 bench 1000000
./cmake-build-debug/OrderBook_v3 file orders.txt
./cmake-build-debug/OrderBook_v3 replay orders.txt
./cmake-build-debug/OrderBook_v3 replay examples/market_data_replay.txt
./cmake-build-debug/OrderBook_v3 strategy 10000
```

Penjelasan lengkap ada di [docs/USAGE.md](docs/USAGE.md).

## Docker

Build image:

```bash
docker build -t orderbook-v3 .
```

Run demo:

```bash
docker run --rm orderbook-v3 demo
```

Run test:

```bash
docker run --rm orderbook-v3 test
```

Interactive mode:

```bash
docker run --rm -it orderbook-v3
```

## Struktur Project

```text
OrderBook_v3/
├── CMakeLists.txt
├── Dockerfile
├── README.md
├── apps/
├── benchmarks/
├── docs/
├── include/
├── src/
└── tests/
```

Penjelasan awam tentang setiap folder ada di [docs/FILE_STRUCTURE.md](docs/FILE_STRUCTURE.md).

## Dokumentasi

- [docs/USAGE.md](docs/USAGE.md): cara build, run, mode, dan command.
- [docs/FOR_BEGINNERS.md](docs/FOR_BEGINNERS.md): penjelasan awam tentang order book, matching engine, HFT, skenario, dan batasan.
- [docs/VOCABULARY.md](docs/VOCABULARY.md): glossary cepat untuk istilah order book, HFT, testing, benchmark, dan struktur C++.
- [docs/FEATURES.md](docs/FEATURES.md): fitur order book dan matching engine.
- [docs/COMMANDS.md](docs/COMMANDS.md): referensi command interactive/file/replay.
- [docs/stepbystep.md](docs/stepbystep.md): playbook praktik lengkap dengan cerita 10 trader dan semua fitur utama.
- [docs/FILE_STRUCTURE.md](docs/FILE_STRUCTURE.md): penjelasan struktur folder dan file.
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): penjelasan desain internal secara ringkas.
- [docs/WhatsNext.md](docs/WhatsNext.md): batasan project saat ini dan roadmap menuju sistem yang lebih production-like.

## Status Verifikasi

Saat terakhir diverifikasi:

```text
test        50/50 passed
fuzz        invariants=OK
bench       invariants=OK
demo        OK
replay      gap detection OK
strategy    position/PnL updated
```
