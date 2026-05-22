# Usage Guide

Dokumen ini menjelaskan cara menjalankan OrderBook_v3 dari sudut pandang pengguna baru.

Jika kamu belum familiar dengan order book, matching engine, atau HFT, baca dulu [FOR_BEGINNERS.md](FOR_BEGINNERS.md).

## Build dari Terminal

Masuk ke folder project:

```bash
cd path/to/OrderBook_v3
```

Generate build folder:

```bash
cmake -S . -B cmake-build-debug
```

Compile program:

```bash
cmake --build cmake-build-debug
```

Jalankan program:

```bash
./cmake-build-debug/OrderBook_v3 demo
```

## Build dari CLion

1. Buka CLion.
2. Pilih `File > Open`.
3. Pilih folder `OrderBook_v3`, bukan salah satu file `.cpp`.
4. CLion akan membaca `CMakeLists.txt`.
5. Pilih target `OrderBook_v3`.
6. Klik Run.

Jika ingin menjalankan mode tertentu seperti `demo` atau `test`, isi di:

```text
Run > Edit Configurations > Program arguments
```

Contoh:

```text
demo
```

## Interactive Mode

Interactive mode berarti program menunggu command dari keyboard.

```bash
./cmake-build-debug/OrderBook_v3
```

Contoh input:

```text
LIMIT 1 B 10000 10
LIMIT 2 S 10005 5
LIMIT 3 B 10005 7
PRINT
EXIT
```

Arti contoh di atas:

- Order `1` adalah buy limit di harga `10000`, quantity `10`.
- Order `2` adalah sell limit di harga `10005`, quantity `5`.
- Order `3` adalah buy limit di harga `10005`, quantity `7`.
- Karena buy `10005` bisa match dengan sell `10005`, order `3` akan membeli `5` dari order `2`.
- Sisa order `3`, yaitu `2`, masuk ke bid book di harga `10005`.

## Command yang Tersedia

```text
LIMIT  id B|S price qty
MARKET id B|S qty
IOC    id B|S price qty
FOK    id B|S price qty
CANCEL id
MODIFY id qty
PRINT
PRINT_L3
SNAPSHOT
CLEAR
CHECK
HELP
EXIT
```

Side:

```text
B = Buy
S = Sell
```

Harga memakai integer tick. Tidak ada harga decimal di engine internal.

## Mode Program

### Interactive

```bash
./cmake-build-debug/OrderBook_v3
```

Program menunggu command dari keyboard.

### Demo

```bash
./cmake-build-debug/OrderBook_v3 demo
```

Menjalankan skenario bawaan yang menunjukkan add order, match, cancel, IOC, FOK, modify, print L3, snapshot, dan invariant check.

### Test

```bash
./cmake-build-debug/OrderBook_v3 test
```

Menjalankan manual test suite. Mode ini cocok dijalankan setiap kali mengubah code.

Test juga terdaftar di CTest:

```bash
ctest --test-dir cmake-build-debug --output-on-failure
```

### Fuzz

```bash
./cmake-build-debug/OrderBook_v3 fuzz 100000
```

Menjalankan random deterministic test. Random-nya memakai seed tetap secara default, jadi hasilnya bisa diulang.

Seed custom:

```bash
./cmake-build-debug/OrderBook_v3 fuzz 100000 123
```

### Bench

```bash
./cmake-build-debug/OrderBook_v3 bench 1000000
```

Menjalankan benchmark sederhana dan mencetak:

- jumlah event
- elapsed time
- events per second
- final order count
- final level count
- total trades
- invariant status

### File

```bash
./cmake-build-debug/OrderBook_v3 file orders.txt
```

Membaca command dari file biasa.

Contoh yang sudah tersedia di repo:

```bash
./cmake-build-debug/OrderBook_v3 file examples/basic_orders.txt
```

Contoh `orders.txt`:

```text
LIMIT 1 B 10000 10
LIMIT 2 S 10005 5
LIMIT 3 B 10005 7
PRINT
```

### Replay

```bash
./cmake-build-debug/OrderBook_v3 replay orders.txt
```

Membaca command dari file dengan sequence number dan timestamp.

Contoh yang sudah tersedia di repo:

```bash
./cmake-build-debug/OrderBook_v3 replay examples/replay_orders.txt
```

Contoh:

```text
SEQ 1 100 LIMIT 1 B 10000 10
SEQ 2 120 LIMIT 2 S 10005 5
SEQ 3 140 LIMIT 3 B 10005 7
PRINT
```

Replay juga mendukung format market-data-style dengan prefix `MD`:

```text
MD 1 100 ADD 1 B 10000 10
MD 2 120 ADD 2 S 10005 5
MD 3 140 ADD 3 B 10005 7
PRINT
```

Contoh file market-data replay:

```bash
./cmake-build-debug/OrderBook_v3 replay examples/market_data_replay.txt
```

Jika sequence lompat, program mencetak gap:

```text
GAP_DETECTED expected=2 got=3
```

### Strategy

```bash
./cmake-build-debug/OrderBook_v3 strategy 10000
```

Menjalankan simple market making simulation pada synthetic market data. Ini hanya simulasi edukatif, bukan trading advice.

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

Interactive:

```bash
docker run --rm -it orderbook-v3
```
