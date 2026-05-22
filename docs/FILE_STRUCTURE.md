# File Structure

Dokumen ini menjelaskan struktur folder untuk pembaca yang belum terbiasa dengan project C++.

## Ringkasan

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
├── tests/
└── cmake-build-debug/
```

## `CMakeLists.txt`

Ini adalah file konfigurasi build.

C++ biasanya tidak langsung dijalankan seperti script. Code perlu di-compile menjadi binary. `CMakeLists.txt` memberi tahu CMake:

- file `.cpp` mana yang perlu di-compile
- header folder ada di mana
- nama executable apa yang dibuat
- standard C++ apa yang dipakai

Di project ini, CMake membuat:

- library internal: `orderbook_core`
- executable: `OrderBook_v3`
- test entry untuk CTest: `orderbook_manual_tests`

## `include/`

Folder ini berisi file `.hpp`.

File `.hpp` adalah header C++. Anggap saja seperti daftar isi atau kontrak. Header memberi tahu code lain:

- class apa yang tersedia
- function apa yang bisa dipanggil
- struct dan enum apa yang ada

Contoh:

```text
include/orderbook/order_book.hpp
```

File ini menjelaskan public API dari `OrderBook`, seperti:

```text
add_limit_order()
cancel_order()
best_bid()
check_invariants()
```

Header biasanya tidak berisi seluruh detail implementasi besar. Detailnya ada di `.cpp`.

## `src/`

Folder ini berisi implementasi utama.

Kalau `.hpp` adalah kontrak, `.cpp` adalah isi kerja sebenarnya.

Contoh:

```text
src/order_book.cpp
```

File ini berisi logic matching engine:

- matching limit order
- matching market order
- add resting order
- remove order
- invariant checker
- trade generation
- risk integration
- position update

## `apps/`

Folder ini berisi entry point aplikasi.

Entry point adalah tempat `main()` berada. Program C++ mulai jalan dari `main()`.

Di project ini:

```text
apps/orderbook_cli.cpp
```

File ini bertugas memilih mode:

- interactive
- demo
- test
- fuzz
- bench
- file
- replay
- strategy

## `tests/`

Folder ini berisi test manual.

Test dipisah supaya logic engine tidak bercampur dengan code verifikasi.

Di project ini:

```text
tests/test_runner.cpp
```

Test mengecek behavior penting:

- add order
- cancel
- modify
- partial fill
- full fill
- price priority
- time priority
- IOC
- FOK
- risk rejection
- position update
- replay sequence
- invariant checker

## `benchmarks/`

Folder ini berisi benchmark.

Benchmark bukan test correctness. Benchmark dipakai untuk melihat gambaran performa:

- berapa event diproses
- berapa waktu yang dipakai
- berapa events per second
- berapa trade terjadi
- apakah invariant tetap OK

## `docs/`

Folder ini berisi dokumentasi manusia.

Tujuannya supaya orang yang baru melihat project bisa paham:

- cara build
- cara run
- fitur yang tersedia
- struktur code
- desain internal

## `Dockerfile`

Dockerfile menjelaskan cara membangun dan menjalankan project di dalam container.

Manfaatnya:

- orang lain bisa build tanpa setup CLion
- environment lebih konsisten
- cocok untuk demo portfolio

## `.gitignore`

File ini memberi tahu Git file mana yang tidak perlu disimpan.

Contoh file yang tidak perlu masuk Git:

- hasil build
- cache CMake
- file object `.o`
- folder IDE seperti `.idea`
- file macOS seperti `.DS_Store`

Source code dan docs harus masuk Git. Build output tidak perlu.

## `cmake-build-debug/`

Ini folder hasil build dari CMake atau CLion.

Folder ini berisi:

- binary executable
- object files
- cache CMake
- file Ninja/Make

Folder ini boleh dihapus kapan saja karena bisa dibuat ulang dengan:

```bash
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug
```

Karena ini hasil generate, folder `cmake-build-debug/` tidak perlu masuk Git.
